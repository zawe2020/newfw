/* Copyright 2023 fagci
 * https://github.com/fagci
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 *     Unless required by applicable law or agreed to in writing, software
 *     distributed under the License is distributed on an "AS IS" BASIS,
 *     WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *     See the License for the specific language governing permissions and
 *     limitations under the License.
 */
#include "app/spectrum.h"
#include "app/close_call.h"
#include "app/scanhand.h"
#include "misc.h"
#ifdef ENABLE_AM_FIX
#include "driver/am_fix.h"
#endif

#if defined(ENABLE_UART) || defined(ENABLE_USB)
#include "app/uart.h"
#endif

#ifdef ENABLE_SCAN_RANGES
#include "chFrScanner.h"
#endif

#include "driver/backlight.h"
#include "frequencies.h"
#include "ui/helper.h"
#include "ui/main.h"
#include "ui/status.h"

#ifdef ENABLE_FEAT_F4HWN_K5VIEWER
#include "k5viewer.h"
#endif

#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
#include "driver/py25q16.h"
#endif

struct FrequencyBandInfo
{
    uint32_t lower;
    uint32_t upper;
    uint32_t middle;
};

#define F_MIN frequencyBandTable[0].lower
#define F_MAX frequencyBandTable[BAND_N_ELEM - 1].upper

const uint16_t RSSI_MAX_VALUE = 65535;

static uint32_t initialFreq;
static char String[32];

static bool isInitialized = false;
bool isListening = true;
bool monitorMode = false;
bool redrawStatus = true;
bool redrawScreen = false;
bool newScanStart = true;
bool preventKeypress = true;
bool audioState = true;
bool lockAGC = false;

State currentState = SPECTRUM, previousState = SPECTRUM;

PeakInfo peak;
ScanInfo scanInfo;
static KeyboardState kbd = {KEY_INVALID, KEY_INVALID, 0};
static bool menuKeyPendingShort = false;
static bool menuKeyLongHandled = false;

static uint32_t blacklistFreqs[32];

// ---- Permanent block list (survives reboots) -----------------------------
// SIDE1 blocks in the spectrum are stored in flash at USER_BLOCK_ADDR (free
// space in the settings sector, outside every CHIRP-mapped struct) and are
// honoured by the spectrum AND Close Call. MENU long-press in the spectrum
// (reset to defaults) clears the list.
#define USER_BLOCK_ADDR   0x00A200u
#define USER_BLOCK_MAGIC  0x314C4255u   // "UBL1"
#define USER_BLOCK_MAX    24
#define BLOCK_TOL         100u          // +-1 kHz (10 Hz units)
static uint32_t userBlocks[USER_BLOCK_MAX];
static uint8_t  userBlockCount = 0;
static bool     userBlocksLoaded = false;

// Receiver-internal spurs ("birdies"): harmonics of the radio's own clocks,
// heard as a steady tone/carrier. 120.000 (24 MHz x 5) and 130.000 (26 MHz
// BK4829 crystal x 5) were confirmed on air; every other harmonic of the
// same two clocks is blocked too (48, 52, 72, 78 ... 144, 156 ... 432, 442,
// 456, 468 MHz ...). The window grows with the harmonic (crystal tolerance
// x n): +-2 kHz + 10 ppm, i.e. +-3.2 kHz at 120 MHz, +-6.3 kHz at 432 MHz -
// always well inside one 12.5 kHz channel.
static bool IsChipSpur(uint32_t f)
{
    static const uint32_t clk[] = {2400000u, 2600000u};   // 24 / 26 MHz
    const uint32_t tol = 200u + f / 100000u;
    for (uint8_t k = 0; k < ARRAY_SIZE(clk); k++)
    {
        const uint32_t n = (f + clk[k] / 2) / clk[k];       // nearest harmonic
        if (n < 2) continue;
        const uint32_t h = n * clk[k];
        const uint32_t d = (f > h) ? f - h : h - f;
        if (d <= tol) return true;
    }
    return false;
}

// Whole frequency ranges that never carry listenable voice here (10 Hz units).
static const struct { uint32_t lo, hi; } blockedRanges[] = {
    { 16900000u, 16999999u },   // 169.x MHz: encrypted/data only (user request;
                                // EU 169.4-169.8 is metering/paging/telemetry)
    { 38000000u, 38499999u },   // 380-385 / 390-395 MHz: C2000 / TETRA (NL
    { 39000000u, 39499999u },   // emergency services), encrypted. 385-390 and
                                // 395-400 stay open: military aviation uses
                                // them (e.g. Rapcon West 399.725)
};

static bool InBlockedRange(uint32_t f)
{
    for (uint8_t i = 0; i < ARRAY_SIZE(blockedRanges); i++)
        if (f >= blockedRanges[i].lo && f <= blockedRanges[i].hi)
            return true;
    return false;
}

// Airband data link, never voice (buzzing / beeping bursts): the ACARS
// channels inside the voice part of the band and the VDL segment
// 136.700-136.975 MHz. Used to be excluded by the AIRBAND SCAN preset only,
// so Close Call AIR (and VHF+UHF / ALL) and range scans still stopped on it.
static const uint32_t airbandDataFreqs[] = {
    13152500u, 13155000u, 13172500u, 13182500u,
};

static bool IsAirbandData(uint32_t f)
{
    if (f >= 13669500u && f <= 13700000u)       // VDL 136.700-136.975 (+-5 kHz)
        return true;
    for (uint8_t i = 0; i < ARRAY_SIZE(airbandDataFreqs); i++)
    {
        const uint32_t d = (f > airbandDataFreqs[i]) ? f - airbandDataFreqs[i]
                                                      : airbandDataFreqs[i] - f;
        if (d <= 100u)                           // +-1 kHz
            return true;
    }
    return false;
}

void SPECTRUM_LoadUserBlocks(void)
{
    uint32_t buf[1 + USER_BLOCK_MAX];
    PY25Q16_ReadBuffer(USER_BLOCK_ADDR, buf, sizeof(buf));
    userBlockCount = 0;
    if (buf[0] == USER_BLOCK_MAGIC) {
        for (uint8_t i = 0; i < USER_BLOCK_MAX; i++) {
            const uint32_t f = buf[1 + i];
            if (f >= 1400000u && f <= 116000000u)
                userBlocks[userBlockCount++] = f;
        }
    }
    userBlocksLoaded = true;
}

static void SaveUserBlocks(void)
{
    uint32_t buf[1 + USER_BLOCK_MAX];
    memset(buf, 0xFF, sizeof(buf));
    buf[0] = USER_BLOCK_MAGIC;
    for (uint8_t i = 0; i < userBlockCount; i++)
        buf[1 + i] = userBlocks[i];
    PY25Q16_WriteBuffer(USER_BLOCK_ADDR, buf, sizeof(buf), false);
}

static bool NearAnyTol(uint32_t f, const uint32_t *list, uint8_t n, uint32_t tol)
{
    for (uint8_t i = 0; i < n; i++) {
        const uint32_t d = (f > list[i]) ? f - list[i] : list[i] - f;
        if (d <= tol) return true;
    }
    return false;
}

static bool NearAny(uint32_t f, const uint32_t *list, uint8_t n)
{
    return NearAnyTol(f, list, n, BLOCK_TOL);
}

// Permanently excluded: user blocks + known internal spurs (+-1 kHz).
bool SPECTRUM_IsPermanentlyBlocked(uint32_t f)
{
    if (!userBlocksLoaded) SPECTRUM_LoadUserBlocks();
    return InBlockedRange(f) ||
           IsAirbandData(f) ||
           NearAny(f, userBlocks, userBlockCount) ||
           IsChipSpur(f);
}

static void AddUserBlock(uint32_t f);
// Close Call's BLOCK key adds to the same permanent list (shared, persisted).
void SPECTRUM_AddUserBlock(uint32_t f) { AddUserBlock(f); }

static void AddUserBlock(uint32_t f)
{
    if (f == 0 || NearAny(f, userBlocks, userBlockCount)) return;
    if (userBlockCount >= USER_BLOCK_MAX) {          // full: drop the oldest
        memmove(&userBlocks[0], &userBlocks[1], (USER_BLOCK_MAX - 1) * sizeof(uint32_t));
        userBlockCount = USER_BLOCK_MAX - 1;
    }
    userBlocks[userBlockCount++] = f;
    SaveUserBlocks();
}

static void ClearUserBlocks(void)
{
    userBlockCount = 0;
    SaveUserBlocks();
}      // SIDE1-blocked frequencies (10 Hz units)
static uint8_t  blacklistFreqsCount = 0;

const char *const bwOptions[] = {"25", "12.5", "6.25"};
const uint8_t modulationTypeTuneSteps[] = {100, 50, 10};
const uint8_t modTypeReg47Values[] = {1, 7, 5};

SpectrumSettings settings = {.stepsCount = STEPS_64,
                             .scanStepIndex = S_STEP_25_0kHz,
                             .frequencyChangeStep = 80000,
                             .scanDelay = 3200,
                             .rssiTriggerLevel = 150,
                             .backlightState = true,
                             .bw = BK4819_FILTER_BW_WIDE,
                             .listenBw = BK4819_FILTER_BW_WIDE,
                             .modulationType = false,
                             .dbMin = -130,
                             .dbMax = -50};

uint32_t fMeasure = 0;
uint32_t currentFreq, tempFreq;
uint16_t rssiHistory[128];
static uint8_t slotTouched[(ARRAY_SIZE(rssiHistory) + 7) / 8];

// Peak hold: tracks the highest Y per column with timed decay
static uint8_t  peakHoldY[128];       // Peak Y value per display column (0=top)
static uint8_t  peakHoldAge[64];      // Shared decay timer (1 per 2 columns)
#define PEAK_HOLD_DELAY  15           // Sweeps before decay starts
#define PEAK_HOLD_INIT   0xFF         // "no peak" sentinel (same as SPECTRUM_TOPY_SKIP)

// Cached REG_30 value for scan steps: avoids re-reading it on every SetFScan()
// call (saves 1 SPI read per step = fewer SPI bus events = less SPI-induced audio interference).
static uint16_t scanReg30 = 0;

// Bidirectional sweep: true = left→right (fStart→fEnd), false = right→left.
static bool scanForward = true;
// Alternate sweep start side across full sweep cycles to reduce directional bias.
static bool scanStartFromLeft = true;
// True until the opposite half-sweep is completed.
static bool scanReturnPending = true;

// Optional interlaced progression for large scans (>128 steps).
// 1 = enabled, 0 = disabled.
#ifndef SPECTRUM_INTERLACE_LARGE_SWEEPS
#define SPECTRUM_INTERLACE_LARGE_SWEEPS 1
#endif
#if SPECTRUM_INTERLACE_LARGE_SWEEPS
static uint16_t interlaceStride = 1;
static uint16_t interlacePhase = 0;
// Interlaced sweep resume: a lock at a phase end used to restart the whole
// sweep from phase 0 afterwards. On long sweeps (UHF/SATCOM, 2800 steps)
// any lock within the sweep meant the later phases were never scanned and
// the sweep never completed (graph stayed hidden). Now it continues.
static bool     resumeValid = false;
static uint16_t resumeI     = 0;
static uint32_t resumeF     = 0;
static uint32_t lockStartTick = 0;
#endif

// Incremental display: one framebuffer page sent per tick instead of a full
// BlitFullScreen burst.
static uint8_t renderPage = 0;

// Decoupled render timer: Render() fires every RENDER_PERIOD_TICKS ticks
// regardless of step count, keeping it above the ~9 Hz flutter-fusion
// threshold that would cause an audible "tac" if tied to the sweep rate.
static uint16_t renderTimer = 0;
#define RENDER_PERIOD_TICKS 20

// Several sweep steps per Tick(): keyboard poll, one LCD page and the render
// timer then run once per SCAN_STEPS_PER_TICK measurements instead of once
// per measurement, which speeds up large sweeps (airband: 760 steps).
#define SCAN_STEPS_PER_TICK 8

// Measured duration of the last completed full sweep (shown on the status
// row), in ms. 0 = not measured yet.
static uint32_t sweepStartTick = 0;
static uint16_t lastSweepMs    = 0;

// Disabling automatic DbMax and squelch trigger settings
static bool manualSetFlag = false;

typedef enum AutoSensitivityProfile
{
    AUTO_SENS_WEAK = 0,    // less sensitive (higher margin over noise)
    AUTO_SENS_NORMAL,      // default
    AUTO_SENS_STRONG,      // more sensitive (lower margin over noise)
    AUTO_SENS_N_ELEM
} AutoSensitivityProfile;

// Kept for the persisted settings layout — the auto profiles were replaced
// by the shared KA52M DynSQL gate (see below).
static AutoSensitivityProfile autoSensitivity = AUTO_SENS_NORMAL;

// Hysteresis and debounce for listen state.
// 1 RSSI unit ~= 0.5 dB.
#define LISTEN_OPEN_HYST_RSSI    4   // +2 dB above trigger to open
#define LISTEN_CLOSE_HYST_RSSI   4   // -2 dB below trigger to keep listening
#define LISTEN_RELEASE_LOW_COUNT 4   // consecutive low reads before release
#define LISTEN_DROP_EXIT_RSSI   20   // 10 dB abrupt drop => leave RX
static uint8_t listenLowCount = 0;
// "Stuck on noise" guard: during a lock track the lowest and highest level.
// Once the level has fallen >= 6 dB below what was heard (the transmission
// ended) and then sits at that low level (+-3 dB) for ~10 s, the residual
// is just noise that happens to sit above the gate (local interference,
// DX gate): release. A long steady transmission (ATIS) never drops, and a
// weaker reply in a conversation is above the quiet level, so neither is cut.
#define LISTEN_QUIET_SPREAD   12   // 6 dB: there was a real drop
#define LISTEN_QUIET_BAND      6   // 3 dB around the lowest level
#define LISTEN_QUIET_TICKS    31   // x 320 ms = ~10 s
static uint16_t lsnMin = 0, lsnMax = 0;
static uint8_t  lsnQuietTicks = 0;
// AM "carrier gone": an AM transmitter keeps its carrier up for the whole
// transmission (also between words), so when the level falls back to the
// noise floor this channel had before the lock, the transmission is over.
// Release after LISTEN_GONE_TICKS such reads (~0.65 s) - also in DX and
// whatever the gate: the gate-relative release below could hang on noise
// that hovered around "gate - 2 dB" (one higher read reset its count).
// Opening needs >= floor + 5 dB, release <= floor + 3 dB: 2 dB hysteresis.
#define LISTEN_GONE_MARGIN 6   // raw (0.5 dB): 3 dB over the floor
#define LISTEN_GONE_TICKS  2
static uint16_t lsnFloor = 0;          // the channel's noise floor at lock
static uint8_t  lsnGoneTicks = 0;
static uint16_t ScanFloorBase();
// DMR / TDMA digital detector (FM): the carrier is keyed in 30 ms bursts, so
// the level read every 20 ms jumps ~2 of every 3 samples; analog voice is
// steady. Sampled only during the first 0.5 s of a lock (25 reads), then
// the SPI stays quiet again. Digital -> muted, released and skipped.
#define DIG_WINDOW 25
#define DIG_SWING  12           // 6 dB
#define DIG_MIN     8
static uint8_t  digN = 0, digSwing = 0, digTick = 0;
static uint16_t digPrev = 0;
static bool     digFound = false;
static uint16_t listenPrevRssi = RSSI_MAX_VALUE;
#define NOISE_LVL_OFF       48   // stock KA52M NOISE LVL default (0..127)
#define NOISE_RELEASE_TICKS 10   // 10 x 100 ms of continuous static => release
#define NOISE_RECHECK_MS    100  // re-check period while muted on static
#define NOISE_SKIP_TICKS    3000 // 30 s (10 ms systick): skip a released static carrier
static uint8_t noiseHighCount = 0;
// Carriers released for sustained static (digital/encrypted, dead carriers):
// skipped for NOISE_SKIP_TICKS so the sweep does not re-lock on them every
// pass ("ttgg ttgg"). Time-limited, so a later voice call there is heard.
static uint32_t noiseSkipF[8];
static uint32_t noiseSkipUntil[8];
static uint8_t  noiseSkipLevel[8];   // escalation: 30 s, 1, 2, 4 min
static uint8_t  noiseSkipNext = 0;

static uint32_t AbsDiff(uint32_t a, uint32_t b) { return (a > b) ? a - b : b - a; }

// Skip carrier f for a while. The same carrier again (entry still in the
// table, also when expired) reuses its entry and doubles the time, max 4 min.
static void AddNoiseSkip(uint32_t f)
{
    uint8_t slot = noiseSkipNext;
    uint8_t lvl  = 0;
    for (uint8_t k = 0; k < ARRAY_SIZE(noiseSkipF); k++)
    {
        if (noiseSkipF[k] && AbsDiff(f, noiseSkipF[k]) <= 1249u)
        {
            slot = k;
            lvl  = (uint8_t)(noiseSkipLevel[k] < 3 ? noiseSkipLevel[k] + 1 : 3);
            break;
        }
    }
    if (slot == noiseSkipNext)
        noiseSkipNext = (uint8_t)((noiseSkipNext + 1) % ARRAY_SIZE(noiseSkipF));
    noiseSkipF[slot]     = f;
    noiseSkipLevel[slot] = lvl;
    noiseSkipUntil[slot] = gGlobalSysTickCounter + ((uint32_t)NOISE_SKIP_TICKS << lvl);
}

// An active (not expired) skip within tol of f?
static bool NearActiveSkip(uint32_t f, uint32_t tol)
{
    for (uint8_t k = 0; k < ARRAY_SIZE(noiseSkipF); k++)
        if (noiseSkipF[k] && AbsDiff(f, noiseSkipF[k]) <= tol &&
            (int32_t)(noiseSkipUntil[k] - gGlobalSysTickCounter) > 0)
            return true;
    return false;
}
static uint32_t lastNoiseRelF = 0;   // 1st static release only remembers it
static uint16_t autoNoiseFloor = RSSI_MAX_VALUE;

// --- KA52M DynSQL gate + sweep sources -----------------------------------
// The capture gate is a tracked noise baseline (scanFloor) plus the shared
// DynSQL value D (see close_call.c). F+7/F+8 select the sweep source:
// range around the VFO, memory channels of the active scan list, or band
// entries stored in the last SPECTRUM_MAX_BANDS channel slots.
static uint16_t scanFloor = 0;
static ModulationMode_t scanBaseModulation = MODULATION_FM; // VFO demod at entry
static bool graphWarmup = false; // hide the graph until the first sweep settles
static uint8_t warmCount = 0;     // channel sweeps: settled readings so far
static uint32_t warmStartTick = 0; // graph hidden at most 3 s after entry

// Per-position noise bins for the channel sweep (position = i & 127): each
// channel is gated against its OWN noise instead of the average of the whole
// list, so empty/static channels stop opening 24/7 at a low D.
// One slot per entry of the built-in lists (CIV+MIL 387, MIL 230, CIV 163), so
// no two entries (e.g. VHF 120 MHz and UHF 398 MHz noise) share a bin.
#define CHAN_FLOOR_SLOTS 388
static uint16_t chanFloorSlots[CHAN_FLOOR_SLOTS];   // per CHANNEL (not sweep position)
static uint16_t peakCh = 0;          // channel of `peak` in a channel sweep
static uint16_t sweepPeakCh = 0;     // channel of scanInfo.fPeak
// Scan-to-main resume: keep the learned noise floors / skips of the same scan
static bool     keepFloorsReq = false, keepFloorsNow = false;
static uint8_t  handList = 0;
static uint16_t handCh = 0;
static void HotOwnerCheck(void);
static void DecayStrikes(void);

enum
{
    SCAN_SRC_RANGE = 0,
    SCAN_SRC_CHANNELS = 1,
    SCAN_SRC_BANDS = 2
};
static uint8_t scanSource = SCAN_SRC_RANGE;
static uint8_t requestedScanSource = SCAN_SRC_RANGE;

#define SPECTRUM_MAX_BANDS 50
typedef struct
{
    uint32_t start;
    uint32_t stop;
    char name[12];
} SpectrumBand_t;

static SpectrumBand_t scanBands[SPECTRUM_MAX_BANDS];
static bool    bandMenuOpen = false;   // MENU band picker overlay (band scan)
static uint8_t bandMenuSel  = 0;
#define BAND_MENU_VISIBLE 6
static uint8_t scanBandCount = 0;
static uint8_t scanBandIndex = 0;

// Fixed-band presets (Quick Menu AIRBAND / PMR446): one built-in band entry
// swept with its own step, demodulation and listen filter. The user's saved
// spectrum step/filter are left untouched (see SaveSettings).
typedef struct
{
    uint32_t start;
    uint32_t stop;
    char     name[12];
    uint8_t  stepIdx;
    uint8_t  modulation;
    uint8_t  listenBw;
} SpectrumPreset_t;

// Upper end stops at 136.675: 136.700-136.975 MHz is the ACARS/VDL2 data
// segment (buzzing/beeping, never voice).
static const SpectrumPreset_t presetAirband = {
    11800000u, 13667500u, "AIRBAND", S_STEP_25_0kHz, MODULATION_AM, BK4819_FILTER_BW_WIDE};
static const SpectrumPreset_t presetPmr = {
    44600625u, 44619375u, "PMR446", S_STEP_12_5kHz, MODULATION_FM, BK4819_FILTER_BW_NARROW};
// Quick UHF survey 400-470 MHz: 25 kHz raster (2801 steps) measured with the
// widest RF filter so channels on the 12.5 kHz in-between raster still show;
// the lock is fine-tuned +-12.5 kHz in TuneToPeak.
static const SpectrumPreset_t presetUhf = {
    40000000u, 47000000u, "UHF", S_STEP_25_0kHz, MODULATION_FM, BK4819_FILTER_BW_NARROW};
// REG_43 for the UHF survey sweep: RF filter 5.5 kHz (x2 in 25k mode = widest)
#define UHF_SURVEY_REG43 0x7628u
// SATCOM: all satellite downlinks a handheld can hear, one band per UP/DOWN.
// Swept like the UHF survey (25 kHz raster, widest measuring filter, lock
// fine-tuned +-6.25/12.5 kHz) and listened on wide FM with AFC forced on so
// Doppler / off-raster carriers stay centred.
static const SpectrumPreset_t presetSatcom = {
    24300000u, 27000000u, "MILSAT", S_STEP_25_0kHz, MODULATION_FM, BK4819_FILTER_BW_WIDE};
static const struct { uint32_t start, stop; char name[12]; } satcomBands[] = {
    {24300000u, 27000000u, "MILSAT"},    // UHF MILSATCOM downlinks (UFO/FLTSAT)
    {14580000u, 14600000u, "SAT 2M"},    // amateur sats + ISS 145.800 FM
    {43500000u, 43800000u, "SAT 70CM"},  // amateur sat downlinks (SO-50 ...)
    {29200000u, 31800000u, "MILSAT UP"}, // MILSATCOM uplinks (ground terminals)
};

// UHF SCAN sub-bands (UP/DOWN): the full survey plus smaller, faster parts.
static const struct { uint32_t start, stop; char name[12]; } uhfBands[] = {
    {40000000u, 47000000u, "UHF"},       // all, 2801 steps
    {43000000u, 44000000u, "430-440"},   // 70 cm amateur, repeaters
    {44000000u, 45000000u, "440-450"},   // PMR446, LPD, business
    {45000000u, 47000000u, "450-470"},   // business / DMR
    {40000000u, 43000000u, "400-430"},
};

// MIL AIR: military aviation UHF AM band 225-400 MHz, 25 kHz raster, in
// five parts on UP/DOWN (<= 1601 steps each); the C2000/TETRA parts
// 380-385 / 390-395 are blocked and skipped.
static const SpectrumPreset_t presetMil = {
    22500000u, 26250000u, "MIL AIR", S_STEP_25_0kHz, MODULATION_AM, BK4819_FILTER_BW_WIDE};
static const struct { uint32_t start, stop; char name[12]; } milBands[] = {
    {22500000u, 26250000u, "MIL 225-262"},   // incl. 243.000 guard
    {26250000u, 30000000u, "MIL 262-300"},
    {30000000u, 34000000u, "MIL 300-340"},
    {34000000u, 38000000u, "MIL 340-380"},
    {38000000u, 40000000u, "MIL 380-400"},   // 385-390, 395-400 (Rapcon West)
};

static const SpectrumPreset_t *activePreset = 0;

// UHF / SATCOM survey sweeps: coarse 25 kHz raster, widest filter, fine-tune.
static bool IsSurveyPreset(void)
{
    return activePreset == &presetUhf || activePreset == &presetSatcom;
}



// UHF SCAN speed test (keys 1/7): the settle wait per sweep step, as the
// max number of glitch-counter polls before the RSSI read. S1 = 50 = the
// proven wait every scan uses. Lower = faster sweep; too low and the chip is
// read before it settles (empty spectrum, false locks). Kept until power off.
// Scan speed (key 7 cycles, every spectrum scan): the settle wait per sweep
// step as the max number of glitch-counter polls before the RSSI read.
// NORMAAL = 50 = the proven wait. Faster = shorter wait: quicker sweeps but
// weak signals read lower (less sensitive). Kept until power off.
static const uint8_t speedGuard[] = {50, 35, 25, 18, 12};
static const char *const speedName[] = {"NORMAAL", "SNEL", "SNELLER", "SNELST", "ULTRA"};
static uint8_t scanSpeed = 0;
// survey diagnostics on screen: zooms / opens since the scan started
static uint16_t statZooms = 0, statOpens = 0, statAudible = 0;
static uint8_t  lastListenNoise = 0;    // REG_65 of the last listen tick
// Survey diagnostics: best hit excess over its column floor in the last
// completed sweep (dB + frequency), and why the last zoom did not open:
// M = not 6 dB over the zoom's median, G = below the dBm gate,
// C = failed the open confirmation, O = opened. Zoom best level in dBm.
static int16_t  sweepBestEx = -999, lastBestEx = -999;
static uint32_t sweepBestF = 0, lastBestF = 0;
static char     lastZoomWhy = '-';
static int16_t  lastZoomDbm = 0;
static bool     listenHeard = false;    // this lock already counted as audible
static bool    zoomActive = false;   // survey zoom running: full proven wait
// Spans already zoomed this sweep without a result: a later hit inside one
// of them is not zoomed again (successive zooms crept along a busy area).
static uint32_t zoomDoneLo[6], zoomDoneHi[6];
static uint8_t  zoomDoneN = 0;

// Aviation scans (AIRBAND SCAN, MIL AIR SCAN, MIL LIST) share two extras.
// "DX" (key 1): reach further. Opens 6 dB below the user's minimum dBm,
// accepts a less steady level when confirming the open (weak, fading
// aircraft) and holds a fading carrier ~3 s instead of ~1.3 s before
// resuming the sweep. Kept until power off; shown as "DX" on the status row.
#define AIR_DX_DB          6
#define AIR_DX_RELEASE_LOW 10
static bool airDx = false;
// Key 6 cycles the AM receive settings used while listening (the sweep keeps
// its own). Kept until power off, shown on the status row:
//   0 NORM - chip AGC with the normal tables (the proven default)
//   1 KA   - KA-52M V8 AM setup: tables REG_10..13 = 007A/027B/037B/03BE,
//            REG_14 = 0, AGC thresholds REG_49 = 0x1920 (engage from ~32/50
//            dB instead of 66/84), REG_7B = 0x8420, chip AGC on, normal IF
//            (REG_3D = 0x2AAB) instead of zero-IF
//   2 KAF  - the older KA-52M source (github igimalek/FW-KA52M-K1-K5V3):
//            chip AGC OFF at fixed maximum gain (REG_13 0x03DF), its stock
//            tables REG_14 0x0210, REG_49 0x2AB2, REG_7B 0x73DC, normal IF
//   3 AMF  - the main screen's software AM servo (am_fix): chip AGC off, the
//            servo steers REG_13 every 10 ms to keep the AM detector just
//            below clipping (no distortion on strong aircraft, full gain on
//            weak ones). Its noise gate stays off: the scan has its squelch.
#define AIR_MODE_KA   1
#define AIR_MODE_KAF  2
#define AIR_MODE_AMF  3
#define AIR_MODES     4
static uint8_t airKa = 0;
static bool airKaApplied = false;
static uint32_t amfLastTick = 0;
static bool AviationScan(void);           // defined with the MIL LIST table
static bool CivListActive(void);          // CIV LIST running (same place)
static bool CivMilActive(void);           // CIV+MIL LIST running
static bool AirDxOn(void)
{
    return airDx && AviationScan();
}

static bool AmfActive(void)
{
    return airKaApplied && airKa == AIR_MODE_AMF && isListening;
}

static void AirKaApply(void)
{
    if (airKa == AIR_MODE_AMF)
    {
        BK4819_SetAGC(false);           // fixed index 3 = REG_13, servo-driven
        BK4819_InitAGC(MODULATION_AM);
        AM_fix_enable(true);
        AM_fix_reset();                 // start at full gain, attack on strong
        AM_fix_apply_gain();
        amfLastTick = gGlobalSysTickCounter;
        airKaApplied = true;
        return;
    }
    if (airKa == AIR_MODE_KAF)
    {
        BK4819_WriteRegister(BK4819_REG_10, 0x0318);
        BK4819_WriteRegister(BK4819_REG_11, 0x033A);
        BK4819_WriteRegister(BK4819_REG_12, 0x03DB);
        BK4819_WriteRegister(BK4819_REG_13, 0x03DF);
        BK4819_WriteRegister(BK4819_REG_14, 0x0210);
        BK4819_WriteRegister(BK4819_REG_49, 0x2AB2);
        BK4819_WriteRegister(BK4819_REG_7B, 0x73DC);
        BK4819_SetAGC(false);           // fixed gain, index 3 = REG_13 (max)
        BK4819_WriteRegister(BK4819_REG_3D, 0x2AAB);
        airKaApplied = true;
        return;
    }
    BK4819_WriteRegister(BK4819_REG_10, 0x007A);
    BK4819_WriteRegister(BK4819_REG_11, 0x027B);
    BK4819_WriteRegister(BK4819_REG_12, 0x037B);
    BK4819_WriteRegister(BK4819_REG_13, 0x03BE);
    BK4819_WriteRegister(BK4819_REG_14, 0x0000);
    BK4819_WriteRegister(BK4819_REG_49, 0x1920);
    BK4819_WriteRegister(BK4819_REG_7B, 0x8420);
    BK4819_SetAGC(true);
    BK4819_WriteRegister(BK4819_REG_3D, 0x2AAB);
    airKaApplied = true;
}

static void AirKaRestore(void)
{
    if (!airKaApplied) return;
    airKaApplied = false;
    RADIO_InvalidateAGC();          // next RADIO_SetupAGC rewrites the tables
    BK4819_WriteRegister(BK4819_REG_3D,
                         settings.modulationType == MODULATION_AM ? 0 : 0x2AAB);
}

// AMF: run the servo on the 10 ms systick while listening (called every
// tick; does nothing between systick steps).
static void AmfService(void)
{
    if (!AmfActive() || settings.modulationType != MODULATION_AM)
        return;
    const uint32_t now = gGlobalSysTickCounter;
    if (now == amfLastTick)
        return;
    const uint32_t dt = now - amfLastTick;
    amfLastTick = now;
    AM_Fix_ProcessTicks(fMeasure, (uint8_t)(dt > 10u ? 10u : dt), false);
}


// Status-row tag of an aviation scan with DX / a listen mode on, e.g.
// "AIR DX KA", "MIL AMF".
static void AirModeTag(char *buf, size_t len)
{
    static const char *const modeName[AIR_MODES] = {"", " KA", " KAF", " AMF"};
    snprintf(buf, len, "%s%s%s",
             activePreset == &presetAirband ? "AIR" : CivListActive() ? "CIV" :
             CivMilActive() ? "C+M" : "MIL",
             airDx ? " DX" : "", modeName[airKa % AIR_MODES]);
}

// Listen filter. AIR DX listens through the narrower RF filter (12.5k mode,
// 5.5 kHz): AM voice needs only +-3 kHz, so once the lock is centred on its
// 8.33 kHz channel the narrower filter lets less noise through (weak/far).
static uint16_t ListenBWReg(void)
{
    return listenBWRegValues[settings.listenBw];   // (DX narrow filter removed:
                                                    // it relied on the centring)
}

// Survey noise floor per display column (UHF/SATCOM): learned from the
// coarse readings (same speed, same scale) as each column's per-sweep
// minimum, falls fast / rises slowly. A hit must stand FLOOR_MARGIN above
// its own column's floor (and above the user's dBm): busy/noisy stretches
// (420/430 MHz) stop triggering, quiet stretches show weak carriers.
#define FLOOR_MARGIN 12u                // raw RSSI (0.5 dB) = 6 dB (zoom median)
#define COL_HIT_MARGIN 16u              // 8 dB over the column's typical level
static uint16_t colFloor[128];          // 0 = not learned (typical = mean)
static uint16_t colSum[128];            // this sweep: sum / count of readings
static uint8_t  colCnt[128];
static bool     floorsLearned = false;
// per-phase hit candidate: largest excess over its column floor
static uint32_t candF = 0;
static uint16_t candR = 0, candI = 0;
static int16_t  candExcess = 0;
static uint32_t lastZoomFailF = 0;      // 2nd failed zoom in a row -> skip

static void ResetSurveyFloors(void)
{
    statZooms = statOpens = statAudible = 0;
    sweepBestEx = lastBestEx = -999;
    sweepBestF = lastBestF = 0;
    lastZoomWhy = '-';
    memset(colFloor, 0, sizeof(colFloor));
    memset(colSum, 0, sizeof(colSum));
    memset(colCnt, 0, sizeof(colCnt));
    floorsLearned = false;
    candF = 0;
    lastZoomFailF = 0;
}

// Steady-carrier detector (AM listening): a voice carrier's RSSI moves with
// the modulation; an internal birdie (heard as a pure tone or plain hiss) or
// a data/interference carrier sits dead flat. If the RSSI spread over
// STEADY_TICKS listen ticks (~3 s) stays within STEADY_SPREAD raw units, the
// frequency is blocked for the session and the scan moves on.
#define STEADY_TICKS   8
#define STEADY_SPREAD  4    // 2 dB
static uint16_t steadyMin = 0xFFFF, steadyMax = 0;
static uint8_t  steadyCount = 0;
static const SpectrumPreset_t *requestedPreset = 0;

static uint16_t scanChannel = 0;        // current MR channel during the sweep
static uint16_t scanChannelFirst = 0;
// Built-in frequency lists (quick menu MIL / CIV / CIV+MIL / SAT LIST), swept
// as a channel scan. Every entry carries a name: the bottom row shows the
// name of the last channel a lock was heard on. 10 Hz units.
typedef struct
{
    uint32_t    f;
    const char *n;
} ListEntry_t;

// MIL LIST: military aviation frequencies (NL / NATO). Compiled from
// scannerforum.nl threads "Nederlandse Mil Air frequenties" (2019-2020,
// incl. CRC "Bandbox"/QRA/GCI channels), "F35 komende weken in Gilze", a
// 2025 scannerluisteren.nl list and discriminator.nl
// "Luchtvaartfrequenties" (04-09-2023: its military section, the UHF of the
// civil fields / FIC / Maastricht Mil, and the DHC helicopter low-VHF
// 31-58 MHz tactical channels, which are FM). Names from that document;
// entries only in the forum lists carry a generic name ("Mil UHF").
// CIV LIST: civil aviation 118-137 MHz in NL from the same document
// (Schiphol, Amsterdam ACC / FIC, regional airports, small fields,
// company / handling / de-icing, general, Maastricht UAC); ACARS / VDL left
// out. SAT LIST: UHF SATCOM 25 kHz downlinks 243-270 MHz reported active by
// UR4UNR "SATCOM FREQUENCY" (June 2026), named by satellite; FM with AFC.
// CIV+MIL: both, sorted, military entries that duplicate a civil one
// (within 1 kHz) dropped.
static const ListEntry_t milList[] = {
    {3137500u, "Gilze Ops Ctrl Center (Prim)"},
    {4027500u, "Gilze 301 Sqn Tactical"},
    {4065000u, "Gilze 300 Sqn Tactical"},
    {4112500u, "Gilze Ops Ctrl Center (Sec)"},
    {4625000u, "Gilze 298 Sqn Ops"},
    {4895000u, "Gilze 301 Sqn Tactical"},
    {5080000u, "Gilze 298 Sqn Tactical"},
    {5715000u, "Gilze 300 Sqn Ops"},
    {5855000u, "Gilze 301 Sqn Ops"},
    {11857500u, "CAPP RAPCON North (Backup)"},
    {11937500u, "Cornfield Range"},
    {12012500u, "De Kooy Tower"},
    {12042500u, "Woensdrecht Tower"},
    {12070000u, "Leeuwarden Tower"},
    {12082500u, "Lelystad App (Sec)"},
    {12167500u, "Leeuwarden Ground"},
    {12172500u, "De Kooy Ground"},
    {12192500u, "K-apron Schiphol-East (general a"},
    {12210000u, "Woensdr NATO Tower"},
    {12317500u, "EHV RAPCON South"},
    {12330000u, "De Kooy Final"},
    {12357500u, "Gilze Arrival / RAPCON West"},
    {12422500u, "De Kooy Arrival"},
    {12452500u, "Eindhoven Arrival"},
    {12512500u, "Woensdr 131 EMVO Sqn A/A"},
    {12532500u, "Gilze-Rijen Tower"},
    {12592500u, "DutchMil Radar Lower 2"},
    {12602500u, "Eindhoven Info (ATIS)"},
    {12835000u, "DutchMil Radar Lower 1"},
    {12891667u, "Mil VHF"},
    {12899166u, "Gilze Monitor"},
    {12992500u, "Deelen Tower"},
    {13100000u, "Eindhoven Tower"},
    {13140000u, "Eelde Noord Nederlandse Aeroclub"},
    {13150000u, "A'dam Heliport/Heliport Ops"},
    {13180000u, "SPL Menzies Aviation Handling"},
    {13187500u, "SPL Jet Support Ops"},
    {13191666u, "EHV 334/336 Sqn Ops \"Whitehorse\""},
    {13196667u, "Mil VHF"},
    {13202500u, "Leeuwarden Arrival"},
    {13235000u, "DutchMil Flight Info"},
    {13252500u, "Eindhoven Arrival (VFR traffic c"},
    {13300833u, "De Kooy Info (ATIS)"},
    {13607500u, "Volkel Tower"},
    {13807500u, "Cornfield Range"},
    {13847500u, "Gilze 298 Sqn A/A"},
    {13852500u, "Volkel 312/313 Sqn A/A QRA"},
    {13857500u, "MUAC (GAT SpecOps North 1)"},
    {13870000u, "Volkel 312/313 Sqn A/A \"Metal\" /"},
    {13872500u, "Gilze 298 Sqn MAOT"},
    {13887500u, "Gilze 298 Sqn MAOT"},
    {13890000u, "LWD 322 Sqn A/A \"Lightning\""},
    {13907500u, "Volkel 312/313 Sqn A/A \"Hammer\" "},
    {13915000u, "Gilze 301 Sqn A/A"},
    {13917500u, "LWD 322 Sqn A/A \"Killer\""},
    {13937500u, "Gilze 300 Sqn A/A"},
    {13940000u, "Woensdr 131 EMVO Sqn A/A"},
    {13942500u, "Mil A/A VHF"},
    {13950000u, "Gilze DHC (Air-Ground / Inflight"},
    {14012500u, "LWD 322 Sqn A/A QRA"},
    {14015000u, "Gilze 298 Sqn MAOT Fire Bucket O"},
    {14017500u, "Volkel Wing Ops \"Colby\""},
    {14057500u, "LWD 322 Sqn A/A \"Blade\""},
    {14062500u, "Mil A/A VHF"},
    {14067500u, "Volkel 312/313 Sqn A/A \"Burst\" /"},
    {14077500u, "LWD Wing Ops"},
    {14085000u, "Gilze 298 Sqn A/A"},
    {14087500u, "Mil A/A VHF"},
    {14095000u, "LWD 322 Sqn A/A \"Saw\"/ \"Slammer\""},
    {14122500u, "Mil A/A VHF"},
    {14145000u, "LWD 322 Sqn A/A \"Polly\""},
    {14167500u, "LWD 322 Sqn A/A \"Pain\""},
    {14185000u, "LWD 322 Sqn F-35 A/A \"Bolt\" / \"S"},
    {14202500u, "Mil A/A VHF"},
    {14207500u, "Volkel 312/313 Sqn A/A \"Bonzo\""},
    {14212500u, "Volkel 312/313 Sqn A/A \"Fist\" / "},
    {14220000u, "LWD 322 Sqn A/A \"Cobra\""},
    {14227500u, "Volkel 312/313 Sqn A/A \"King\" / "},
    {14235000u, "Gilze 301 Sqn A/A"},
    {14242500u, "Volkel 312/313 Sqn A/A \"Bulldog\""},
    {14247500u, "Volkel 312/313 Sqn A/A \"Tiger\""},
    {14252500u, "LWD 322 Sqn A/A \"Jedi\" / \"Dawg\""},
    {14257500u, "LWD 322 Sqn A/A \"Jedi\""},
    {14260000u, "Mil A/A VHF"},
    {14270000u, "Woensdr 131 EMVO Sqn A/A"},
    {14275000u, "Mil A/A VHF"},
    {14297500u, "Volkel 312/313 Sqn A/A \"Sting\" /"},
    {14325000u, "Gilze 301 Sqn A/A"},
    {14327500u, "Volkel 312/313 Sqn A/A \"Bullet\" "},
    {14362500u, "Gilze 300 Sqn A/A"},
    {14365000u, "Mil A/A VHF"},
    {23972500u, "LWD 322 Sqn A/A"},
    {23980000u, "Mil UHF"},
    {24155000u, "Eindhoven Tower"},
    {24160000u, "Politie"},
    {24162500u, "LWD 322 Sqn A/A"},
    {24300000u, "Int UHF Emergency"},
    {24442500u, "Mil UHF"},
    {24475000u, "MUAC Mil AAR Monitor"},
    {24482500u, "Bandbox QRA (Sec)"},
    {24485000u, "Mil UHF"},
    {24527500u, "LWD 322 Sqn A/A"},
    {24545000u, "Bandbox LWD/VKL ch 25"},
    {24565000u, "LWD 322 Sqn A/A"},
    {24570000u, "Bandbox LWD/VKL ch 20"},
    {24775000u, "Volkel Inflight Report"},
    {24780000u, "MUAC (GAT SpecOps West 1)"},
    {25120000u, "EHV Multinational Multi Role Tan"},
    {25302500u, "LWD 322 Sqn A/A"},
    {25312500u, "Bandbox LWD/VKL ch 26"},
    {25340000u, "LWD 322 Sqn A/A"},
    {25342500u, "Bandbox LWD/VKL ch 18"},
    {25487500u, "Gilze 299 Sqn Ops"},
    {25560000u, "MUAC (GAT SpecOps North 2)"},
    {25630000u, "EHV 336 Sqn Tactical"},
    {25780000u, "LWD Discrete Emergency"},
    {25800000u, "Bandbox LWD/VKL ch 21"},
    {25925000u, "DutchMil Radar Lower 1"},
    {25947500u, "FIC A'dam Info (N 53N)"},
    {26100000u, "Mil UHF"},
    {26262500u, "Bandbox QRA (Prim)"},
    {26597500u, "Eindhoven Arrival"},
    {26600000u, "Gilze 298 Sqn A/A"},
    {27010000u, "CAPP Mon TMA-G"},
    {27017500u, "Gilze 298 Sqn A/A"},
    {27672500u, "ACC Radar East / Northeast"},
    {27735000u, "Gilze-Rijen Tower"},
    {27745000u, "Bandbox LWD/VKL ch 29"},
    {27812500u, "Gilze-Rijen Ground"},
    {28090000u, "Gilze 300 Sqn A/A"},
    {28147500u, "Gilze RAPCON West"},
    {28160000u, "Gilze 300 Sqn Ops"},
    {28235000u, "Eelde App"},
    {28307500u, "Bandbox ?"},
    {28447500u, "LWD RAPCON North"},
    {28505000u, "CAPP RAPCON South (Backup)"},
    {29110000u, "Volkel Tower"},
    {29120000u, "Volkel Arrival"},
    {29165000u, "Cornfield Range (Prim)"},
    {29195000u, "CAPP Mon TMA-A"},
    {29265000u, "Mil UHF"},
    {29277500u, "MUAC Jever en Jever High"},
    {29372500u, "LWD 322 Sqn A/A"},
    {29460000u, "Bandbox ?"},
    {29490000u, "Mil UHF"},
    {29500000u, "Mil UHF"},
    {29857500u, "EHV 334/336 Sqn Ops \"Whitehorse\""},
    {29895000u, "Bandbox LWD/VKL ch 24"},
    {30120000u, "De Kooy Wing Ops \"Homeplate'"},
    {30717500u, "Woensdr 131 EMVO PC-7 Demo Team"},
    {31237500u, "SPL General UHF frequency"},
    {31240000u, "Deelen Tower"},
    {31362500u, "Gilze 300 Sqn Tactical"},
    {31460000u, "MUAC (GAT SpecOps South)"},
    {31505000u, "MUAC Mil (Tanker Control)"},
    {31582500u, "Rotterdam App"},
    {31587500u, "Bandbox Contactfrequency + LWD/V"},
    {31607500u, "Bandbox LWD/VKL ch 23"},
    {31767500u, "Mil UHF"},
    {33005000u, "Mil UHF"},
    {33110000u, "Mil UHF"},
    {33305000u, "Mil UHF"},
    {33530000u, "Mil UHF"},
    {33575000u, "Eindhoven Ground"},
    {33632500u, "DutchMil Radar Lower 2"},
    {33635000u, "MUAC (KOKSY High/Low en NICKY Hi"},
    {33847500u, "Volkel 312 Sqn Ops \"Tiger\""},
    {33887500u, "MUAC (LUX High/Low en OLNO High/"},
    {33900000u, "Woensdrecht Tower"},
    {33970000u, "Leeuwarden Arrival"},
    {33987500u, "Gilze 301 Sqn A/A"},
    {33992500u, "MUAC (GAT SpecOps East)"},
    {34015000u, "Mil UHF"},
    {34085000u, "Beek App"},
    {34127500u, "Mil UHF"},
    {34160000u, "DutchMil Flight Info"},
    {34220000u, "DutchMil Backup"},
    {34260000u, "Gilze 301 Sqn Tactical"},
    {34265000u, "MUAC Ruhr/Ruhr High"},
    {34325000u, "LWD 322 Sqn A/A"},
    {34332500u, "Gilze 298 Sqn Ops"},
    {34485000u, "Leeuwarden Tower"},
    {35530000u, "Bandbox ?"},
    {35562500u, "Bandbox LWD/VKL ch 22"},
    {35575000u, "Gilze 301 Sqn Ops"},
    {35687500u, "Woensdrecht Ground"},
    {35747500u, "CAPP Mon TMA-D (Gilze-Rijen)"},
    {35910000u, "De Kooy Final"},
    {35945000u, "MUAC Delta/Delta Middle/Delta Hi"},
    {35997500u, "Gilze Arrival"},
    {36010000u, "Mil UHF"},
    {36020000u, "Gilze 301 Sqn A/A"},
    {36047500u, "DutchMil Radar Upper"},
    {36087500u, "Mil UHF"},
    {36230000u, "Woensdr NATO App"},
    {36252500u, "Leeuwarden Ground"},
    {36287500u, "SPL Tower UHF"},
    {36295000u, "Volkel 312 Sqn Inflight"},
    {36320000u, "LWD Wing Ops \"Greenhouse\""},
    {36352500u, "Volkel 313 Sqn Inflight"},
    {36880000u, "Bandbox ?"},
    {36962500u, "FIC A'dam Info (S 53N)"},
    {37030000u, "Cornfield Range (Sec)"},
    {37065000u, "Woensdrecht Arrival"},
    {37152500u, "Mil UHF"},
    {37215000u, "De Kooy Arrival"},
    {37447500u, "Gilze 298 Sqn A/A"},
    {37452500u, "Politie"},
    {37667500u, "Mil UHF"},
    {37677500u, "Bandbox ?"},
    {37775000u, "Mil UHF"},
    {37792500u, "CAPP Mon TMA-D (Volkel)"},
    {37807500u, "Gilze 298 Sqn Tactical"},
    {37827500u, "Gilze Wing Ops"},
    {37937500u, "LWD 322 Sqn A/A"},
    {37975000u, "De Kooy Tower"},
    {37985000u, "Gilze 300 Sqn A/A"},
    {38677500u, "Volkel Ground"},
    {38702500u, "LWD 322 Sqn \"Polly\" Ops"},
    {38750000u, "Gilze 301 Sqn A/A"},
    {38760000u, "ACC Radar South / West / Northwe"},
    {38852500u, "EHV RAPCON South"},
    {38860000u, "Volkel Wing Ops"},
    {38932500u, "Mil UHF"},
    {39757500u, "Woensdr 131 EMVO Ops"},
    {39802500u, "MUAC (GAT SpecOps West 1)"},
    {39805000u, "Bandbox LWD/VKL ch 16"},
    {39972500u, "Deelen RAPCON West"},
    {39975000u, "MUAC (GAT SpecOps North 1)"},
    {39980000u, "MUAC Mil AAR Monitor"},
};

static const ListEntry_t civList[] = {
    {11807500u, "SPL App/Dep (Sec)"},
    {11810000u, "SPL Tower RWY 18C/36C"},
    {11814166u, "Nationaal Paracentrum Teuge"},
    {11820000u, "Rotterdam Tower"},
    {11827500u, "SPL Tower RWY 18R/36L"},
    {11832500u, "Oostwold Radio"},
    {11835000u, "Ameland Radio"},
    {11840000u, "SPL Arr (Prim)"},
    {11870000u, "Eelde Tower"},
    {11880000u, "ACC Arr via holding SUGOL"},
    {11895000u, "SPL Tower Backup"},
    {11905000u, "SPL App/Dep TMA East"},
    {11917500u, "FIC A'dam Info (N 53N)"},
    {11922500u, "SPL Tower Prim + RWY 04/22 and 1"},
    {11925000u, "Midden-Zeeland Radio"},
    {11930000u, "Texel Radio"},
    {11947500u, "Beek Tower"},
    {11965000u, "Drachten Radio"},
    {11970000u, "Eelde App / Regional Guard"},
    {11995000u, "Twente Radio"},
    {12020000u, "Beek App (Sec)"},
    {12030000u, "Eelde App"},
    {12055000u, "ACC Arr via holding ARTIP"},
    {12065000u, "Seppe Radio"},
    {12072500u, "Lelystad Info"},
    {12082500u, "Lelystad App (Sec)"},
    {12085833u, "MUAC Holstein Sect (FL245-355)"},
    {12087500u, "Discrete Emergency"},
    {12100000u, "Teuge Radio"},
    {12120000u, "SPL App/Dep TMA West"},
    {12130000u, "SPL KLM Snowdesk (Remote De-icin"},
    {12150000u, "Int VHF Emergency"},
    {12154166u, "Lelystad Baankanaal"},
    {12155833u, "SPL Ground RWY 18R"},
    {12159166u, "SPL Ground Backup"},
    {12160000u, "SPL KLM PAD-control De-icing"},
    {12160833u, "Eelde Brandweer/Havendienst"},
    {12165000u, "SPL Outbound planner"},
    {12170000u, "SPL Ground RWY 06/24"},
    {12171666u, "SPL KLM De-icing P10"},
    {12174166u, "SPL KLM De-icing P16"},
    {12175000u, "RTM Baankanaal"},
    {12177500u, "SPL Aproncontrol South"},
    {12180000u, "SPL Ground RWY 04/22 09/27 36R"},
    {12182500u, "SPL Aproncontrol (Backup)"},
    {12187500u, "SPL Aproncontrol North"},
    {12190000u, "SPL Ground RWY 18C/36C"},
    {12192500u, "K-apron Schiphol-East (general a"},
    {12195000u, "RTM Airside Ops Manager"},
    {12197500u, "SPL Clearance delivery (start-up"},
    {12215000u, "Budel radio"},
    {12217500u, "Rotterdam Delivery"},
    {12218333u, "MUAC Munster Sect (FL245-355)"},
    {12220000u, "SPL Departure Info"},
    {12225000u, "Ballonvaart"},
    {12235000u, "Airshow Support Team"},
    {12247500u, "Zweefvliegen"},
    {12250000u, "Zweefvliegen"},
    {12280000u, "Valschermspringers"},
    {12281666u, "Nationaal Paracentrum Teuge"},
    {12283333u, "MUAC Ruhr High (Above FL355)"},
    {12295000u, "Offshore (S 53N)"},
    {12299166u, "Rotterdam App (Prim)"},
    {12310000u, "SAR"},
    {12335000u, "Zweefvliegen"},
    {12337500u, "Zweefvliegen"},
    {12340000u, "Air-Air int"},
    {12342500u, "Ultra Lights"},
    {12345000u, "Air-Air int"},
    {12347500u, "Air-Air int"},
    {12350000u, "Zweefvliegen"},
    {12355000u, "Vliegclub Rotterdam"},
    {12367500u, "Lelystad Delivery (Prim)"},
    {12370000u, "ACC Radar sect 5 (North-West)"},
    {12382500u, "Lelystad Delivery/Tower (Sec)"},
    {12385000u, "ACC Radar sect 3 (South outbound"},
    {12397500u, "Beek App (Prim)"},
    {12430000u, "FIC A'dam Info (Over land)"},
    {12443333u, "MUAC Ruhr Sect (FL245-355)"},
    {12457500u, "Beek Maastricht Info"},
    {12487500u, "ACC Radar sect 2 (East outbound)"},
    {12517500u, "Offshore (N 53N)"},
    {12530000u, "Special Air Services Teuge"},
    {12552500u, "Chipmunk Formation"},
    {12575000u, "ACC Radar sect 4 (South-West)"},
    {12597500u, "MUAC Olno High (Above FL355)"},
    {12620000u, "SPL Volmet"},
    {12667500u, "SPL Arr (Sec)"},
    {12676666u, "MUAC (GAT SpecOps West)"},
    {12680000u, "Airshow Support Team"},
    {12735000u, "Hoogeveen Radio"},
    {12777500u, "ACC Arr via holding RIVER"},
    {12800000u, "Politie"},
    {12850000u, "FIC A'dam Info (S 53N)"},
    {12856666u, "Rotterdam Info"},
    {12857500u, "ACC Radar sect 2 (East inbound)"},
    {12880833u, "MUAC Celle High (Above FL355)"},
    {12973333u, "MUAC Jever High (Above FL355)"},
    {12997500u, "Zweefvliegen"},
    {13002500u, "SPL KLM De-icing P12"},
    {13012500u, "Zweefvliegen"},
    {13015000u, "MUAC (Discrete)"},
    {13030000u, "Lelystad HeliCentre Helicopter S"},
    {13042500u, "Van de Bunte Aviation Teuge"},
    {13047500u, "SPL Airside Ops Manager (AOM)"},
    {13065000u, "SPL KLM De-icing P14"},
    {13085000u, "SPL Aviapartner De-icing"},
    {13095000u, "ACC Radar sect 3 (South inbound)"},
    {13102500u, "Hilversum Radio"},
    {13107500u, "MUAC (GAT SpecOps South)"},
    {13115000u, "SPL App (Backup/Discrete)"},
    {13135000u, "SPL ATC Operational Info"},
    {13137500u, "MUAC Solling High (Above FL355)"},
    {13140000u, "Eelde Noord Nederlandse Aeroclub"},
    {13140833u, "SPL Dnata (Passenger services & "},
    {13141666u, "SPL KLM Turnaround B/C/D (EUR)"},
    {13142500u, "SPL KLM Ops"},
    {13143333u, "SPL KLM Dispatch/Flow Control (S"},
    {13147500u, "Lelystad Vliegclub Flevo"},
    {13150000u, "A'dam Heliport/Heliport Ops"},
    {13155833u, "SPL Swissport A'dam Handling"},
    {13156666u, "Jet NL Schiphol-Oost"},
    {13157500u, "SPL Aviapartner Handling A'dam"},
    {13159166u, "SPL Viggo A'dam Handling"},
    {13160000u, "Aviapartner Executive Schiphol-O"},
    {13162500u, "Jet Aviation NL Schiphol-Oost"},
    {13165000u, "SPL KLM Ops (Flightwatch)"},
    {13166666u, "SPL Swissport Cargo"},
    {13168333u, "SPL TUI Ops"},
    {13170000u, "Heliport Stroe (Stroe Radio)"},
    {13175000u, "Beek Maastricht Handling"},
    {13177500u, "SPL KLM Snowdesk (Gate De-icing)"},
    {13180000u, "SPL Menzies Aviation Handling"},
    {13185000u, "SPL Dnata (Cargo & full freighte"},
    {13187500u, "SPL Jet Support Ops"},
    {13190000u, "SPL Transavia Maintenance"},
    {13192500u, "SPL Martinair Ops"},
    {13194166u, "SPL KLM Maintenance"},
    {13195833u, "SPL KLM Turnaround E/F/G (ICA)"},
    {13197500u, "SPL KLM Cityhopper Maintenance"},
    {13208333u, "MUAC Delta High (Above FL365)"},
    {13220000u, "MUAC Koksy Sect (FL245-355)"},
    {13231666u, "MUAC Luxemburg High (Above FL355"},
    {13275000u, "MUAC Koksy High en Nicky High (A"},
    {13277500u, "MUAC Holstein High (Above FL355)"},
    {13285000u, "MUAC Olno Sect (FL245-355)"},
    {13297500u, "SPL Arrival Info"},
    {13321666u, "MUAC Delta Sect (Sec)"},
    {13335000u, "MUAC Luxemburg Sect (FL245-355)"},
    {13355000u, "Eelde Info"},
    {13395000u, "MUAC Celle Sect (FL245-355)"},
    {13407500u, "MUAC (GAT SpecOps North 2)"},
    {13437500u, "ACC Radar sect 1 (North)"},
    {13452500u, "Lelystad App (Prim)"},
    {13470833u, "MUAC Solling Sect (FL245-355)"},
    {13487500u, "SPL Baankanaal"},
    {13510833u, "SPL Tower RWY 06/24"},
    {13517500u, "Lelystad Tower (Prim)"},
    {13550833u, "MUAC Delta Middle Sect (FL335-36"},
    {13595833u, "MUAC Delta Sect (FL245-335)"},
    {13597500u, "MUAC Nicky Sect (FL245-355)"},
    {13625000u, "Red Sansation Teuge"},
    {13646666u, "MUAC Jever Sect (FL245-355)"},
};

static const ListEntry_t satList[] = {
    {24362500u, "UFO 11"},
    {24380000u, "Intelsat 22"},
    {24391500u, "UFO 11"},
    {24422500u, "UFO 11"},
    {24427500u, "SATCOM"},
    {24497500u, "Skynet 4C"},
    {24520000u, "UFO 10"},
    {24580000u, "Skynet 5C"},
    {24585000u, "Skynet 5A"},
    {24595000u, "Skynet 5D"},
    {24670000u, "Skynet 4C"},
    {24745000u, "Skynet 5D"},
    {24845000u, "Skynet 4C"},
    {24875000u, "Comsat BW2"},
    {24882500u, "UFO 11"},
    {24940000u, "Comsat BW1"},
    {24949000u, "Skynet 5B"},
    {24953000u, "Skynet 5C"},
    {24980000u, "Skynet 4C"},
    {24989000u, "Skynet 5D"},
    {25009000u, "Skynet 5B"},
    {25035000u, "SATCOM"},
    {25070000u, "UFO 11"},
    {25090000u, "Comsat BW2"},
    {25157500u, "Intelsat 22"},
    {25160000u, "Intelsat 22"},
    {25185000u, "UFO 11"},
    {25195000u, "UFO 10"},
    {25205000u, "UFO 10"},
    {25215000u, "FLT 8"},
    {25220000u, "Sicral 1B"},
    {25240000u, "Sicral 1B"},
    {25245000u, "Sicral 1B"},
    {25250000u, "Sicral 1B"},
    {25255000u, "Sicral 1B"},
    {25262500u, "Sicral 1B"},
    {25275000u, "Skynet 5B"},
    {25330000u, "Skynet 5B"},
    {25355000u, "UFO 11"},
    {25360000u, "Sicral 2"},
    {25367500u, "SATCOM"},
    {25372500u, "Intelsat 22"},
    {25382500u, "Skynet 5C"},
    {25385000u, "UFO 10"},
    {25395000u, "Skynet 5D"},
    {25473000u, "Skynet 5D"},
    {25477500u, "SATCOM"},
    {25525000u, "UFO 11"},
    {25527500u, "SATCOM"},
    {25535000u, "UFO 2"},
    {25577500u, "Comsat BW1"},
    {25685000u, "UFO 11"},
    {25707500u, "SATCOM"},
    {25714000u, "FLT 8"},
    {25715000u, "FLT 8"},
    {25717500u, "UFO 11"},
    {25719000u, "FLT 8"},
    {25720000u, "Sicral 2"},
    {25725000u, "Sicral 2"},
    {25735000u, "Sicral 2"},
    {25745000u, "Skynet 5C"},
    {25750000u, "UFO 10"},
    {25760000u, "Skynet 5A"},
    {25770000u, "Skynet 4E"},
    {25775000u, "Skynet 4C"},
    {25777500u, "Intelsat 22"},
    {25822500u, "UFO 2"},
    {25835000u, "UFO 11"},
    {25845000u, "UFO 2"},
    {25850000u, "UFO 11"},
    {25865000u, "FLT 8"},
    {25870000u, "Skynet 4C"},
    {25900000u, "Comsat BW2"},
    {25905000u, "SATCOM"},
    {25997500u, "SATCOM"},
    {26007500u, "Sicral 1B"},
    {26012500u, "Sicral 1B"},
    {26017500u, "Sicral 1B"},
    {26025000u, "Sicral 5B"},
    {26037500u, "UFO 11"},
    {26045000u, "UFO 11"},
    {26047500u, "UFO 11"},
    {26052500u, "UFO 10"},
    {26055000u, "Intelsat 22"},
    {26057500u, "UFO 10"},
    {26062500u, "UFO 11"},
    {26065000u, "SATCOM"},
    {26090000u, "Skynet 5D"},
    {26095000u, "UFO 7"},
    {26110000u, "Skynet 5A"},
    {26120000u, "Skynet 5B"},
    {26140000u, "Skynet 4C"},
    {26157500u, "UFO 11"},
    {26160000u, "Intelsat 22"},
    {26162500u, "UFO 10"},
    {26165000u, "Intelsat 22"},
    {26167500u, "UFO 11"},
    {26170000u, "UFO 11"},
    {26172500u, "UFO 10"},
    {26177500u, "UFO 11"},
    {26182500u, "UFO 10"},
    {26185000u, "Intelsat 22"},
    {26187500u, "UFO 11"},
    {26190000u, "SATCOM"},
    {26192500u, "UFO 10"},
    {26195000u, "UFO 11"},
    {26197500u, "UFO 11"},
    {26200000u, "Skynet 5D"},
    {26202500u, "Intelsat 22"},
    {26357500u, "UFO 11"},
    {26367500u, "UFO 11"},
    {26372500u, "UFO 11"},
    {26377500u, "UFO 2"},
    {26380000u, "UFO 11"},
    {26382500u, "UFO 11"},
    {26387500u, "UFO 2"},
    {26392500u, "UFO 11"},
    {26525000u, "UFO 11"},
    {26532500u, "UFO 11"},
    {26535000u, "UFO 10"},
    {26537500u, "UFO 11"},
    {26545000u, "UFO 10"},
    {26547500u, "UFO 11"},
    {26555000u, "FLT 8"},
    {26567500u, "Intelsat 22"},
    {26585000u, "Intelsat 22"},
    {26675000u, "UFO 11"},
    {26685000u, "UFO 10"},
    {26697500u, "UFO 11"},
    {26705000u, "Intelsat 22"},
    {26715000u, "Sicral 2"},
    {26720000u, "Sicral 2"},
    {26740000u, "UFO 11"},
    {26757500u, "UFO 11"},
    {26787500u, "Sicral 1B"},
    {26795000u, "Sicral 1B"},
    {26800000u, "Sicral 1B"},
    {26805000u, "SATCOM"},
    {26810000u, "Sicral 1B"},
    {26815000u, "UFO 11"},
    {26825000u, "UFO 10"},
    {26845000u, "UFO 11"},
    {26972500u, "UFO 11"},
};

static const ListEntry_t *const civMilList[] = {
    &milList[0], &milList[1], &milList[2], &milList[3], &milList[4], &milList[5],
    &milList[6], &milList[7], &milList[8], &civList[0], &civList[1], &civList[2],
    &civList[3], &civList[4], &civList[5], &civList[6], &civList[7], &milList[9],
    &civList[8], &civList[9], &civList[10], &civList[11], &civList[12], &civList[13],
    &civList[14], &civList[15], &milList[10], &civList[16], &civList[17], &civList[18],
    &civList[19], &milList[11], &civList[20], &civList[21], &milList[12], &civList[22],
    &civList[23], &milList[13], &civList[24], &civList[25], &civList[26], &civList[27],
    &civList[28], &civList[29], &civList[30], &civList[31], &civList[32], &civList[33],
    &civList[34], &civList[35], &civList[36], &civList[37], &milList[15], &civList[38],
    &civList[39], &milList[16], &civList[40], &civList[41], &civList[42], &civList[43],
    &civList[44], &civList[45], &civList[46], &civList[47], &civList[48], &civList[49],
    &milList[18], &civList[50], &civList[51], &civList[52], &civList[53], &civList[54],
    &civList[55], &civList[56], &civList[57], &civList[58], &civList[59], &civList[60],
    &civList[61], &civList[62], &civList[63], &milList[19], &milList[20], &civList[64],
    &civList[65], &civList[66], &civList[67], &civList[68], &civList[69], &civList[70],
    &civList[71], &milList[21], &civList[72], &civList[73], &civList[74], &civList[75],
    &civList[76], &milList[22], &civList[77], &civList[78], &milList[23], &civList[79],
    &civList[80], &milList[24], &civList[81], &civList[82], &milList[25], &civList[83],
    &civList[84], &milList[26], &civList[85], &milList[27], &civList[86], &civList[87],
    &civList[88], &civList[89], &civList[90], &civList[91], &civList[92], &milList[28],
    &civList[93], &civList[94], &civList[95], &civList[96], &milList[29], &milList[30],
    &civList[97], &milList[31], &civList[98], &civList[99], &civList[100], &civList[101],
    &civList[102], &civList[103], &civList[104], &civList[105], &civList[106], &civList[107],
    &milList[32], &civList[108], &civList[109], &civList[110], &civList[111], &civList[112],
    &civList[113], &civList[114], &civList[115], &civList[116], &civList[117], &civList[118],
    &civList[119], &civList[120], &civList[121], &civList[122], &civList[123], &civList[124],
    &civList[125], &civList[126], &civList[127], &civList[128], &civList[129], &civList[130],
    &civList[131], &civList[132], &civList[133], &civList[134], &civList[135], &milList[37],
    &civList[136], &civList[137], &civList[138], &milList[38], &civList[139], &milList[39],
    &civList[140], &civList[141], &civList[142], &milList[40], &milList[41], &civList[143],
    &civList[144], &civList[145], &civList[146], &milList[42], &civList[147], &civList[148],
    &civList[149], &civList[150], &civList[151], &civList[152], &civList[153], &civList[154],
    &civList[155], &civList[156], &civList[157], &civList[158], &civList[159], &civList[160],
    &milList[43], &civList[161], &civList[162], &milList[44], &milList[45], &milList[46],
    &milList[47], &milList[48], &milList[49], &milList[50], &milList[51], &milList[52],
    &milList[53], &milList[54], &milList[55], &milList[56], &milList[57], &milList[58],
    &milList[59], &milList[60], &milList[61], &milList[62], &milList[63], &milList[64],
    &milList[65], &milList[66], &milList[67], &milList[68], &milList[69], &milList[70],
    &milList[71], &milList[72], &milList[73], &milList[74], &milList[75], &milList[76],
    &milList[77], &milList[78], &milList[79], &milList[80], &milList[81], &milList[82],
    &milList[83], &milList[84], &milList[85], &milList[86], &milList[87], &milList[88],
    &milList[89], &milList[90], &milList[91], &milList[92], &milList[93], &milList[94],
    &milList[95], &milList[96], &milList[97], &milList[98], &milList[99], &milList[100],
    &milList[101], &milList[102], &milList[103], &milList[104], &milList[105], &milList[106],
    &milList[107], &milList[108], &milList[109], &milList[110], &milList[111], &milList[112],
    &milList[113], &milList[114], &milList[115], &milList[116], &milList[117], &milList[118],
    &milList[119], &milList[120], &milList[121], &milList[122], &milList[123], &milList[124],
    &milList[125], &milList[126], &milList[127], &milList[128], &milList[129], &milList[130],
    &milList[131], &milList[132], &milList[133], &milList[134], &milList[135], &milList[136],
    &milList[137], &milList[138], &milList[139], &milList[140], &milList[141], &milList[142],
    &milList[143], &milList[144], &milList[145], &milList[146], &milList[147], &milList[148],
    &milList[149], &milList[150], &milList[151], &milList[152], &milList[153], &milList[154],
    &milList[155], &milList[156], &milList[157], &milList[158], &milList[159], &milList[160],
    &milList[161], &milList[162], &milList[163], &milList[164], &milList[165], &milList[166],
    &milList[167], &milList[168], &milList[169], &milList[170], &milList[171], &milList[172],
    &milList[173], &milList[174], &milList[175], &milList[176], &milList[177], &milList[178],
    &milList[179], &milList[180], &milList[181], &milList[182], &milList[183], &milList[184],
    &milList[185], &milList[186], &milList[187], &milList[188], &milList[189], &milList[190],
    &milList[191], &milList[192], &milList[193], &milList[194], &milList[195], &milList[196],
    &milList[197], &milList[198], &milList[199], &milList[200], &milList[201], &milList[202],
    &milList[203], &milList[204], &milList[205], &milList[206], &milList[207], &milList[208],
    &milList[209], &milList[210], &milList[211], &milList[212], &milList[213], &milList[214],
    &milList[215], &milList[216], &milList[217], &milList[218], &milList[219], &milList[220],
    &milList[221], &milList[222], &milList[223], &milList[224], &milList[225], &milList[226],
    &milList[227], &milList[228], &milList[229],
};

enum
{
    LIST_NONE = 0,
    LIST_MIL,
    LIST_CIV,
    LIST_CIVMIL,
    LIST_SAT,
};
static uint8_t                    scanList  = LIST_NONE;   // active built-in list
static const ListEntry_t         *scanListA = 0;           // array lists ...
static const ListEntry_t *const  *scanListP = 0;           // ... or pointer lists
static uint16_t                   scanListN = 0;
static const char                *lastListName = 0;        // last lock's name

static const ListEntry_t *ListAt(uint16_t i)
{
    if (i >= scanListN) i = 0;
    return scanListP ? scanListP[i] : &scanListA[i];
}

static uint32_t ChanFreq(uint16_t ch)
{
    if (scanList) return ListAt(ch)->f;
    return SETTINGS_FetchChannelFrequency(ch);
}
static uint16_t scanChannelLast = 0;

// Aviation AM scans: the DX / key-6 listen modes apply here.
static bool AviationScan(void)
{
    return activePreset == &presetAirband || activePreset == &presetMil ||
           scanList == LIST_MIL || scanList == LIST_CIV || scanList == LIST_CIVMIL;
}

static bool CivListActive(void)
{
    return scanList == LIST_CIV;
}

static bool CivMilActive(void)
{
    return scanList == LIST_CIVMIL;
}

// Name of a known aviation frequency (CIV or MIL LIST, within 1 kHz), or 0.
const char *SPECTRUM_KnownName(uint32_t f)
{
    for (uint16_t k = 0; k < ARRAY_SIZE(civList); k++)
        if (AbsDiff(civList[k].f, f) <= 100u) return civList[k].n;
    for (uint16_t k = 0; k < ARRAY_SIZE(milList); k++)
        if (AbsDiff(milList[k].f, f) <= 100u) return milList[k].n;
    return 0;
}
static uint32_t scanChannelFirstF = 0;
static uint32_t scanChannelLastF = 0;
static uint16_t scanChannelCount = 0;
static bool scanChannelPending = false;
static SpectrumListProgress listProgress;
static uint32_t listProgressPaintTick;

// Text over the progress strip: the channel being heard (kept a moment after
// the lock, so a short call can still be read) and, on top of that, the
// setting a key just changed. 31 characters of the 4-pixel font fit.
#define LIST_HEARD_TICKS 200u           // 2 s in 10 ms ticks
#define LIST_NOTE_TICKS  150u           // 1.5 s
static char     listHeard[32], listNote[32];
static uint32_t listHeardTick, listNoteTick, listHeardF;
static bool     listLowBatt;            // low battery warning already shown

const SpectrumListProgress *SPECTRUM_ListProgress(void)
{
    return listProgress.label[0] ? &listProgress : NULL;
}

bool SPECTRUM_ListScanOwnsRadio(void)
{
    return isInitialized && scanSource == SCAN_SRC_CHANNELS;
}

void SPECTRUM_ClearListProgress(void)
{
    if (listProgress.label[0])
    {
        listProgress.label[0] = '\0';
        gUpdateDisplay = true;
    }
}

// EMA-smoothed RSSI for STILL display only (peak.rssi stays raw for trigger)
static uint16_t rssiSmoothed = 0;

// Sweeps remaining before auto-scaling of dbMax resumes (0 = auto)
static uint8_t manualDbMaxTimer = 0;
#define MANUAL_DBMAX_SWEEPS 2
uint8_t vfo;
uint8_t freqInputIndex = 0;
uint8_t freqInputDotIndex = 0;
KEY_Code_t freqInputArr[10];
char freqInputString[11];

uint8_t menuState = 0;
uint16_t listenT = 0;

const RegisterSpec registerSpecs[] = {
    {},
    {"LNAs", BK4819_REG_13, 8, 0b11, 1},
    {"LNA", BK4819_REG_13, 5, 0b111, 1},
    {"PGA", BK4819_REG_13, 0, 0b111, 1},
    //{"BPF", BK4819_REG_3D, 0, 0xFFFF, 0x2aaa},
    // {"MIX", 0x13, 3, 0b11, 1}, // TODO: hidden
};

#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
const int8_t LNAsOptions[] = {-19, -16, -11, 0};
const int8_t LNAOptions[] = {-24, -19, -14, -9, -6, -4, -2, 0};
const int8_t VGAOptions[] = {-33, -27, -21, -15, -9, -6, -3, 0};
//const char *BPFOptions[] = {"8.46", "7.25", "6.35", "5.64", "5.08", "4.62", "4.23"};

typedef struct {
    const int8_t *options;
    uint8_t count;
} MenuOptions;

static const MenuOptions regOptions[] = {
    {NULL, 0},             // NULL
    {LNAsOptions, 4},      // LNAs
    {LNAOptions, 8},       // LNA
    {VGAOptions, 8}        // VGA
};
#endif

uint16_t statuslineUpdateTimer = 0;

#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
static void LoadSettings()
{
    uint8_t Data[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    PY25Q16_ReadBuffer(0x00A148, Data, sizeof(Data));

    // Data[0]: scanStepIndex (7:4), stepsCount (3:2), listenBw (1:0)
    settings.scanStepIndex = (Data[0] >> 4) & 0x0F;
    if (settings.scanStepIndex > 14)
        settings.scanStepIndex = S_STEP_25_0kHz;

    settings.stepsCount = (Data[0] >> 2) & 0x03;
    if (settings.stepsCount > 3)
        settings.stepsCount = STEPS_64;

    settings.listenBw = Data[0] & 0x03;
    if (settings.listenBw > 2)
        settings.listenBw = BK4819_FILTER_BW_WIDE;

    // Data[1]: manualSetFlag (0), autoSensitivity (2:1)
    manualSetFlag = Data[1] & 0x01;
    autoSensitivity = (Data[1] >> 1) & 0x03;
    if (autoSensitivity >= AUTO_SENS_N_ELEM)
        autoSensitivity = AUTO_SENS_NORMAL;

    // Data[2]: dbMax encoded as (dbMax + 130) / 5
    if (Data[2] <= 28)
        settings.dbMax = (int)Data[2] * 5 - 130;

    // Data[3]: rssiTriggerLevel as uint8_t (0xFF = auto)
    settings.rssiTriggerLevel = (Data[3] == 0xFF) ? RSSI_MAX_VALUE : Data[3];

    // Data[4] ~ Data[7] are free (for the moment...)
}

static void SaveSettings()
{
    uint8_t Data[8] = {0};
    PY25Q16_ReadBuffer(0x00A148, Data, sizeof(Data));

    // Data[0]: scanStepIndex (7:4), stepsCount (3:2), listenBw (1:0)
    // A fixed-band preset forces its own step/filter: keep the user's values.
    if (!activePreset)
        Data[0] = (settings.scanStepIndex << 4) | (settings.stepsCount << 2) | settings.listenBw;

    // Data[1]: manualSetFlag (0), autoSensitivity (2:1)
    Data[1] = (manualSetFlag & 0x01) | ((autoSensitivity & 0x03) << 1);

    // Data[2]: dbMax encoded as (dbMax + 130) / 5
    Data[2] = (uint8_t)((settings.dbMax + 130) / 5);

    // Data[3]: rssiTriggerLevel as uint8_t (0xFF = auto)
    Data[3] = (settings.rssiTriggerLevel == RSSI_MAX_VALUE) ? 0xFF : (uint8_t)settings.rssiTriggerLevel;

    PY25Q16_WriteBuffer(0x00A148, Data, sizeof(Data), false);
}
#endif

// Factory reset hook (called from settings.c): restore the spectrum engine's
// persisted defaults to match a blank EEPROM (step 25.0 kHz, 64 steps, WIDE
// listen filter, auto trigger, default dB window).
void ClearSettings(void)
{
    settings.scanStepIndex = S_STEP_25_0kHz;
    settings.stepsCount = STEPS_64;
    settings.listenBw = BK4819_FILTER_BW_WIDE;
    settings.dbMax = -50;
    settings.rssiTriggerLevel = RSSI_MAX_VALUE;
    manualSetFlag = false;
    autoSensitivity = AUTO_SENS_NORMAL;
#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
    SaveSettings();
#endif
}

// Settings changed with the keys (minimum dBm, graph top, step, filter,
// steps) are written to flash ~1 s after the last change, so a held key does
// not rewrite it every step. They used to be saved only when the scan was
// left with EXIT: switching the radio off inside a scan lost them (the
// minimum dBm was back at -115 at the next power-on).
#define SPEC_SAVE_DELAY_TICKS 100u      // 10 ms systick: 1 s
static bool     specSaveDirty = false;
static uint32_t specSaveAt    = 0;

static void RequestSpecSave(void)
{
    specSaveDirty = true;
    specSaveAt    = gGlobalSysTickCounter + SPEC_SAVE_DELAY_TICKS;
}

static void SpecSaveNow(void)
{
    specSaveDirty = false;
#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
    SaveSettings();
#endif
    SPECTRUM_SaveParams();              // the minimum-dBm values (CC record)
}

static void SpecSaveIfDue(void)
{
    if (specSaveDirty && (int32_t)(gGlobalSysTickCounter - specSaveAt) >= 0)
        SpecSaveNow();
}

static uint8_t DBm2S(int dbm)
{
    uint8_t i = 0;
    dbm *= -1;
    for (i = 0; i < ARRAY_SIZE(U8RssiMap); i++)
    {
        if (dbm >= U8RssiMap[i])
        {
            return i;
        }
    }
    return i;
}

// The spectrum's dBm scale (capture gate, graph scale, readouts) uses the
// dBm correction of the band being SCANNED - the same per-band calibration
// the main screen's S-meter uses. Up to V0.0.93 it used the VFO's band
// (gRxVfo->Band), so a setting meant a gate up to 19 dB apart (airband -25
// vs UHF -6 dB by default) depending on where the VFO happened to be.
// V0.0.94 fixed it to the 400-470 MHz correction, which made the airband
// scan 19 dB more sensitive (and noisy) for anyone whose VFO had been on the
// airband: "-88" no longer meant what it did. Per scanned band, an airband
// value means the same as before with the VFO on the airband.
uint32_t GetFStart();
uint32_t GetFEnd();
static int SpecCorr(void)
{
    uint32_t f;
    if (scanSource == SCAN_SRC_CHANNELS)
        f = peak.f ? peak.f : scanInfo.f;   // mixed lists: the channel's band
    else
        f = GetFStart() / 2u + GetFEnd() / 2u;   // centre of the sweep
    return dBmCorrTable[FREQUENCY_GetBand(f)];
}

static int Rssi2DBm(uint16_t rssi)
{
    return (rssi / 2) - 160 + SpecCorr();
}

static uint16_t GetRegMenuValue(uint8_t st)
{
    RegisterSpec s = registerSpecs[st];
    return (BK4819_ReadRegister(s.num) >> s.offset) & s.mask;
}

void LockAGC()
{
    //RADIO_SetupAGC(settings.modulationType == MODULATION_AM, lockAGC);
    RADIO_SetupAGC(false, lockAGC);
    //lockAGC = true;
    lockAGC = false;
}

// RADIO_SetModulation(AM) hands the gain to the main screen's software AM
// servo (chip AGC off, REG_13 fixed at the servo's last gain). The spectrum
// never runs that servo, so the gain stayed frozen: the first airband/MIL
// sweep ran at whatever gain the servo had last used, and AM locks found by
// a range or channel scan (incl. MIL LIST) were heard at a fixed gain with
// no AGC at all, while the AIRBAND SCAN preset listened with the chip AGC.
// Re-apply the spectrum's own AGC regime after every modulation change, so
// a sweep or an AM listen behaves the same however it got there.
static void SetModulationSpec(ModulationMode_t modulation)
{
    RADIO_SetModulation(modulation);
    RADIO_SetupAGC(false, lockAGC);
}

static void SetRegMenuValue(uint8_t st, bool add)
{
    uint16_t v = GetRegMenuValue(st);
    RegisterSpec s = registerSpecs[st];

    if (s.num == BK4819_REG_13)
        LockAGC();

    uint16_t reg = BK4819_ReadRegister(s.num);
    if (add && v <= s.mask - s.inc)
    {
        v += s.inc;
    }
    else if (!add && v >= 0 + s.inc)
    {
        v -= s.inc;
    }
    // TODO: use max value for bits count in max value, or reset by additional
    // mask in spec
    reg &= ~(s.mask << s.offset);
    BK4819_WriteRegister(s.num, reg | (v << s.offset));
    redrawScreen = true;
}

// GUI functions

#ifndef ENABLE_FEAT_F4HWN
static void PutPixel(uint8_t x, uint8_t y, bool fill)
{
    UI_DrawPixelBuffer(gFrameBuffer, x, y, fill);
}
static void PutPixelStatus(uint8_t x, uint8_t y, bool fill)
{
    UI_DrawPixelBuffer(&gStatusLine, x, y, fill);
}
#endif

#ifndef ENABLE_FEAT_F4HWN
static void GUI_DisplaySmallest(const char *pString, uint8_t x, uint8_t y,
                                bool statusbar, bool fill)
{
    uint8_t c;
    uint8_t pixels;
    const uint8_t *p = (const uint8_t *)pString;

    while ((c = *p++) && c != '\0')
    {
        c -= 0x20;
        for (int i = 0; i < 3; ++i)
        {
            pixels = gFont3x5[c][i];
            for (int j = 0; j < 6; ++j)
            {
                if (pixels & 1)
                {
                    if (statusbar)
                        PutPixelStatus(x + i, y + j, fill);
                    else
                        PutPixel(x + i, y + j, fill);
                }
                pixels >>= 1;
            }
        }
        x += 4;
    }
}
#endif

// Utility functions

static int clamp(int v, int min, int max)
{
    return v <= min ? min : (v >= max ? max : v);
}

static uint16_t my_abs(int16_t v) { return v < 0 ? (uint16_t)(-v) : (uint16_t)v; }

void SetState(State state)
{
    previousState = currentState;
    currentState = state;
    redrawScreen = true;
    redrawStatus = true;
}

// Radio functions

static void ToggleAFBit(bool on)
{
    uint16_t reg = BK4819_ReadRegister(BK4819_REG_47);
    reg &= ~(1 << 8);
    if (on)
        reg |= on << 8;
    BK4819_WriteRegister(BK4819_REG_47, reg);
}

static const BK4819_REGISTER_t registers_to_save[] = {
    BK4819_REG_30,
    BK4819_REG_37,
    BK4819_REG_3D,
    BK4819_REG_43,
    BK4819_REG_47,
    BK4819_REG_48,
    BK4819_REG_7E,
};

static uint16_t registers_stack[ARRAY_SIZE(registers_to_save)];

static void BackupRegisters()
{
    for (uint32_t i = 0; i < ARRAY_SIZE(registers_to_save); i++)
    {
        registers_stack[i] = BK4819_ReadRegister(registers_to_save[i]);
    }
}

static void RestoreRegisters()
{

    for (uint32_t i = 0; i < ARRAY_SIZE(registers_to_save); i++)
    {
        BK4819_WriteRegister(registers_to_save[i], registers_stack[i]);
    }

#ifdef ENABLE_FEAT_F4HWN
    gVfoConfigureMode = VFO_CONFIGURE;
#endif
}

static void ToggleAFDAC(bool on)
{
    uint32_t Reg = BK4819_ReadRegister(BK4819_REG_30);
    Reg &= ~(1 << 9);
    if (on)
        Reg |= (1 << 9);
    BK4819_WriteRegister(BK4819_REG_30, Reg);
}

static uint32_t NormalizeScanFrequency(uint32_t f)
{
    const uint16_t step = scanStepValues[settings.scanStepIndex];
    return (step == 833) ? FREQUENCY_RoundToStep(f, step) : f;
}

static void SetF(uint32_t f)
{
    f = NormalizeScanFrequency(f);
    fMeasure = f;

    BK4819_SetFrequency(fMeasure);
    BK4819_PickRXFilterPathBasedOnFrequency(fMeasure);
    uint16_t reg = BK4819_ReadRegister(BK4819_REG_30);
    BK4819_WriteRegister(BK4819_REG_30, 0);
    BK4819_WriteRegister(BK4819_REG_30, reg);
}

// Lightweight frequency-set used during scanning.
// Skips the band-select GPIO writes (band does not change within a sweep)
// and uses a cached REG_30 value (read once in InitScan) instead of reading
// it on every step.  Reduces per-step SPI transactions from ~7 to 4,
// cutting the SPI bus activity that causes SPI-induced audio interference.
static void SetFScan(uint32_t f)
{
    f = NormalizeScanFrequency(f);

    // Refresh RF path only when crossing the VHF/UHF boundary (280 MHz)
    if ((f < 28000000) != (fMeasure < 28000000))
        BK4819_PickRXFilterPathBasedOnFrequency(f);
    fMeasure = f;
    BK4819_SetFrequency(f);
    BK4819_WriteRegister(BK4819_REG_30, 0);
    BK4819_WriteRegister(BK4819_REG_30, scanReg30);
}

// Spectrum related

static uint16_t GetOpenLevel()
{
    uint16_t openLevel = settings.rssiTriggerLevel;
    if (openLevel <= (uint16_t)(RSSI_MAX_VALUE - LISTEN_OPEN_HYST_RSSI))
        openLevel += LISTEN_OPEN_HYST_RSSI;
    else
        openLevel = RSSI_MAX_VALUE;

    return openLevel;
}

static bool IsPeakOverOpenLevel()
{
    return peak.rssi >= GetOpenLevel();
}

static bool IsListeningSignalPresent(uint16_t rssi)
{
    uint16_t closeLevel = (settings.rssiTriggerLevel > LISTEN_CLOSE_HYST_RSSI)
                              ? (uint16_t)(settings.rssiTriggerLevel - LISTEN_CLOSE_HYST_RSSI)
                              : 0;
    return rssi >= closeLevel;
}

static void ResetPeak()
{
    peak.t = 0;
    peak.rssi = 0;
    peak.f = 0;
    peak.i = 0;
    peakCh = 0;
}

#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
    static void setTailFoundInterrupt()
    {
        BK4819_WriteRegister(BK4819_REG_3F, BK4819_REG_3F_CxCSS_TAIL);
    }

    static bool checkIfTailFound()
    {
      uint16_t interrupt_status_bits;
      // if interrupt waiting to be handled
      if(BK4819_ReadRegister(BK4819_REG_0C) & 1u) {
        // reset the interrupt
        BK4819_WriteRegister(BK4819_REG_02, 0);
        // fetch the interrupt status bits
        interrupt_status_bits = BK4819_ReadRegister(BK4819_REG_02);
        // End listen on CSS tail.
        if (interrupt_status_bits & BK4819_REG_02_CxCSS_TAIL)
        {
            listenT = 0;
            // disable interrupts
            BK4819_WriteRegister(BK4819_REG_3F, 0);
            // reset the interrupt
            BK4819_WriteRegister(BK4819_REG_02, 0);
            return true;
        }
      }
      return false;
    }
#endif

bool IsCenterMode() { return settings.scanStepIndex < S_STEP_2_5kHz; }
// scan step in 0.01khz
uint16_t GetScanStep() { return scanStepValues[settings.scanStepIndex]; }

uint16_t GetStepsCount()
{
#ifdef ENABLE_SCAN_RANGES
    if (gScanRangeStart)
    {
        uint32_t range = gScanRangeStop - gScanRangeStart;
        uint16_t step = GetScanStep();
        return (range / step) + 1;  // +1 to include up limit
    }
#endif
    return 128 >> settings.stepsCount;
}

#ifdef ENABLE_SCAN_RANGES
static uint16_t GetStepsCountDisplay()
{
    if (gScanRangeStart)
    {
        return (gScanRangeStop - gScanRangeStart) / GetScanStep();
    }
    return GetStepsCount();
}
#endif

uint32_t GetBW() { return GetStepsCount() * GetScanStep(); }
uint32_t GetFStart()
{
    if (scanSource == SCAN_SRC_BANDS && scanBandCount > 0)
        return scanBands[scanBandIndex].start;
    if (scanSource == SCAN_SRC_CHANNELS)
        return scanChannelFirstF;
    return IsCenterMode() ? currentFreq - (GetBW() >> 1) : currentFreq;
}

uint32_t GetFEnd()
{
#ifdef ENABLE_SCAN_RANGES
    if (gScanRangeStart)
    {
        return gScanRangeStop;
    }
#endif
    if (scanSource == SCAN_SRC_BANDS && scanBandCount > 0)
        return scanBands[scanBandIndex].stop;
    if (scanSource == SCAN_SRC_CHANNELS)
        return scanChannelLastF;
    return currentFreq + GetBW();
}

// Which minimum-dBm setting applies: channel scans keep theirs, a sweep that
// lies entirely inside the civil airband (AIRBAND SCAN, a range/band scan of
// 108-137 MHz) uses the airband setting, everything else the band setting.
static uint8_t MinDbmContext(void)
{
    if (scanSource == SCAN_SRC_CHANNELS)   // CIV LIST: the airband setting
        return CivListActive() ? SPEC_CTX_AIR : SPEC_CTX_CHANNELS;
    if (GetFStart() >= 10800000u && GetFEnd() <= 13700000u)
        return SPEC_CTX_AIR;
    return SPEC_CTX_BAND;
}

// Modulation stored in a memory channel record: byte 11 high nibble, the same
// layout RADIO_ConfigureChannel reads for the main screen.
static ModulationMode_t FetchChannelModulation(uint16_t channel)
{
    if (scanList == LIST_SAT) return MODULATION_FM;  // SAT LIST: FM
    if (scanList)                             // MIL / CIV LIST: aviation AM;
        return (scanInfo.f < 10800000u) ? MODULATION_FM   // DHC low-VHF
                                        : MODULATION_AM;  // (the locked f)
    uint8_t flags = 0;
    PY25Q16_ReadBuffer(ADRESS_CHANNELS + channel * 16 + 11, &flags, 1);
    uint8_t mod = flags >> 4;
    return (mod < MODULATION_UKNOWN) ? (ModulationMode_t)mod : MODULATION_FM;
}

uint16_t GetRssi();   // defined below
static bool IsBlacklistedFreq(uint32_t freq);   // defined below

static void TuneToPeak()
{
    scanInfo.f = peak.f;
    scanInfo.rssi = peak.rssi;
    scanInfo.i = peak.i;

    // built-in lists: remember the locked channel's name for the bottom row
    // (looked up by frequency: scanChannel is wherever the sweep stopped)
    if (scanList)
        for (uint16_t k = 0; k < scanListN; k++)
            if (AbsDiff(ListAt(k)->f, peak.f) <= 100u)
            {
                lastListName = ListAt(k)->n;
                break;
            }

    // Demodulate what we lock: memory channels carry their modulation in the
    // record (MIL LIST: always AM); the civil airband is always AM; everything
    // else uses the modulation the scan was started with. (The old "AM outside
    // 108-137 MHz -> back to the scan's modulation" rule also overrode the
    // channel record, so MIL LIST's UHF / 138-144 MHz entries and AM memory
    // channels were demodulated as FM whenever the VFO was in FM.)
    ModulationMode_t wanted = scanBaseModulation;
    if (scanSource == SCAN_SRC_CHANNELS)
        wanted = FetchChannelModulation(scanChannel);
    if (scanInfo.f >= 10800000u && scanInfo.f <= 13700000u)
        wanted = MODULATION_AM;
    if (wanted != settings.modulationType)
    {
        settings.modulationType = wanted;
        SetModulationSpec(wanted);
    }

    // UHF survey sweeps a 25 kHz raster (400.000 + n*25k): the transmitter
    // may sit 6.25 kHz off (PMR446: 446.00625 ...) or 12.5 kHz off. Measure
    // the centre first, then 0/+-6.25/+-12.5 kHz under the narrow listen
    // filter, and move only when a neighbour is clearly stronger (>= 3 dB).
    if (IsSurveyPreset())
    {
        static const int16_t offs[] = {-625, 625, -1250, 1250};
        SetF(scanInfo.f);
        SYSTEM_DelayMs(5);
        uint32_t best = scanInfo.f;
        uint16_t bestR = GetRssi();
        const uint16_t centreR = bestR;
        for (uint8_t k = 0; k < ARRAY_SIZE(offs); k++)
        {
            const uint32_t fk = (uint32_t)((int32_t)scanInfo.f + offs[k]);
            SetF(fk);
            SYSTEM_DelayMs(5);
            const uint16_t r = GetRssi();
            if (r > bestR) { bestR = r; best = fk; }
        }
        if (bestR >= centreR + 6)
        {
            scanInfo.f = best;
            peak.f = best;
        }
    }

    // (V0.0.67-0.0.86 centred airband locks on +-8.33 kHz from single noisy
    // reads with a 2 dB margin; that could park the lock next to the real
    // channel and made the airband scan sound much worse - removed.)

    SetF(scanInfo.f);

    if (airKa && AviationScan() && isListening &&
        settings.modulationType == MODULATION_AM)
        AirKaApply();
}

static void DeInitSpectrum()
{
    SetF(initialFreq);
    RestoreRegisters();
    listProgress.note = NULL;
    // the spectrum drives the AGC itself: make the main screen rebuild it
    RADIO_InvalidateAGC();
    gFlagReconfigureVfos = true;
    isInitialized = false;
}

uint16_t GetBWRegValueForScan()
{
    if (IsSurveyPreset())
        return UHF_SURVEY_REG43;
    return scanStepBWRegValues[settings.scanStepIndex];
}

uint16_t GetRssi()
{
    // Wait for glitch to settle below threshold (not just < 255)
    uint8_t guard = (!zoomActive && !isListening && currentState == SPECTRUM)
                        ? speedGuard[scanSpeed] : 50;
    while (guard-- && (BK4819_ReadRegister(0x63) & 0xFF) >= 200)
    {
        SYSTICK_DelayUs(1);
    }
    // Discard first read (AGC may still be transitioning), keep second
    BK4819_GetRSSI();
    uint16_t rssi = BK4819_GetRSSI();
    // REG_67 is read AFTER the front-end gain. With the chip AGC (NORM, KA)
    // or the AM servo (AMF) a strong carrier is read up to tens of dB low
    // once the gain has come down: the open confirmation failed on strong
    // aircraft ("only now and then"), and the listen took the AGC step for
    // "carrier gone" and released. Refer every reading back to the normal
    // top gain (REG_13 0x03DF = -2 dB), as the main screen's AM servo does.
    int32_t v = (int32_t)rssi - ((int32_t)BK4819_GetRxGain_dB() + 2) * 2;
    if (v < 0) v = 0;
    return (uint16_t)v;
}


// KA52M-style open confirmation: before the squelch opens, re-read the exact
// peak frequency and require the signal to still be there (stability window
// of 10 raw units, like the stock scanner's second read). A lone noise spike
// at the end of a sweep no longer opens the audio with no carrier present.
static bool ConfirmPeakOpen(uint16_t openLevel)
{
    // Channel scans (lists, memories): the frequency is a known channel and
    // every ms spent here is a ms nobody else is listened to: 3 x 10 ms.
    const bool chan = scanSource == SCAN_SRC_CHANNELS;
    const uint8_t dly = chan ? 10 : 20;
    SetF(peak.f);
    SYSTEM_DelayMs(dly);
    uint16_t rssi2 = GetRssi();
    SYSTEM_DelayMs(dly);
    uint16_t rssi3 = GetRssi();
    SYSTEM_DelayMs(dly);
    uint16_t rssi4 = GetRssi();

    // The carrier must still be there, above the gate, and STABLE across the
    // three confirm reads (60 ms): static noise fluctuates far more than 4
    // raw units (2 dB) over that window, a real carrier does not. This is
    // what keeps the squelch closed on noise-only channels even with a low
    // DynSQL D.
    if (rssi2 == 0 || rssi3 == 0 || rssi4 == 0)
        return false;
    if (rssi2 < openLevel || rssi3 < openLevel || rssi4 < openLevel)
        return false;
    if (rssi2 + 10 < peak.rssi)
        return false;
    uint16_t lo = rssi2, hi = rssi2;
    if (rssi3 < lo) lo = rssi3;
    if (rssi3 > hi) hi = rssi3;
    if (rssi4 < lo) lo = rssi4;
    if (rssi4 > hi) hi = rssi4;
    // UHF/SATCOM: the zoom already proved a carrier (+6 dB over the zoom's
    // median, full settle wait); a weak/far FM signal fluctuates more than
    // 2 dB over 60 ms, which made the strict check reject real stations.
    // Aviation DX: a weak, far aircraft fades and flutters by more than 2 dB
    // over 60 ms - allow 4 dB there (DX is the "reach further" mode).
    return (hi - lo) <= (IsSurveyPreset() ? 12 : AirDxOn() ? 8 : chan ? 6 : 4);
}

// Forget the sweep's current peak (and its sweep maximum), so the next
// phases / the return half-sweep can open on another carrier.
static void ForgetPeak(void)
{
    ResetPeak();
    scanInfo.rssiMax = 0;
    scanInfo.fPeak   = 0;
    scanInfo.iPeak   = 0;
}

// Civil airband 8.33 kHz centring. The airband scan sweeps a 25 kHz raster,
// but 2 of 3 European 8.33 kHz channels sit 8.33 kHz off it: listening on
// the raster point puts the carrier at the edge of the filter (weak,
// distorted audio). V0.0.67-0.0.86 compared the raster point with
// +-8.33 kHz from single reads and moved on a 2 dB difference - ordinary
// level fluctuation could park the lock next to the real channel. Now:
// two rounds (opposite order) of 4 averaged reads each, under the narrow
// filter (5.5 kHz: a carrier 8.33 kHz off falls outside it), and a
// neighbour wins only when it is >= 2 dB stronger in BOTH rounds and
// >= 3 dB on average. Blocked neighbours are measured too: when one wins,
// this raster point only hears that carrier and the open is dropped.
#define CENTRE_READS     4
#define CENTRE_SETTLE_MS 6
#define CENTRE_ROUND     4      // raw (0.5 dB): 2 dB per round
#define CENTRE_MOVE      6      // raw: 3 dB average

static bool Needs833Centring(void)
{
    return scanSource != SCAN_SRC_CHANNELS && !IsSurveyPreset() &&
           scanInfo.scanStep >= 2500u &&
           peak.f >= 11800000u && peak.f <= 13700000u;
}

static uint16_t CentreRead(uint32_t f)
{
    SetF(f);
    SYSTEM_DelayMs(CENTRE_SETTLE_MS);
    uint32_t sum = 0;
    for (uint8_t k = 0; k < CENTRE_READS; k++)
    {
        if (k)
            SYSTICK_DelayUs(1500);
        sum += BK4819_GetRSSI();
    }
    return (uint16_t)(sum / CENTRE_READS);
}

// The frequency to lock, or 0 when the strongest is a blocked carrier.
static uint32_t CentreOn833(uint32_t f)
{
    static const uint8_t order[2][3] = {{0, 1, 2}, {2, 1, 0}};
    const uint32_t cand[3] = {f, f - 833u, f + 833u};
    uint32_t sum[3]  = {0, 0, 0};
    uint8_t  wins[3] = {0, 0, 0};

    BK4819_WriteRegister(BK4819_REG_43, listenBWRegValues[BK4819_FILTER_BW_NARROW]);
    for (uint8_t round = 0; round < 2; round++)
    {
        uint16_t r[3];
        for (uint8_t j = 0; j < 3; j++)
        {
            const uint8_t k = order[round][j];
            r[k] = CentreRead(cand[k]);
            sum[k] += r[k];
        }
        for (uint8_t k = 1; k < 3; k++)
            if (r[k] >= (uint16_t)(r[0] + CENTRE_ROUND))
                wins[k]++;
    }
    BK4819_WriteRegister(BK4819_REG_43, GetBWRegValueForScan());

    uint8_t best = 0;
    for (uint8_t k = 1; k < 3; k++)
        if (wins[k] == 2 && sum[k] >= sum[0] + 2u * CENTRE_MOVE && sum[k] > sum[best])
            best = k;
    if (best && IsBlacklistedFreq(cand[best]))
        return 0;
    return cand[best];
}

// Open on the sweep's peak if it is over the gate and passes the open
// confirmation (civil airband: then centred on its 8.33 kHz channel). A
// carrier that fails the confirmation (level not stable) used to stay the
// sweep's peak, so every weaker carrier later in the sweep was ignored - for
// up to ~1.4 sweeps (peak.t limit) - while the failing one was re-confirmed
// (60 ms) at every phase end. Give it one retry (a weak, fading voice
// carrier may pass the next time); after a second failure in a row forget
// it for this sweep. (Survey zooms keep their own handling.)
static uint32_t confirmFailF = 0;

static bool TryOpenPeak(void)
{
    if (!IsPeakOverOpenLevel())
        return false;
    if (ConfirmPeakOpen(GetOpenLevel()))
    {
        if (Needs833Centring())
        {
            const uint32_t f = CentreOn833(peak.f);
            if (f == 0)
            {
                ForgetPeak();           // a blocked carrier next door
                return false;
            }
            peak.f = f;
        }
        confirmFailF = 0;
        return true;
    }
    if (!IsSurveyPreset() && peak.f)
    {
        if (confirmFailF && AbsDiff(peak.f, confirmFailF) <= 100u)
        {
            confirmFailF = 0;
            ForgetPeak();
        }
        else
            confirmFailF = peak.f;
    }
    return false;
}

static void ToggleAudio(bool on)
{
    if (on == audioState)
    {
        return;
    }
    audioState = on;
    if (on)
    {
        GPIO_EnableAudioPath();
    }
    else
    {
        GPIO_DisableAudioPath();
    }
}

static void ToggleRX(bool on)
{
    #ifdef ENABLE_FEAT_F4HWN_SPECTRUM
    if (isListening == on) {
        return;
    }
    #endif
    isListening = on;

    if (!on)
        AirKaRestore();             // sweep with the normal settings again
    //RADIO_SetupAGC(settings.modulationType == MODULATION_AM, lockAGC);
    RADIO_SetupAGC(false, lockAGC);

    // green LED = actually hearing something (set with the speaker in
    // UpdateListening); a muted lock on static no longer flashes it
    BK4819_ToggleGpioOut(BK4819_GPIO6_PIN2_GREEN, on && monitorMode);

    // The speaker opens on the first listen tick (~25 ms), once the noise
    // check there has seen the carrier: no burst of FM hiss on every lock.
    // Decided there (not here) because TuneToPeak applies the channel's
    // modulation only AFTER this call. Monitor mode opens right away.
    ToggleAudio(on && monitorMode);
    ToggleAFDAC(on);
    ToggleAFBit(on);

    if (on)
    {
        listenLowCount = 0;
        digN = digSwing = digTick = 0;
        digPrev = 0;
        digFound = false;
        lsnMin = 0xFFFF;
        lsnMax = 0;
        lsnQuietTicks = 0;
        lsnFloor = ScanFloorBase();
        lsnGoneTicks = 0;
        steadyMin = 0xFFFF;
        steadyMax = 0;
        steadyCount = 0;
        // Seed with the RSSI that opened the squelch so the very first measure
        // can already detect an abrupt drop (quick-PTT case where the operator
        // released before listen was actually engaged).
        // listenPrevRssi = RSSI_MAX_VALUE; // previous behavior
        listenPrevRssi = peak.rssi;
    #ifdef ENABLE_FEAT_F4HWN_SPECTRUM
        listenT = 25;
        BK4819_WriteRegister(0x43, ListenBWReg());
        setTailFoundInterrupt();
    #else
        listenT = 1000;
        BK4819_WriteRegister(0x43, ListenBWReg());
    #endif
    }
    else
    {
        listenLowCount = 0;
        listenPrevRssi = RSSI_MAX_VALUE;
        BK4819_WriteRegister(0x43, GetBWRegValueForScan());
    }
}

// Scan info

static void ResetScanStats()
{
    scanInfo.rssi = 0;
    scanInfo.rssiMax = 0;
    scanInfo.rssiMin = RSSI_MAX_VALUE;
    scanInfo.iPeak = 0;
    scanInfo.fPeak = 0;
}

// Set the sweep source for the next APP_RunSpectrum() call (0 = range,
// 1 = memory channels, 2 = band entries). Used by F+6/F+7/F+8 and the
// Quick Menu.
void SPECTRUM_SetScanSource(uint8_t source)
{
    requestedScanSource = (source <= SCAN_SRC_BANDS) ? source : SCAN_SRC_RANGE;
}

// Next valid memory channel from the active scan list, in the given
// direction, wrapping around. Falls back to the first channel.
static uint16_t StepScanChannel(int8_t dir)
{
    if (scanList)
        return (uint16_t)((scanChannel + scanListN + dir) % scanListN);
    uint16_t next = RADIO_FindNextChannel((uint16_t)(scanChannel + dir), dir, true,
                                          gEeprom.SCAN_LIST_DEFAULT);
    if (next == 0xFFFF)
        next = scanChannelFirst;
    return next;
}

// Count and locate the valid channels of the active scan list.
static void LoadScanChannels()
{
    // Defensive: a settings area that never stored this field can hold 0,
    // which matches no channel in RADIO_CheckValidChannel — use ALL instead.
    if (gEeprom.SCAN_LIST_DEFAULT < 1 || gEeprom.SCAN_LIST_DEFAULT > MR_CHANNELS_LIST + 1)
        gEeprom.SCAN_LIST_DEFAULT = MR_CHANNELS_LIST + 1;

    if (scanList)
    {
        scanChannelCount  = scanListN;
        scanChannelFirst  = 0;
        scanChannelLast   = (uint16_t)(scanListN - 1);
        scanChannelFirstF = ListAt(0)->f;
        scanChannelLastF  = ListAt((uint16_t)(scanListN - 1))->f;
        scanChannel = 0;
        scanChannelPending = false;
        if (keepFloorsNow)
            scanChannel = (handCh < scanListN) ? handCh : 0;   // resume there
        else
            memset(chanFloorSlots, 0, sizeof(chanFloorSlots));
        HotOwnerCheck();
        return;
    }

    const uint8_t list = gEeprom.SCAN_LIST_DEFAULT;

    scanChannelCount = 0;
    for (uint16_t ch = MR_CHANNEL_FIRST; ch <= MR_CHANNEL_LAST; ++ch)
    {
        if (RADIO_CheckValidChannel(ch, true, list))
            scanChannelCount++;
    }

    scanChannelFirst  = RADIO_FindNextChannel(MR_CHANNEL_FIRST, 1, true, list);
    scanChannelLast   = RADIO_FindNextChannel(MR_CHANNEL_LAST, -1, true, list);
    scanChannelFirstF = scanChannelCount ? SETTINGS_FetchChannelFrequency(scanChannelFirst) : 0;
    scanChannelLastF  = scanChannelCount ? SETTINGS_FetchChannelFrequency(scanChannelLast) : 0;
    scanChannel = scanChannelFirst;
    scanChannelPending = false;

    // A fresh list: forget the previous channel set's noise bins.
    memset(chanFloorSlots, 0, sizeof(chanFloorSlots));
    HotOwnerCheck();
}

// Load the band entries stored in the last SPECTRUM_MAX_BANDS channel slots:
// frequency = start, offset = stop, name from the channel names.
static void LoadScanBands()
{
    scanBandCount = 0;

    for (uint8_t bd = 0; bd < SPECTRUM_MAX_BANDS; ++bd)
    {
        const uint16_t ch = (uint16_t)(bd + MR_CHANNELS_MAX - SPECTRUM_MAX_BANDS);
        struct
        {
            uint32_t frequency;
            uint32_t offset;
        } info;
        char name[12];

        PY25Q16_ReadBuffer(ADRESS_CHANNELS + (uint32_t)ch * 16, &info, sizeof(info));
        if (info.frequency < 1400000 || info.frequency > 116000000)
            continue;
        if (info.offset <= info.frequency)
            continue;

        PY25Q16_ReadBuffer(ADRESS_CHANNELS_NAMES + (uint32_t)ch * 16, name, 10);
        name[10] = '\0';
        for (char *p = name; *p; ++p)
        {
            if (*p < ' ' || *p > '~')
                *p = '\0';
        }
        if (!name[0])
            sprintf(name, "BAND %u", (unsigned)(scanBandCount + 1));

        scanBands[scanBandCount].start = info.frequency;
        scanBands[scanBandCount].stop = info.offset;
        memcpy(scanBands[scanBandCount].name, name, sizeof(name));
        scanBandCount++;
    }

    scanBandIndex = 0;
}

// Resets scan position and stats; scanReg30 and the RF filter path remain
// valid as long as the scan range hasn't changed, so this is safe to call
// on every sweep restart. The only radio write is the modulation restore
// below (a lock may have switched it for listening).
static void InitScanPosition()
{
    memset(slotTouched, 0, sizeof(slotTouched));
    memset(colSum, 0, sizeof(colSum));
    memset(colCnt, 0, sizeof(colCnt));
    candF = 0;
    zoomDoneN = 0;
    ResetScanStats();
    sweepStartTick = gGlobalSysTickCounter;
    resumeValid = false;

    // Every sweep (including the one after a release) runs in the modulation
    // the scan was started with; TuneToPeak() switches to the locked
    // channel's/airband's modulation for listening only.
    if (settings.modulationType != scanBaseModulation)
    {
        settings.modulationType = scanBaseModulation;
        SetModulationSpec(scanBaseModulation);
    }

    if (scanSource == SCAN_SRC_CHANNELS)
    {
        static const char *const listLabels[] = {
            [LIST_MIL] = "MIL", [LIST_CIV] = "CIV", [LIST_CIVMIL] = "C+M", [LIST_SAT] = "SAT",
        };
        if (scanList)
            strcpy(listProgress.label, listLabels[scanList]);
        else if (gEeprom.SCAN_LIST_DEFAULT > MR_CHANNELS_LIST)
            strcpy(listProgress.label, "ALL");
        else
            snprintf(listProgress.label, sizeof(listProgress.label), "SL%u", (unsigned)gEeprom.SCAN_LIST_DEFAULT);
        listProgress.total = scanChannelCount;
        listProgress.visited = listProgress.measured = 0;
        listProgress.speed = scanSpeed + 1;
        scanInfo.scanStep = GetScanStep();
        scanInfo.measurementsCount = scanChannelCount;
        if (scanList)
            scanChannel = (scanChannel < scanListN) ? scanChannel : 0;
        else if (scanChannelPending && RADIO_CheckValidChannel(scanChannel, true, gEeprom.SCAN_LIST_DEFAULT))
            scanChannelPending = false;
        else
            scanChannel = scanChannelFirst;
        scanInfo.i = 0;
        scanInfo.f = scanChannelCount ? ChanFreq(scanChannel) : gTxVfo->pRX->Frequency;
        scanForward = true;
        scanReturnPending = scanInfo.measurementsCount > 1;
        return;
    }

    scanInfo.scanStep = GetScanStep();
    scanInfo.measurementsCount = GetStepsCount();

    if (scanSource == SCAN_SRC_BANDS && scanBandCount > 0)
    {
        uint32_t span = scanBands[scanBandIndex].stop - scanBands[scanBandIndex].start;
        uint32_t step = GetScanStep();
        uint32_t count = span / step + 1;
        // user band entries: max 1024 points (keeps big spans quick); the
        // built-in presets are sized on purpose (UHF survey = 2801 points)
        const uint32_t maxCount = activePreset ? 3000u : 1024u;
        if (count > maxCount)
        {
            count = maxCount;
            step = span / (count - 1);
            if (step == 0)
                step = 1;
        }
        scanInfo.scanStep = step;
        scanInfo.measurementsCount = count;
    }

    bool startFromLeft = scanStartFromLeft;
#if SPECTRUM_INTERLACE_LARGE_SWEEPS
    interlacePhase = 0;
    interlaceStride = 1;
    if (scanInfo.measurementsCount > ARRAY_SIZE(rssiHistory))
    {
        // Keep interlaced scans deterministic from the left edge.
        startFromLeft = true;
        interlaceStride =
            (scanInfo.measurementsCount + ARRAY_SIZE(rssiHistory) - 1) /
            ARRAY_SIZE(rssiHistory);
    }
#endif
    if (!startFromLeft && scanInfo.measurementsCount > 1)
    {
        scanInfo.i = scanInfo.measurementsCount - 1;
        scanInfo.f = GetFEnd();
        scanForward = false;
    }
    else
    {
        scanInfo.i = 0;
        scanInfo.f = GetFStart();
        scanForward = true;
    }
    scanReturnPending = scanInfo.measurementsCount > 1;
}

static void InitScan()
{
    InitScanPosition();

    // Cache the band-select LNA and REG_30 for the upcoming sweep.
    // SetFScan() will use these cached values, saving 3 SPI ops per step.
    // Mask bit 9 (AF DAC enable) so the cached value is always correct for
    // scanning regardless of whether audio was on when InitScan() was called
    // (RelaunchScan calls InitScan before ToggleRX(false)).
    BK4819_PickRXFilterPathBasedOnFrequency(scanInfo.f);
    scanReg30 = BK4819_ReadRegister(BK4819_REG_30) & ~(1u << 9);
}

static void ResetBlacklist()
{
    for (int i = 0; i < 128; ++i)
    {
        if (rssiHistory[i] == RSSI_MAX_VALUE)
            rssiHistory[i] = 0;
    }
}

static void RelaunchScan()
{
    ResetSurveyFloors();   // new band/step: the old floors do not apply
    InitScan();
    ResetPeak();
    ToggleRX(false);
#ifdef SPECTRUM_AUTOMATIC_SQUELCH
    if (!manualSetFlag)
        settings.rssiTriggerLevel = RSSI_MAX_VALUE;
#endif
    preventKeypress = true;
    scanInfo.rssiMin = RSSI_MAX_VALUE;
    memset(peakHoldY,   PEAK_HOLD_INIT, sizeof(peakHoldY));
    memset(peakHoldAge, 0,              sizeof(peakHoldAge));

}

static void UpdateScanInfo()
{
    if (scanInfo.rssi > scanInfo.rssiMax)
    {
        scanInfo.rssiMax = scanInfo.rssi;
        scanInfo.fPeak = NormalizeScanFrequency(scanInfo.f);
        scanInfo.iPeak = scanInfo.i;
        sweepPeakCh = scanChannel;
    }

    if (scanInfo.rssi < scanInfo.rssiMin)
    {
        scanInfo.rssiMin = scanInfo.rssi;
        settings.dbMin = Rssi2DBm(scanInfo.rssiMin);
        int dbMax = settings.dbMax - 10;
        if (settings.dbMin > dbMax)
            settings.dbMin = dbMax;
        redrawStatus = true;
    }
}

// The baseline used for the capture gate: the channel's own noise bin during
// a channel sweep (falls back to the global baseline while unlearned), the
// global baseline everywhere else.
static uint16_t ScanFloorBase()
{
    if (scanSource == SCAN_SRC_CHANNELS)
    {
        const uint16_t bin = chanFloorSlots[peakCh % CHAN_FLOOR_SLOTS];
        if (bin != 0)
            return bin;
    }
    return scanFloor;
}

static uint16_t ComputeTriggerLevel()
{
    // Capture gate = the user's minimum dBm (on this screen's corrected dBm
    // scale, see Rssi2DBm), never closer than 3 dB to the tracked noise
    // floor. No gate until the first floor is measured (no instant open).
    const uint16_t base = ScanFloorBase();
    if (base == 0)
        return RSSI_MAX_VALUE;
    int16_t minDbm = SPECTRUM_GetMinDbm(MinDbmContext());
    if (AirDxOn())
        minDbm = (int16_t)(minDbm - AIR_DX_DB);
    return SPECTRUM_GateRaw(minDbm, SpecCorr(), base);
}

static void AutoTriggerLevel()
{
    // KA52M DynSQL model (shared with Close Call): the capture gate is the
    // tracked noise baseline plus the DynSQL value D, in raw RSSI units.
    // The baseline self-heals in Measure() — no auto profiles, no bulk
    // resets. 50 = OFF (DYN) uses the fallback delta.
    uint16_t oldTrigger = settings.rssiTriggerLevel;

    settings.rssiTriggerLevel = ComputeTriggerLevel();

    if (settings.rssiTriggerLevel != oldTrigger)
        redrawStatus = true;
}

static void UpdatePeakInfoForce()
{
    peak.t = 0;
    peak.rssi = scanInfo.rssiMax;
    peak.f = scanInfo.fPeak;
    peak.i = scanInfo.iPeak;
    peakCh = sweepPeakCh;
    AutoTriggerLevel();
}

static void UpdatePeakInfo()
{
    if (peak.f == 0 || peak.t >= 1024 || peak.rssi < scanInfo.rssiMax)
        UpdatePeakInfoForce();
}

static uint8_t GetHistorySlot(uint16_t idx)
{
    if (scanInfo.measurementsCount > ARRAY_SIZE(rssiHistory))
    {
        uint32_t slot = (uint32_t)idx * ARRAY_SIZE(rssiHistory) / scanInfo.measurementsCount;
        if (slot >= ARRAY_SIZE(rssiHistory))
            slot = ARRAY_SIZE(rssiHistory) - 1;
        return (uint8_t)slot;
    }
    return (uint8_t)idx;
}

// Large sweeps map many steps onto one history column. Per sweep a column
// keeps the MAX of its steps; the decay towards the new level is applied only
// on the first step of each sweep (bit cleared in InitScanPosition).

static void SetRssiHistory(uint16_t idx, uint16_t rssi)
{
    uint8_t slot = GetHistorySlot(idx);

    if (rssi == RSSI_MAX_VALUE)
    {
        // shared column (large sweep): never blank it, just clear the level
        rssiHistory[slot] =
            (scanInfo.measurementsCount > ARRAY_SIZE(rssiHistory)) ? 0 : RSSI_MAX_VALUE;
        return;
    }

    uint16_t prev = rssiHistory[slot];

    if (scanInfo.measurementsCount > ARRAY_SIZE(rssiHistory))
    {
        if (prev == RSSI_MAX_VALUE)
            prev = rssiHistory[slot] = 0;   // stale blank mark: measure again
        const uint8_t bit = (uint8_t)(1u << (slot & 7));
        if (rssi >= prev)
            rssiHistory[slot] = rssi;                        // attack: instant
        else if (!(slotTouched[slot >> 3] & bit))
            rssiHistory[slot] = (uint16_t)((3u * prev + rssi) >> 2); // decay once/sweep
        slotTouched[slot >> 3] |= bit;                       // rest: max-hold
        return;
    }
    if (prev == RSSI_MAX_VALUE)
        prev = 0;                              // stale blank mark
    // Attack/decay: instant rise, fast fall for stable display
    if (rssi >= prev) {
        rssiHistory[slot] = rssi;              // Attack: instant
    } else {
        rssiHistory[slot] = (prev + rssi) >> 1; // Decay: halve the gap each sweep
    }
}

static void Measure()
{
    uint16_t rssi = GetRssi();   // proven path. The egzumer glitch==255 shortcut was
                     // tried in V0.0.53/54 (UHF): on the BK4829 it reads
                     // before the chain settles -> empty spectrum + false locks
    scanInfo.rssi = rssi;
    SetRssiHistory(scanInfo.i, rssi);

    // Channel sweeps open per channel, so a busy list rarely completes a
    // whole round trip without an open: the graph (hidden until the first
    // completed sweep) then stayed away. The settling only concerns the
    // first readings after entry: show the graph after 24 of them.
    if (graphWarmup && scanSource == SCAN_SRC_CHANNELS && !isListening &&
        ++warmCount >= 24)
        graphWarmup = false;

    if (IsSurveyPreset() && !isListening && currentState == SPECTRUM && rssi > 0)
    {
        const uint8_t slot = GetHistorySlot(scanInfo.i);
        if (colCnt[slot] < 255 && colSum[slot] <= (uint16_t)(0xFFFFu - rssi))
        {
            colSum[slot] = (uint16_t)(colSum[slot] + rssi);
            colCnt[slot]++;
        }
        const int16_t ex = floorsLearned
                               ? (int16_t)((int16_t)rssi - (int16_t)colFloor[slot])
                               : (int16_t)rssi;
        if (candF == 0 || ex > candExcess)
        {
            candF = scanInfo.f;
            candR = rssi;
            candI = scanInfo.i;
            candExcess = ex;
        }
    }

    // KA52M DynSQL baseline (shared with Close Call): adopt the first
    // measurement, drop instantly to a signal while listening, otherwise
    // follow the noise with a slow IIR. 0 keeps the gate permissive.
    // While listening the reading IS the carrier: it may pull the floor down
    // but never up. (It used to feed the IIR, so a long transmission dragged
    // the floor - and the gate, floor + 3 dB - up to its own level; in a
    // channel scan that channel's bin then needed many sweeps to recover and
    // a weaker reply on the same channel, e.g. the aircraft answering the
    // tower, did not open.)
    const uint16_t previousFloor = scanFloor;
    if (rssi > 0)
    {
        if (scanFloor == 0)
            scanFloor = rssi;
        else if (isListening)
        {
            if (rssi < scanFloor)
                scanFloor = rssi;
        }
        else
            scanFloor = (uint16_t)((scanFloor * 7u + rssi) / 8u);
    }

    // Channel sweep: keep a per-position noise bin (adopt on first visit,
    // slow IIR afterwards) so every channel is gated against its own noise.
    if (scanSource == SCAN_SRC_CHANNELS && currentState == SPECTRUM && rssi > 0)
    {
        // Keyed by channel: a sweep restarts where the last one stopped, so
        // sweep position i maps to a different channel after every lock
        // (each channel was then gated against another channel's noise).
        uint16_t *bin = &chanFloorSlots[scanChannel % CHAN_FLOOR_SLOTS];
        if (*bin == 0)
        {
            // Compare with the floor from before this reading. Otherwise
            // the carrier raises the reference used to decide if it is noise.
            if (!isListening)
                *bin = (previousFloor && rssi > previousFloor + 12u) ? previousFloor : rssi;
        }
        else if (isListening)
        {
            if (rssi < *bin)
                *bin = rssi;
        }
        else
            *bin = (uint16_t)((*bin * 7u + rssi) / 8u);
    }
}

static void RequestAutoTriggerRecalibration()
{
    // The DynSQL baseline is self-healing (adopt + IIR + instant drop in
    // Measure()); a bulk reset here would replay the V0.0.11 deafness.
}

static void RearmRuntimeState()
{
    settings.dbMin = -128;
    settings.dbMax = -97;
    warmCount = 0;
    warmStartTick = gGlobalSysTickCounter;
    memset(rssiHistory, 0, sizeof(rssiHistory));
    memset(peakHoldY,   PEAK_HOLD_INIT, sizeof(peakHoldY));
    memset(peakHoldAge, 0,              sizeof(peakHoldAge));
    rssiSmoothed = 0;
    manualDbMaxTimer = 0;
    // the first sweep runs unsettled: draw after it completes (not after a
    // scan-to-main resume of the same scan: the chain is settled then)
    graphWarmup = !keepFloorsNow;
    keepFloorsNow = false;              // used by this session's init only

    RelaunchScan();

    redrawScreen = true;
    redrawStatus = true;
}

// Reset spectrum runtime/config to defaults while keeping current frequency
// context (center/range). Persist only fields that are normally saved.
static void ResetSpectrumToDefaults()
{
    manualSetFlag = false;
    autoSensitivity = AUTO_SENS_NORMAL;
    monitorMode = false;
    menuState = 0;
    bandMenuOpen = false;
    lockAGC = false;

    settings.scanStepIndex = S_STEP_25_0kHz;
    settings.stepsCount = STEPS_64;
    settings.listenBw = BK4819_FILTER_BW_WIDE;
    settings.modulationType = gTxVfo->Modulation;
    settings.rssiTriggerLevel = RSSI_MAX_VALUE;
    autoNoiseFloor = RSSI_MAX_VALUE;
    scanFloor = 0;
    memset(chanFloorSlots, 0, sizeof(chanFloorSlots));
    blacklistFreqsCount = 0;
    ClearUserBlocks();

    // Keep frequency/range unchanged; recompute move step from fresh scan params.
    settings.frequencyChangeStep = GetBW() >> 1;

    SetModulationSpec(settings.modulationType);
    BK4819_SetFilterBandwidth(settings.listenBw, false);

    listenLowCount = 0;
    listenPrevRssi = RSSI_MAX_VALUE;
    scanStartFromLeft = true;

    RearmRuntimeState();
    ResetBlacklist();

#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
    SaveSettings();
#endif
}

// Update things by keypress

static uint16_t dbm2rssi(int dBm)
{
    return (dBm + 160 - SpecCorr()) * 2;
}

static void ClampRssiTriggerLevel()
{
    settings.rssiTriggerLevel =
        clamp(settings.rssiTriggerLevel, dbm2rssi(settings.dbMin),
              dbm2rssi(settings.dbMax));
}

static void UpdateDbMax(bool inc)
{
    RequestSpecSave();
    settings.dbMax = clamp(settings.dbMax + (inc ? 5 : -5),
                           settings.dbMin + 10, 10);
    ClampRssiTriggerLevel();
    manualDbMaxTimer = MANUAL_DBMAX_SWEEPS;
    redrawScreen = true;
    redrawStatus = true;
}



static void UpdateRssiTriggerLevel(bool inc)
{
    RequestSpecSave();
    // KA52M DynSQL adjust (shared with Close Call): steps of 1 up to 20,
    // 5 above; 50 = OFF (DYN) wraps both ways. Persisted on exit.
    SPECTRUM_AdjustMinDbm(MinDbmContext(), inc ? 1 : -1);
    // Apply immediately: the release threshold and the next open gate must
    // follow the new D without waiting for the next sweep end.
    settings.rssiTriggerLevel = ComputeTriggerLevel();
    redrawScreen = true;
    redrawStatus = true;
}


static void UpdateScanStep(bool inc)
{
    RequestSpecSave();
    if (inc)
    {
        settings.scanStepIndex = settings.scanStepIndex != S_STEP_100_0kHz ? settings.scanStepIndex + 1 : 0;
    }
    else
    {
        settings.scanStepIndex = settings.scanStepIndex != 0 ? settings.scanStepIndex - 1 : S_STEP_100_0kHz;
    }

    settings.frequencyChangeStep = GetBW() >> 1;
    RelaunchScan();
    ResetBlacklist();
    redrawScreen = true;
}

static void UpdateCurrentFreq(bool inc)
{
    if (inc && currentFreq < F_MAX)
    {
        currentFreq += settings.frequencyChangeStep;
    }
    else if (!inc && currentFreq > F_MIN)
    {
        currentFreq -= settings.frequencyChangeStep;
    }
    else
    {
        return;
    }
    RelaunchScan();
    ResetBlacklist();
    redrawScreen = true;
}

static void UpdateCurrentFreqStill(bool inc)
{
    uint8_t offset = modulationTypeTuneSteps[settings.modulationType];
    uint32_t f = fMeasure;
    if (inc && f < F_MAX)
    {
        f += offset;
    }
    else if (!inc && f > F_MIN)
    {
        f -= offset;
    }
    SetF(f);
    redrawScreen = true;
}

static void ResumeSweepInDirection(bool forward)
{
    ToggleRX(false);
    ResetScanStats();
    ResetPeak();
    InitScanPosition();

    if (forward || scanInfo.measurementsCount <= 1)
    {
        scanForward = true;
        scanInfo.i = 0;
        scanInfo.f = GetFStart();
    }
    else
    {
        scanForward = false;
        scanInfo.i = scanInfo.measurementsCount - 1;
        scanInfo.f = GetFEnd();
    }

    newScanStart = false;
    preventKeypress = false;
    redrawScreen = true;
    redrawStatus = true;
}

static void UpdateFreqChangeStep(bool inc)
{
    uint16_t diff = GetScanStep() * 4;
    if (inc && settings.frequencyChangeStep < 200000)
    {
        settings.frequencyChangeStep += diff;
    }
    else if (!inc && settings.frequencyChangeStep > 10000)
    {
        settings.frequencyChangeStep -= diff;
    }
    SYSTEM_DelayMs(100);
    redrawScreen = true;
}

static void ToggleModulation()
{
    // Always leave listen mode before changing demod path.
    // This prevents carrying a stale "locked RX" state across modulation
    // changes (notably USB -> FM).
    ToggleRX(false);

    if (settings.modulationType < MODULATION_UKNOWN - 1)
    {
        settings.modulationType++;
    }
    else
    {
        settings.modulationType = MODULATION_FM;
    }
    // The sweep restores scanBaseModulation at every start (InitScanPosition),
    // which undid this key right away: make the choice the new base.
    scanBaseModulation = (ModulationMode_t)settings.modulationType;
    SetModulationSpec(settings.modulationType);

    // Re-arm runtime spectrum state for the new demodulation profile.
    // USB and FM can have very different RSSI/noise floors, so keeping the
    // previous history/levels can draw a persistent horizontal wall.
    if (!manualSetFlag)
        settings.rssiTriggerLevel = RSSI_MAX_VALUE;

    RearmRuntimeState();
    ResetBlacklist();
}

static void ToggleListeningBW()
{
    RequestSpecSave();
    if (settings.listenBw == BK4819_FILTER_BW_NARROWER)
    {
        settings.listenBw = BK4819_FILTER_BW_WIDE;
    }
    else
    {
        settings.listenBw++;
    }
    redrawScreen = true;
}

static void ToggleBacklight()
{
    settings.backlightState = !settings.backlightState;
    if (settings.backlightState)
    {
        // BACKLIGHT_TurnOn();
        BACKLIGHT_SetBrightness(gEeprom.BACKLIGHT_MAX);
    }
    else
    {
        // BACKLIGHT_TurnOff();
        BACKLIGHT_SetBrightness(gEeprom.BACKLIGHT_MIN);
    }
}

static void ToggleStepsCount()
{
    RequestSpecSave();
    if (settings.stepsCount == STEPS_128)
    {
        settings.stepsCount = STEPS_16;
    }
    else
    {
        settings.stepsCount--;
    }
    settings.frequencyChangeStep = GetBW() >> 1;
    RelaunchScan();
    ResetBlacklist();
    redrawScreen = true;
}

static void ResetFreqInput()
{
    tempFreq = 0;
    for (int i = 0; i < 10; ++i)
    {
        freqInputString[i] = '-';
    }
}

static void FreqInput()
{
    freqInputIndex = 0;
    freqInputDotIndex = 0;
    ResetFreqInput();
    SetState(FREQ_INPUT);
}

static void UpdateFreqInput(KEY_Code_t key)
{
    if (key != KEY_EXIT && freqInputIndex >= 10)
    {
        return;
    }
    if (key == KEY_STAR)
    {
        if (freqInputIndex == 0 || freqInputDotIndex)
        {
            return;
        }
        freqInputDotIndex = freqInputIndex;
    }
    if (key == KEY_EXIT)
    {
        freqInputIndex--;
        if (freqInputDotIndex == freqInputIndex)
            freqInputDotIndex = 0;
    }
    else
    {
        freqInputArr[freqInputIndex++] = key;
    }

    ResetFreqInput();

    uint8_t dotIndex =
        freqInputDotIndex == 0 ? freqInputIndex : freqInputDotIndex;

    KEY_Code_t digitKey;
    for (int i = 0; i < 10; ++i)
    {
        if (i < freqInputIndex)
        {
            digitKey = freqInputArr[i];
            freqInputString[i] = digitKey <= KEY_9 ? '0' + digitKey - KEY_0 : '.';
        }
        else
        {
            freqInputString[i] = '-';
        }
    }

    uint32_t base = 100000; // 1MHz in BK units
    for (int i = dotIndex - 1; i >= 0; --i)
    {
        tempFreq += (freqInputArr[i] - KEY_0) * base;
        base *= 10;
    }

    base = 10000; // 0.1MHz in BK units
    if (dotIndex < freqInputIndex)
    {
        for (int i = dotIndex + 1; i < freqInputIndex; ++i)
        {
            tempFreq += (freqInputArr[i] - KEY_0) * base;
            base /= 10;
        }
    }
    redrawScreen = true;
}

// True when the sweep must skip this frequency (SIDE1 blocklist).
static bool IsBlacklistedFreq(uint32_t freq)
{
    // UHF survey: the lock is fine-tuned up to +-12.5 kHz off the 25 kHz
    // sweep raster, so a block/skip of the tuned carrier must also cover the
    // raster step it was found on (tolerance < half a raster step).
    const uint32_t tol = (IsSurveyPreset()) ? 1249u : 0u;
    if (NearAnyTol(freq, blacklistFreqs, blacklistFreqsCount, tol))
        return true;
    for (uint8_t i = 0; i < ARRAY_SIZE(noiseSkipF); i++)
    {
        const uint32_t d = (freq > noiseSkipF[i]) ? freq - noiseSkipF[i] : noiseSkipF[i] - freq;
        if (noiseSkipF[i] && d <= tol &&
            (int32_t)(noiseSkipUntil[i] - gGlobalSysTickCounter) > 0)
            return true;
    }
    if (tol)
    {
        if (!userBlocksLoaded) SPECTRUM_LoadUserBlocks();
        if (NearAnyTol(freq, userBlocks, userBlockCount, tol))
            return true;
    }
    return SPECTRUM_IsPermanentlyBlocked(freq);
}

// SIDE1: block the frequency on screen — the locked carrier while listening,
// otherwise the step the sweep is currently on. Blocked frequencies are
// skipped (kept blank) for the rest of this spectrum session; MENU
// long-press (reset defaults) or a new spectrum entry clears the list.
static void BlockFreq(bool permanent)
{
    const uint32_t freq = (isListening || currentState == STILL) ? peak.f : scanInfo.f;
    if (permanent)
        AddUserBlock(freq);

    if (freq != 0 && !IsBlacklistedFreq(freq) &&
        blacklistFreqsCount < ARRAY_SIZE(blacklistFreqs))
        blacklistFreqs[blacklistFreqsCount++] = freq;

    SetRssiHistory(scanInfo.i, RSSI_MAX_VALUE);
    ResetPeak();
    ToggleRX(false);
    ResetScanStats();
    newScanStart = true;
    redrawScreen = true;
    redrawStatus = true;
}

// Draw things

// Integer square root (for sugar map non-linear compression)
static uint8_t iSqrt(uint16_t n)
{
    if (n == 0) return 0;
    uint16_t x = n;
    uint16_t y = (x + 1) >> 1;
    while (y < x) { x = y; y = (x + n / x) >> 1; }
    return (uint8_t)x;
}

static bool IsRssiHistoryInvalid(uint16_t rssi)
{
    // rssiHistory is cleared to 0 on (re)entry; treat it as "not measured yet"
    // so the renderer does not draw an artificial horizontal baseline.
    return rssi == 0 || rssi == RSSI_MAX_VALUE;
}

// applied x2 to prevent initial rounding.
// A mild square-root compression (sugar map) is applied so that weak signals
// occupy more of the display height while strong peaks are not clipped.
uint8_t Rssi2PX(uint16_t rssi, uint8_t pxMin, uint8_t pxMax)
{
    const int DB_MIN = settings.dbMin << 1;
    const int DB_MAX = settings.dbMax << 1;
    const int DB_RANGE = DB_MAX - DB_MIN;

    const uint8_t PX_RANGE = pxMax - pxMin;

    int dbm = clamp(Rssi2DBm(rssi) << 1, DB_MIN, DB_MAX);

    // Linear 0..PX_RANGE position
    uint8_t linear = (uint8_t)(((dbm - DB_MIN) * PX_RANGE + DB_RANGE / 2) / DB_RANGE);

    // Square-root compression: sqrt(linear * PX_RANGE) rescaled to PX_RANGE
    uint8_t compressed = iSqrt((uint16_t)linear * PX_RANGE);

    // Blend 50/50 between linear and compressed for a subtle effect
    return ((uint16_t)linear + compressed) / 2 + pxMin;
}

uint8_t Rssi2Y(uint16_t rssi)
{
    // Map into [DrawingTopY, DrawingEndY] so peaks never overdraw the
    // frequency display rendered in gFrameBuffer[0] (pixels 0-7).
    return DrawingEndY - Rssi2PX(rssi, 0, DrawingEndY - DrawingTopY);
}

// Resolve the RSSI value at fractional sample index (Q8 fixed-point) using
// linear interpolation. Blacklisted samples (RSSI_MAX_VALUE) are skipped by
// falling back to the other neighbour; if both are blacklisted, returns
// RSSI_MAX_VALUE so the caller can skip the column.
static uint16_t InterpolateRssi(uint8_t bars, uint16_t pos256)
{
    uint8_t i = pos256 >> 8;
    uint8_t frac = pos256 & 0xFF;

    if (i >= bars - 1)
    {
        i = bars - 1;
        frac = 0;
    }

    uint16_t rssiA = rssiHistory[i];
    uint16_t rssiB = rssiHistory[(i + 1 < bars) ? (i + 1) : i];

    if (IsRssiHistoryInvalid(rssiA) && IsRssiHistoryInvalid(rssiB))
        return RSSI_MAX_VALUE;
    if (IsRssiHistoryInvalid(rssiA))
        return rssiB;
    if (IsRssiHistoryInvalid(rssiB))
        return rssiA;

    return ((uint32_t)rssiA * (256 - frac) + (uint32_t)rssiB * frac) >> 8;
}

// Sentinel value in topY[] to mark a column that should not be drawn
// (blacklisted RSSI sample on both neighbours).
#define SPECTRUM_TOPY_SKIP 0xFF

// Half-step bridging helper: compute crestTop/crestBot for column x
// from a topY-like array.
static void CalcCrest(const uint8_t *yArr, uint8_t x,
                      uint8_t *crestTop, uint8_t *crestBot)
{
    uint8_t y0 = yArr[x];
    *crestTop = y0;
    *crestBot = y0;

    bool goBack = true;
    uint8_t n = 0;

    if (x > 0) {
        n = yArr[x - 1];
        goto Start;
    }

Back:
    goBack = false;

    if (x + 1 < 128) {
        n = yArr[x + 1];
        goto Start;
    }

    return;

Start:
    if (n != SPECTRUM_TOPY_SKIP && n <= DrawingEndY) {
        uint8_t mid = (y0 + n + 1) >> 1;
        if (mid < *crestTop) *crestTop = mid;
        if (mid > *crestBot) *crestBot = mid;
    }

    if (goBack)
        goto Back;
}

// Draw the spectrum curve (solid crest + checkerboard body) and the peak hold
// dotted trace.  Both use the same half-step bridging so the peak hold crest
// shape mirrors the live crest exactly, just rendered with a dotted pattern.
static void DrawSpectrumCurve(const uint8_t *topY)
{
    // Pass 1: update peakHoldY[] from topY[] before rendering so that the
    // bridging in Pass 2 already sees fully-updated neighbour values.
    for (uint8_t x = 0; x < 128; x++)
    {
        uint8_t y0 = topY[x];
        if (y0 == SPECTRUM_TOPY_SKIP || y0 > DrawingEndY) {
            peakHoldY[x] = PEAK_HOLD_INIT;
            continue;
        }

        uint8_t ph = peakHoldY[x];
        if (ph == PEAK_HOLD_INIT || y0 <= ph)
        {
            peakHoldY[x]        = y0;
            peakHoldAge[x >> 1] = 0;
        }
        else
        {
            if (peakHoldAge[x >> 1] < PEAK_HOLD_DELAY) {
                if (!(x & 1)) peakHoldAge[x >> 1]++;
            } else {
                ph += 2;
                peakHoldY[x] = (ph <= DrawingEndY) ? ph : PEAK_HOLD_INIT;
            }
        }
    }

    // Pass 2: draw live curve (solid) then peak hold (dotted).
    for (uint8_t x = 0; x < 128; x++)
    {
        // --- Live spectrum crest + body ---
        uint8_t y0 = topY[x];
        if (y0 != SPECTRUM_TOPY_SKIP && y0 <= DrawingEndY)
        {
            uint8_t crestTop, crestBot;
            CalcCrest(topY, x, &crestTop, &crestBot);

            // Solid crest contour.
            for (uint8_t y = crestTop; y <= crestBot; y++)
                PutPixel(x, y, true);

            // Checkerboard body below the crest.
            for (uint8_t y = crestBot + 1; y <= DrawingEndY; y++)
                if (((x + y) & 1) == 0)
                    PutPixel(x, y, true);
        }

        // --- Peak hold dotted crest ---
        uint8_t ph = peakHoldY[x];
        if (ph != PEAK_HOLD_INIT && ph <= DrawingEndY)
        {
            uint8_t phTop, phBot;
            CalcCrest(peakHoldY, x, &phTop, &phBot);

            // Dotted crest: checkerboard pattern over the full crest range.
            for (uint8_t y = phTop; y <= phBot; y++)
                if (((x + y) & 1) == 0)
                    PutPixel(x, y, true);
        }
    }
}

// Spatial smoothing: 3-bin moving average on topY for a cleaner curve.
// Only averages valid (non-SKIP) neighbours.
static void SmoothTopY(uint8_t *topY)
{
    uint8_t prev = topY[0];
    for (uint8_t x = 1; x < 127; x++)
    {
        uint8_t cur = topY[x];
        uint8_t next = topY[x + 1];
        if (cur == SPECTRUM_TOPY_SKIP) {
            prev = cur;
            continue;
        }
        uint16_t sum = cur;
        uint8_t n = 1;
        if (prev != SPECTRUM_TOPY_SKIP) { sum += prev; n++; }
        if (next != SPECTRUM_TOPY_SKIP) { sum += next; n++; }
        prev = cur;                       // save unsmoothed value for next iteration
        topY[x] = (sum + n / 2) / n;     // rounded average
    }
}

// Fill topY[0..127] by linear interpolation of `bars` RSSI samples across the
// 128 display columns. Invalid (blacklisted) samples become SPECTRUM_TOPY_SKIP.
static void BuildSpectrumTopY(uint8_t *topY, uint8_t bars)
{
    if (bars == 0)
    {
        for (uint8_t x = 0; x < 128; x++)
            topY[x] = SPECTRUM_TOPY_SKIP;
        return;
    }

    if (bars == 1)
    {
        uint16_t rssi = rssiHistory[0];
        uint8_t y = IsRssiHistoryInvalid(rssi) ? SPECTRUM_TOPY_SKIP : Rssi2Y(rssi);
        for (uint8_t x = 0; x < 128; x++)
            topY[x] = y;
        return;
    }

    // Q8 fixed-point: step256 / 256 advances one sample, multiplied by x.
    uint16_t step256 = ((uint16_t)(bars - 1) << 8) / 127;

    for (uint8_t x = 0; x < 128; x++)
    {
        uint16_t rssi = InterpolateRssi(bars, (uint16_t)x * step256);
        topY[x] = (rssi == RSSI_MAX_VALUE) ? SPECTRUM_TOPY_SKIP : Rssi2Y(rssi);
    }
}

static void BuildCurrentSpectrumTopY(uint8_t *topY)
{
#ifdef ENABLE_FEAT_F4HWN
    // The bar row must match the number of points in the ACTIVE sweep
    // (channels: number of valid channels; bands: computed count).
    uint16_t steps = scanInfo.measurementsCount ? scanInfo.measurementsCount
                                                : GetStepsCount();
    // max bars at 128 to correctly draw larger numbers of samples
    uint8_t bars = (steps > 128) ? 128 : steps;
#else
    uint8_t bars = 128 >> settings.stepsCount;
    if (bars == 0)
        bars = 1;
#endif

    BuildSpectrumTopY(topY, bars);
    // Skip cosmetic smoothing in manual mode so the rendered curve matches
    // the raw RSSI used by the squelch detector — narrow peaks must visibly
    // cross the trigger line when the radio opens the squelch.
    if (!manualSetFlag)
        SmoothTopY(topY);
}

static void DrawStatus()
{
    // KA52M DynSQL: capture threshold = tracked noise baseline + D. Channel
    // scan remembers its own capture offset (a list with strong local noise
    // needs a much higher D than a band sweep); everything else shares the
    // D value with Close Call. 50 = OFF (DYN) uses the fallback delta; the
    // arrow shows the current sweep direction.
    // Minimum capture level (dBm) - UP/DOWN-style adjust via the trigger keys.
    // airband scans have their own setting: shown as "A-120"
    if (MinDbmContext() == SPEC_CTX_AIR)
        sprintf(String, "A%d", (int)SPECTRUM_GetMinDbm(SPEC_CTX_AIR));
    else
        sprintf(String, "%ddB", (int)SPECTRUM_GetMinDbm(MinDbmContext()));

    GUI_DisplaySmallest(String, 0, 1, true, true);

    BOARD_ADC_GetBatteryInfo(&gBatteryVoltages[gBatteryCheckCounter++ % 4],
                             &gBatteryCurrent);

    uint16_t voltage = (gBatteryVoltages[0] + gBatteryVoltages[1] +
                        gBatteryVoltages[2] + gBatteryVoltages[3]) /
                       4 * 760 / gBatteryCalibration[3];

    unsigned perc = BATTERY_VoltsToPercent(voltage);

    // sprintf(String, "%d %d", voltage, perc);
    // GUI_DisplaySmallest(String, 48, 1, true, true);

    gStatusLine[116] = 0b00011100;
    gStatusLine[117] = 0b00111110;
    for (int i = 118; i <= 126; i++)
    {
        gStatusLine[i] = 0b00100010;
    }

    for (unsigned i = 127; i >= 118; i--)
    {
        if (127 - i <= (perc + 5) * 9 / 100)
        {
            gStatusLine[i] = 0b00111110;
        }
    }
}

#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
static void ShowChannelName(uint32_t f)
{
    // Context tag on the STATUS row (page 0): channel name (channel scan),
    // band name (band scan) or frequency band (range scan), centered like
    // the frequency below. Cleared first so a shorter text leaves no stale
    // pixels; the whole strip between the D<dynsql> arrow and the battery
    // is cleared because the text start depends on its length.
    (void)f;
    memset(&gStatusLine[24], 0, 116 - 24);

    static char contextName[12];
    contextName[0] = 0;

    if (scanSource == SCAN_SRC_CHANNELS)
    {
        if (scanList && (airDx || airKa))
            AirModeTag(contextName, sizeof(contextName));
        else if (scanList)
            sprintf(contextName, scanList == LIST_SAT ? "SAT LIST" : CivListActive() ? "CIV LIST" :
                                 scanList == LIST_CIVMIL ? "CIV+MIL" : "MIL LIST");
        else
            SETTINGS_FetchChannelName(contextName, scanChannel);
        if (contextName[0] == 0)
            sprintf(contextName, "CH%u", (unsigned)scanChannel);
    }
    else if (scanSource == SCAN_SRC_BANDS && scanBandCount > 0 && scanBandIndex < scanBandCount)
    {
        if (AviationScan() && (airDx || airKa))
            AirModeTag(contextName, sizeof(contextName));   // modes visible
        else
            snprintf(contextName, sizeof(contextName), "%s", scanBands[scanBandIndex].name);
    }
    else
    {
        static const char *bandNames[7] = {"50M", "108M", "137M", "174M", "350M", "400M", "470M"};
        FREQUENCY_Band_t band = FREQUENCY_GetBand(currentFreq);
        if (band != BAND_NONE)
            snprintf(contextName, sizeof(contextName), "%s", bandNames[band]);
    }

    uint8_t nameEnd = 24;
    if (contextName[0] != 0)
    {
        // Same centering the small-font helper applies for Start < End.
        uint8_t len = (uint8_t)strlen(contextName);
        uint8_t x = (uint8_t)(((128 - (int)len * 7) + 1) / 2);
        UI_PrintStringSmallBufferNormal(contextName, gStatusLine + x);
        nameEnd = (uint8_t)(x + len * 7);
    }

    // Last full sweep time, right of the name (only when it fits).
    if (lastSweepMs != 0 && nameEnd <= 94)
    {
        char t[8];
        if (lastSweepMs < 1000)
            sprintf(t, "%ums", (unsigned)lastSweepMs);
        else
            sprintf(t, "%u.%us", (unsigned)(lastSweepMs / 1000),
                    (unsigned)((lastSweepMs % 1000) / 100));
        GUI_DisplaySmallest(t, 96, 1, true, true);
    }
    if (zoomActive && nameEnd <= 80)
        GUI_DisplaySmallest("ZM", 82, 1, true, true);

    ST7565_BlitStatusLine();
}
#endif

static void FormatFrequency(uint32_t freq, char *buffer) {
    sprintf(buffer, "%u.%05u", freq / 100000, freq % 100000);
}

static void DrawF(uint32_t f)
{
    f = NormalizeScanFrequency(f);
    FormatFrequency(f, String);
    // Centered horizontally (Start < End makes the helper center the text);
    // the band/channel tag on the status row is centered the same way.
    UI_PrintStringSmallNormal(String, 0, 127, 0);

#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
    ShowChannelName(f);
#endif
}

static void DrawNums()
{
    // scan speed (key 7), small, top-left of the graph area
    if (currentState == SPECTRUM)
        GUI_DisplaySmallest(speedName[scanSpeed], 0, IsSurveyPreset() ? 16 : 9, false, true);

    if (currentState == SPECTRUM && scanSource == SCAN_SRC_CHANNELS)
    {
        // Channel scan keeps the list size at the top left. The steps count,
        // scan step, modulation and listen BW texts were removed from the
        // spectrum screens to declutter the top area.
        sprintf(String, "%uCH", (unsigned)scanChannelCount);
        GUI_DisplaySmallest(String, 0, 1, false, true);
    }

    if (scanSource == SCAN_SRC_CHANNELS)
    {
        // Channel scan: show the active scan list and the position within
        // the sweep instead of a meaningless first..last frequency range.
        if (scanList)
        {
            // built-in lists: the name of the last channel a lock was heard
            // on (stays after the lock ends; the list tag is on the status row)
            if (lastListName)
            {
                snprintf(String, sizeof(String), "%s", lastListName);
                GUI_DisplaySmallest(String, 0, 49, false, true);
            }
        }
        else
        {
            if (gEeprom.SCAN_LIST_DEFAULT > MR_CHANNELS_LIST)
                sprintf(String, "SL ALL");
            else
                sprintf(String, "SL%u", (unsigned)gEeprom.SCAN_LIST_DEFAULT);
            GUI_DisplaySmallest(String, 0, 49, false, true);

            sprintf(String, "%u/%u", (unsigned)(scanInfo.i + 1), (unsigned)scanChannelCount);
            GUI_DisplaySmallest(String, 48, 49, false, true);
        }
    }
    else
    {
        // Range/band sweep: the scanned span, start on the left and stop
        // right-aligned. The old "center ±step" line was confusing.
        FormatFrequency(GetFStart(), String);
        GUI_DisplaySmallest(String, 0, 49, false, true);

        FormatFrequency(GetFEnd(), String);
        GUI_DisplaySmallest(String, 128, 49, false, true);

        if (IsSurveyPreset())
        {
            // Z = zooms, O = opens since start (shows where hits get lost)
            sprintf(String, "Z%u O%u A%u", (unsigned)statZooms, (unsigned)statOpens,
                    (unsigned)statAudible);
            GUI_DisplaySmallest(String, (uint8_t)(64 - strlen(String) * 2), 49, false, true);

            // B = best hit of the last sweep: dB over its column + frequency
            // (a zoom needs +8); L = last zoom result + its best dBm
            if (lastBestF)
            {
                const int16_t ex = lastBestEx / 2;
                sprintf(String, "B%+d %lu.%03lu", (int)ex,
                        (unsigned long)(lastBestF / 100000u),
                        (unsigned long)((lastBestF / 100u) % 1000u));
                GUI_DisplaySmallest(String, 0, 9, false, true);
            }
            if (lastZoomWhy != '-')
            {
                sprintf(String, "L%c %d", lastZoomWhy, (int)lastZoomDbm);
                GUI_DisplaySmallest(String, 128, 9, false, true);
            }
        }
    }
}

static bool SpectrumColumnAtOrAboveY(const uint8_t *topY, uint8_t x, uint8_t y)
{
    int8_t start = (x > 0) ? -1 : 0;
    int8_t end = (x < 127) ? 1 : 0;

    for (int8_t dx = start; dx <= end; dx++)
    {
        uint8_t n = x + dx;
        if (topY[n] != SPECTRUM_TOPY_SKIP && topY[n] <= y + 1)
            return true;
        if (peakHoldY[n] != PEAK_HOLD_INIT && peakHoldY[n] <= y + 1)
            return true;
    }

    return false;
}

static void DrawRssiTriggerLevel(const uint8_t *topY)
{
    if (settings.rssiTriggerLevel == RSSI_MAX_VALUE || monitorMode)
        return;
    uint8_t y = Rssi2Y(settings.rssiTriggerLevel);
    for (uint8_t x = 0; x < 128; x += 2)
    {
        if (SpectrumColumnAtOrAboveY(topY, x, y))
            continue;
        if (y <= 4 && x >= 41 && x <= 114)
            continue; // frequency text (rows 0-4, x 43..112)
        if (gFrameBuffer[y / 8][x] & (1 << (y % 8)))
            continue;
        PutPixel(x, y, true);
    }
}

static void DrawArrow(uint8_t x)
{
    for (signed i = -2; i <= 2; ++i)
    {
        signed v = x + i;
        if (!(v & 128))
        {
            gFrameBuffer[5][v] |= (0b01111000 << my_abs(i)) & 0b01111000;
        }
    }
}

static bool GetDirection(KEY_Code_t key) {
    return (key == KEY_UP) ? gEeprom.SET_NAV : !gEeprom.SET_NAV;
}

// Returns true if the key was handled (stop state-specific processing).
static bool OnKeyDownCommon(uint8_t key) {
    bool isTrue = (key == KEY_3 || key == KEY_STAR);

    switch (key)
    {
    case KEY_3:
    case KEY_9:
        // dbMax zoom (the capture gate lives on STAR/F as DynSQL).
        UpdateDbMax(isTrue);
        return true;
    case KEY_STAR:
    case KEY_F:
        UpdateRssiTriggerLevel(isTrue);
        return true;
    case KEY_0:
        ToggleModulation();
        return true;
    case KEY_6:
        if (AviationScan())
        {
            // aviation scans: 6 cycles NORM > KA (V8 AGC) > KAF (fixed
            // gain) > AMF (AM servo)
            airKa = (uint8_t)((airKa + 1u) % AIR_MODES);
            if (isListening && settings.modulationType == MODULATION_AM)
            {
                AirKaRestore();
                RADIO_SetupAGC(false, lockAGC);
                if (airKa) AirKaApply();
            }
            redrawStatus = true;
            redrawScreen = true;
            return true;
        }
        ToggleListeningBW();
        return true;
    case KEY_SIDE2:
        ToggleBacklight();
        return true;
    }
    return false;
}

static void OnKeyDown(uint8_t key) {
    bool isTrue = (key == KEY_1 || key == KEY_2);

    // Band picker overlay (Close Call style): its own key map while open.
    if (bandMenuOpen)
    {
        switch (key)
        {
        case KEY_UP:
            if (bandMenuSel == 0)
                bandMenuSel = (uint8_t)(scanBandCount - 1);
            else
                bandMenuSel--;
            redrawScreen = true;
            break;
        case KEY_DOWN:
            if (bandMenuSel + 1 >= scanBandCount)
                bandMenuSel = 0;
            else
                bandMenuSel++;
            redrawScreen = true;
            break;
        case KEY_MENU:
        case KEY_PTT:
            bandMenuOpen = false;
            scanBandIndex = bandMenuSel;
            RelaunchScan();
            preventKeypress = false;   // hold-repeat stays live after the restart
            redrawScreen = true;
            redrawStatus = true;
            break;
        case KEY_EXIT:
            bandMenuOpen = false;
            redrawScreen = true;
            break;
        default:
            break;
        }
        return;
    }

    if (AviationScan() && key == KEY_1)
    {
        // aviation scans: 1 toggles normal / DX (further reach)
        airDx = !airDx;
        settings.rssiTriggerLevel = ComputeTriggerLevel();
        redrawStatus = true;
        redrawScreen = true;
        return;
    }

    if (key == KEY_7)
    {
        // every scan: 7 cycles NORMAAL > SNEL > SNELLER > SNELST > ULTRA
        scanSpeed = (uint8_t)((scanSpeed + 1u) % ARRAY_SIZE(speedGuard));
        if (scanSource == SCAN_SRC_CHANNELS)
        {
            listProgress.speed = scanSpeed + 1;
            redrawScreen = true;
            return;
        }
        ResetSurveyFloors();               // other speed = other reading scale
        lastSweepMs  = 0;
        newScanStart = true;
        redrawStatus = true;
        redrawScreen = true;
        return;
    }

    if (scanSource == SCAN_SRC_CHANNELS && (key == KEY_4 || key == KEY_5 || key == KEY_PTT))
        return;

    switch (key)
    {
    case KEY_1:
    case KEY_7:
        // the fixed-band presets are built for their own raster (the UHF
        // survey on 25 kHz): key 1 changed it behind their back
        if (activePreset)
            break;
        UpdateScanStep(isTrue);
        break;
    case KEY_2:
    case KEY_8:
        UpdateFreqChangeStep(isTrue);
        break;
    case KEY_UP:
    case KEY_DOWN:
        // BAND mode: switch to the previous/next band and restart the sweep.
        if (scanSource == SCAN_SRC_BANDS && scanBandCount > 1)
        {
            int8_t bandDir = GetDirection(key) ? 1 : -1;
            scanBandIndex = (uint8_t)((scanBandIndex + scanBandCount + bandDir) % scanBandCount);
            RelaunchScan();
            // Hold-to-repeat must keep working: without this the sweep
            // restart would swallow the key until the next sweep end and
            // one band would cost roughly a full sweep.
            preventKeypress = false;
            redrawScreen = true;
            redrawStatus = true;
            break;
        }
        // CHANNEL mode: the arrows pick the scan list (SL1..SL50, then ALL)
        // and the sweep restarts on it. KEY_1 remains the skip button.
        if (scanSource == SCAN_SRC_CHANNELS && !scanList)
        {
            const uint8_t prev = gEeprom.SCAN_LIST_DEFAULT;
            uint8_t list = prev;
            if (GetDirection(key))
                list = (list >= MR_CHANNELS_LIST + 1) ? 1 : (uint8_t)(list + 1);
            else
                list = (list <= 1) ? (uint8_t)(MR_CHANNELS_LIST + 1) : (uint8_t)(list - 1);

            gEeprom.SCAN_LIST_DEFAULT = list;
            LoadScanChannels();
            if (scanChannelCount == 0)
            {
                // List is empty: keep the previous selection.
                gEeprom.SCAN_LIST_DEFAULT = prev;
                LoadScanChannels();
            }
            else
            {
                SETTINGS_SaveSettings();
                RelaunchScan();
                preventKeypress = false;   // same as band switch: keep hold-repeat
            }
            redrawScreen = true;
            redrawStatus = true;
            break;
        }
        // If the spectrum is currently receiving (green LED on),
        // force-stop RX and restart sweep in the requested direction.
        if (isListening) {
            ResumeSweepInDirection(GetDirection(key));
            break;
        }
#ifdef ENABLE_SCAN_RANGES
        if (!gScanRangeStart) {
#endif
        UpdateCurrentFreq(GetDirection(key));
#ifdef ENABLE_SCAN_RANGES
        }
#endif
        break;
    case KEY_SIDE1:
        if (scanSource == SCAN_SRC_CHANNELS)
        {
            // an empty list sits on the VFO frequency: nothing to block
            if (scanChannelCount == 0)
                break;
            // just after a call its name is still shown: block that channel,
            // not the one the sweep has moved on to (the sweep restarts)
            if (!isListening && listHeard[0])
                scanInfo.f = listHeardF;
            const uint32_t f = isListening ? peak.f : scanInfo.f;
            snprintf(listNote, sizeof(listNote), "BLOCKED %u.%04u",
                     (unsigned)(f / 100000), (unsigned)(f % 100000 / 10));
            listNoteTick = gGlobalSysTickCounter;
            listHeard[0] = '\0';
        }
        BlockFreq(true);    // SIDE1: user block, remembered across reboots
        break;
    case KEY_5:
#ifdef ENABLE_SCAN_RANGES
        if (!gScanRangeStart)
#endif
            FreqInput();
        break;
    case KEY_4:
#ifdef ENABLE_SCAN_RANGES
        if (!gScanRangeStart)
#endif
            ToggleStepsCount();
        break;
    case KEY_PTT:
        SetState(STILL);
        TuneToPeak();
        break;

    case KEY_MENU:
        // Band scan: open the full-screen band picker (Close Call style).
        if (scanSource == SCAN_SRC_BANDS && scanBandCount > 0)
        {
            bandMenuOpen = true;
            bandMenuSel = (scanBandIndex < scanBandCount) ? scanBandIndex : 0;
            redrawScreen = true;
        }
        break;

    case KEY_EXIT:
        if (menuState)
        {
            menuState = 0;
            break;
        }
        if (scanSource == SCAN_SRC_CHANNELS)
            SPECTRUM_ClearListProgress();
        // Persist the spectrum settings and the minimum-dBm values (the
        // shared Close Call record).
        SpecSaveNow();
#ifdef ENABLE_FEAT_F4HWN_RESUME_STATE
        gEeprom.CURRENT_STATE = 0;
        SETTINGS_WriteCurrentState();
#endif
        DeInitSpectrum();
        break;
    default:
        break;
    }
}

static void OnKeyDownFreqInput(KEY_Code_t key)
{
    switch (key)
    {
    case KEY_0...KEY_9:
    case KEY_STAR:
    case KEY_EXIT:
        if (freqInputIndex == 0 && key == KEY_EXIT)
        {
            SetState(previousState);
            break;
        }
        UpdateFreqInput(key);
        break;
    case KEY_MENU:
        if (tempFreq < F_MIN || tempFreq > F_MAX)
        {
            break;
        }
        SetState(previousState);
        currentFreq = tempFreq;
        if (currentState == SPECTRUM)
        {
            ResetBlacklist();
            RelaunchScan();
        }
        else
        {
            SetF(currentFreq);
        }
        break;
    default:
        break;
    }
}

static void OnKeyDownStill(KEY_Code_t key) {
    switch (key)
    {
    case KEY_UP:
    case KEY_DOWN:
        if (menuState) {
            SetRegMenuValue(menuState, GetDirection(key));
            break;
        }
        UpdateCurrentFreqStill(GetDirection(key));
        break;
    case KEY_5:
        FreqInput();
        break;
    case KEY_SIDE1:
        monitorMode = !monitorMode;
        break;
    case KEY_MENU:
        menuState = (menuState == ARRAY_SIZE(registerSpecs) - 1) ? 1 : menuState + 1;
        redrawScreen = true;
        break;
    case KEY_EXIT:
        if (!menuState)
        {
            SetState(SPECTRUM);
            lockAGC = false;
            monitorMode = false;
            RelaunchScan();
            break;
        }
        menuState = 0;
        break;
    default:
        break;
    }
}

static void RenderFreqInput() { UI_PrintString(freqInputString, 2, 127, 0, 8); }

static void RenderStatus()
{
    UI_StatusClear();
    DrawStatus();
#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
    // Same pass as the clear: the context tag must never be missing from a
    // freshly drawn status row (it used to be wiped here and only restored
    // on the next Render tick).
    ShowChannelName(0);
#endif
    ST7565_BlitStatusLine();
}

// Full-screen band picker (Close Call style list): MENU in band scan opens
// it; UP/DOWN move the highlight, MENU/PTT confirm, EXIT cancels.
static void RenderBandMenu()
{
    char line[32];
    UI_DisplayClear();

    snprintf(line, sizeof(line), "SELECT BAND %u/%u",
             (unsigned)(bandMenuSel + 1), (unsigned)scanBandCount);
    UI_PrintStringSmallBold(line, 0, 0, 0);

    // Scroll window: rows 1..6 below the title (row 7 is out of bounds).
    uint8_t first = 0;
    if (bandMenuSel >= BAND_MENU_VISIBLE)
        first = (uint8_t)(bandMenuSel - (BAND_MENU_VISIBLE - 1));

    for (uint8_t row = 0; row < BAND_MENU_VISIBLE; row++)
    {
        uint8_t p = (uint8_t)(first + row);
        if (p >= scanBandCount)
            break;
        if (p == bandMenuSel)
        {
            snprintf(line, sizeof(line), ">%s", scanBands[p].name);
            UI_PrintStringSmallBold(line, 0, 0, (uint8_t)(row + 1));
        }
        else
        {
            snprintf(line, sizeof(line), " %s", scanBands[p].name);
            UI_PrintStringSmallNormal(line, 0, 0, (uint8_t)(row + 1));
        }
    }

    ST7565_BlitFullScreen();
}

static bool ZoomVisible(void);
static void RenderZoom(void);

static void RenderSpectrum()
{
    if (bandMenuOpen)
    {
        RenderBandMenu();
        return;
    }

    if (ZoomVisible())
    {
        RenderZoom();
        return;
    }

    // The graph stays hidden until the first sweep has completed: the very
    // first measurements run while the RX chain is still settling and used
    // to paint the whole screen at the top for a few seconds. Never longer
    // than 3 s, whatever keeps the sweep from completing (opens, hand-offs).
    if (graphWarmup && gGlobalSysTickCounter - warmStartTick > 300u)
        graphWarmup = false;
    if (!graphWarmup)
    {
        uint16_t steps = scanInfo.measurementsCount ? scanInfo.measurementsCount
                                                    : GetStepsCount();
        uint8_t arrowX = (steps > 1) ? (uint8_t)(128u * peak.i / (steps - 1)) : 0;
        uint8_t topY[128];

        BuildCurrentSpectrumTopY(topY);
        DrawArrow(arrowX);
        DrawSpectrumCurve(topY);
        DrawRssiTriggerLevel(topY);
    }

    // Live frequency (the old code showed the stale peak from the previous
    // sweep, so during scanning the display never followed the sweep).
    DrawF(scanInfo.f);
    DrawNums();
}

static void RenderStill()
{
    DrawF(fMeasure);

    const uint8_t METER_PAD_LEFT = 3;

    memset(&gFrameBuffer[2][METER_PAD_LEFT], 0b00010000, 121);

    for (int i = 0; i < 121; i += 5)
    {
        gFrameBuffer[2][i + METER_PAD_LEFT] = 0b00110000;
    }

    for (int i = 0; i < 121; i += 10)
    {
        gFrameBuffer[2][i + METER_PAD_LEFT] = 0b01110000;
    }

    uint8_t x = Rssi2PX(rssiSmoothed, 0, 121);
    for (int i = 0; i < x; ++i)
    {
        if (i % 5)
        {
            gFrameBuffer[2][i + METER_PAD_LEFT] |= 0b00000111;
        }
    }

    int dbm = Rssi2DBm(rssiSmoothed);
    uint8_t s = DBm2S(dbm);
    sprintf(String, "S: %u", s);
    GUI_DisplaySmallest(String, 4, 25, false, true);
    sprintf(String, "%d dBm", dbm);
    GUI_DisplaySmallest(String, 28, 25, false, true);

    if (!monitorMode)
    {
        uint8_t x = Rssi2PX(settings.rssiTriggerLevel, 0, 121);
        gFrameBuffer[2][METER_PAD_LEFT + x] = 0b11111111;
    }

    const uint8_t PAD_LEFT = 4;
    const uint8_t CELL_WIDTH = 30;
    uint8_t offset = PAD_LEFT;
    uint8_t row = 4;

    for (int i = 0, idx = 1; idx <= 3; ++i, ++idx)
    {
        if (idx == 4)
        {
            row += 2;
            i = 0;
        }
        offset = PAD_LEFT + i * CELL_WIDTH;
        if (menuState == idx)
        {
            for (int j = 0; j < CELL_WIDTH; ++j)
            {
                gFrameBuffer[row][j + offset] = 0xFF;
                gFrameBuffer[row + 1][j + offset] = 0xFF;
            }
        }
        sprintf(String, "%s", registerSpecs[idx].name);
        GUI_DisplaySmallest(String, offset + 2, row * 8 + 2, false,
                            menuState != idx);

#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
        sprintf(String, "%ddB", regOptions[idx].options[GetRegMenuValue(idx)]);

        /*
        if(idx == 1)
        {
            sprintf(String, "%ddB", LNAsOptions[GetRegMenuValue(idx)]);
        }
        else if(idx == 2)
        {
            sprintf(String, "%ddB", LNAOptions[GetRegMenuValue(idx)]);
        }
        else if(idx == 3)
        {
            sprintf(String, "%ddB", VGAOptions[GetRegMenuValue(idx)]);
        }
        else if(idx == 4)
        {
            sprintf(String, "%skHz", BPFOptions[(GetRegMenuValue(idx) / 0x2aaa)]);
        }
        */
#else
        sprintf(String, "%u", GetRegMenuValue(idx));
#endif
        GUI_DisplaySmallest(String, offset + 2, (row + 1) * 8 + 1, false,
                            menuState != idx);
    }
}

static void Render()
{
    UI_DisplayClear();

    switch (currentState)
    {
    case SPECTRUM:
        RenderSpectrum();
        break;
    case FREQ_INPUT:
        RenderFreqInput();
        break;
    case STILL:
        RenderStill();
        break;
    }

    // Display blit is done incrementally (one page per tick) — see Tick().
}

// List scans: what the channel strip shows on top of the progress, or NULL.
static const char *ListStripNote(void)
{
    const uint32_t now = gGlobalSysTickCounter;
    if (listNote[0] && now - listNoteTick < LIST_NOTE_TICKS)
        return listNote;
    listNote[0] = '\0';
    if (isListening)
        listHeardTick = now;
    if (listHeard[0] && now - listHeardTick < LIST_HEARD_TICKS)
        return listHeard;
    listHeard[0] = '\0';
    return NULL;
}

// A lock opened: frequency and name of the channel for the strip.
static void ListSetHeard(uint32_t f, uint16_t ch)
{
    char name[12] = "";
    const char *n = name;
    if (scanList)
        n = ListAt(ch)->n;
    else
        SETTINGS_FetchChannelName(name, ch);
    snprintf(listHeard, sizeof(listHeard), "%u.%04u %s",
             (unsigned)(f / 100000), (unsigned)(f % 100000 / 10), n);
    listHeardF = f;
    listHeardTick = gGlobalSysTickCounter;
    listNote[0] = '\0';
}

// List scans have no spectrum status row: show what a key changed.
static void ListKeyNote(uint8_t key)
{
    static const char *const bwName[] = {"WIDE", "NARROW", "NARROWER"};
    static const char *const airName[AIR_MODES] = {"NORM", "KA", "KAF", "AMF"};

    switch (key)
    {
    case KEY_STAR:
    case KEY_F:
        snprintf(listNote, sizeof(listNote), "MIN %d dBm",
                 (int)SPECTRUM_GetMinDbm(MinDbmContext()));
        break;
    case KEY_1:
        if (!AviationScan())
            return;
        snprintf(listNote, sizeof(listNote), "DX %s", airDx ? "ON" : "OFF");
        break;
    case KEY_6:
        if (AviationScan())
            snprintf(listNote, sizeof(listNote), "LISTEN %s", airName[airKa % AIR_MODES]);
        else
            snprintf(listNote, sizeof(listNote), "FILTER %s",
                     bwName[settings.listenBw % ARRAY_SIZE(bwName)]);
        break;
    case KEY_0:
        snprintf(listNote, sizeof(listNote), "SCAN MODE %s", gModulationStr[scanBaseModulation]);
        break;
    case KEY_7:
        snprintf(listNote, sizeof(listNote), "SPEED S%u", (unsigned)(scanSpeed + 1));
        break;
    case KEY_UP:
    case KEY_DOWN:
        listNote[0] = listHeard[0] = '\0';     // show the list and its progress
        return;
    default:
        return;
    }
    listNoteTick = gGlobalSysTickCounter;
    redrawScreen = true;
}

static bool HandleUserInput()
{
    kbd.prev = kbd.current;
    kbd.current = KEYBOARD_GetKey();

    if (kbd.current != KEY_INVALID && kbd.current == kbd.prev)
    {
        if (kbd.counter < 16)
            kbd.counter++;
        else
            kbd.counter -= 3;
        SYSTEM_DelayMs(20);
    }
    else
    {
        kbd.counter = 0;
    }

    if (scanSource == SCAN_SRC_CHANNELS)
    {
        const bool arrows = kbd.current == KEY_UP || kbd.current == KEY_DOWN;
        if ((kbd.counter == 1 || (kbd.counter == 16 && arrows)))
        {
            if (!OnKeyDownCommon(kbd.current))
                OnKeyDown(kbd.current);
            if (isInitialized)
                ListKeyNote(kbd.current);
        }
        return true;
    }

    // Spectrum MENU key handling:
    // - short press => action on release
    // - long press  => one-shot at counter==16
    if (currentState == SPECTRUM)
    {
        if (kbd.current == KEY_INVALID && kbd.prev == KEY_MENU)
        {
            if (menuKeyPendingShort && !menuKeyLongHandled)
                OnKeyDown(KEY_MENU);
            menuKeyPendingShort = false;
            menuKeyLongHandled = false;
        }
        else if (kbd.current != KEY_MENU && kbd.prev != KEY_MENU)
        {
            menuKeyPendingShort = false;
            menuKeyLongHandled = false;
        }
    }

    // A key fires after N consecutive equal reads. This runs once per tick:
    // while sweeping a tick is ~40-60 ms (8 steps), so 3 repeats needed a
    // ~250 ms hold and short taps were lost ("press several times, hard").
    // Sweeping: fire on the 2nd equal read (~50 ms, still debounced);
    // listening/still ticks are short, keep the original 3.
    const uint8_t firstFire = (currentState == SPECTRUM && !isListening) ? 1 : 3;
    if (kbd.counter == firstFire || kbd.counter == 16)
    {
        if (currentState == SPECTRUM && kbd.current == KEY_MENU)
        {
            if (kbd.counter == firstFire)
            {
                menuKeyPendingShort = true;
                menuKeyLongHandled = false;
            }
            else if (kbd.counter == 16 && !menuKeyLongHandled)
            {
                menuKeyPendingShort = false;
                menuKeyLongHandled = true;
                ResetSpectrumToDefaults();
            }
            return true;
        }

        if (currentState == FREQ_INPUT)
            OnKeyDownFreqInput(kbd.current);

        else if (!OnKeyDownCommon(kbd.current)) {
            if (currentState == SPECTRUM)
                OnKeyDown(kbd.current);
            else if (currentState == STILL)
                OnKeyDownStill(kbd.current);
        }
    }

    return true;
}

static bool Scan()
{
    uint8_t slot = GetHistorySlot(scanInfo.i);
    const bool shared = scanInfo.measurementsCount > ARRAY_SIZE(rssiHistory);

    // Blocked frequencies never get measured. With one step per column the
    // column stays blank (RSSI_MAX_VALUE). In large sweeps a column holds
    // several steps: only the blocked step is skipped - blanking the column
    // stopped its other (voice) channels from ever being measured, e.g. the
    // airband channels next to 120.000/130.000 and the ACARS frequencies.
    if (IsBlacklistedFreq(scanInfo.f))
    {
        if (!shared)
            rssiHistory[slot] = RSSI_MAX_VALUE;
        return false;
    }

    // (a stale blank mark - e.g. an expired 30 s static skip - is
    // overwritten by the measurement)
    {
        SetFScan(scanInfo.f);
        Measure();
        UpdateScanInfo();
    }
    return true;
}

static void NextScanStep()
{
    ++peak.t;

    if (scanSource == SCAN_SRC_CHANNELS)
    {
        scanChannel = StepScanChannel(scanForward ? 1 : -1);
        scanInfo.f = ChanFreq(scanChannel);
        if (scanForward) ++scanInfo.i;
        else --scanInfo.i;
        return;
    }

    if (scanForward) {
        ++scanInfo.i;
        scanInfo.f += scanInfo.scanStep;
    } else {
        --scanInfo.i;
        scanInfo.f -= scanInfo.scanStep;
    }
}

#if SPECTRUM_INTERLACE_LARGE_SWEEPS
static bool UseInterlacedSweep()
{
    // Channels step by channel number, not by frequency — never interlace.
    return scanSource != SCAN_SRC_CHANNELS &&
           scanInfo.measurementsCount > ARRAY_SIZE(rssiHistory) &&
           interlaceStride > 1;
}

static bool NextScanStepInterlaced()
{
    uint16_t next = scanInfo.i + interlaceStride;

    if (next < scanInfo.measurementsCount)
    {
        scanInfo.i = next;
        scanInfo.f += (uint32_t)interlaceStride * scanInfo.scanStep;
        return false;
    }

    for (uint16_t phase = interlacePhase + 1; phase < interlaceStride; ++phase)
    {
        if (phase < scanInfo.measurementsCount)
        {
            interlacePhase = phase;
            scanInfo.i = phase;
            scanInfo.f = GetFStart() + (uint32_t)phase * scanInfo.scanStep;
            return false;
        }
    }

    interlacePhase = 0;
    return true;
}
#endif

static void FinalizeCompletedSweep()
{
    if (scanSource == SCAN_SRC_CHANNELS)
        DecayStrikes();
    if (IsSurveyPreset())
    {
        for (uint8_t c = 0; c < 128; c++)
        {
            if (colCnt[c] == 0) continue;
            const uint16_t m = (uint16_t)(colSum[c] / colCnt[c]);   // typical level
            uint16_t fl = colFloor[c];
            if (fl == 0)       fl = m;
            else if (m < fl)   fl = (uint16_t)((fl + m) / 2u);       // fast down
            else               fl = (uint16_t)(fl + (m - fl + 7u) / 8u); // slow up
            colFloor[c] = fl;
        }
        floorsLearned = true;
        lastBestEx  = sweepBestEx;
        lastBestF   = sweepBestF;
        sweepBestEx = -999;
        sweepBestF  = 0;
    }

    if (! (scanInfo.measurementsCount >> 7)) // if (scanInfo.measurementsCount < 128)
        memset(&rssiHistory[scanInfo.measurementsCount], 0,
               sizeof(rssiHistory) - scanInfo.measurementsCount * sizeof(rssiHistory[0]));

    // Auto-adjust dbMax unless the user has overridden it manually.
    if (manualDbMaxTimer > 0) {
        if (--manualDbMaxTimer == 0)
            redrawStatus = true;
    } else if (!manualSetFlag) {
        int newMax = Rssi2DBm(scanInfo.rssiMax) + 5;
        int dbMin = settings.dbMin + 10;
        if (newMax < dbMin)
            newMax = dbMin;
        if (newMax > 10)
            newMax = 10;
        settings.dbMax = newMax;
    }

    // Sweep timing (10 ms systick). Sweeps interrupted by listening never get
    // here, so the value is the pure sweep time.
    {
        const uint32_t ms = (gGlobalSysTickCounter - sweepStartTick) * 10u;
        lastSweepMs = (ms > 65000u) ? 65000u : (uint16_t)ms;
        redrawStatus = true;
    }

    // Next full sweep starts from the opposite side to avoid directional bias.
    scanStartFromLeft = !scanStartFromLeft;
    newScanStart = true;

    // The first completed sweep has established the display scale.
    graphWarmup = false;
}

// UHF/SATCOM survey zoom: a coarse hit gets a slow, reliable look at
// +-1 MHz around it (12.5 kHz steps, full settle wait, ~0.8 s) before
// anything opens. Finds the real/strongest carrier near the hit (also when
// the fast coarse sweep read it off or too weak) and filters out false
// coarse readings: nothing above the gate in the zoom = no lock.
// The zoom is drawn live as its own +-1 MHz spectrum ("ZOOM"), stays on
// screen while listening to the carrier it found, and for 1 s otherwise.
#define ZOOM_HALF_SPAN 100000u   // 1 MHz (10 Hz units)
#define ZOOM_STEP        1250u   // 12.5 kHz (lock is fine-tuned +-6.25 after)
#define ZOOM_PTS  ((2u * ZOOM_HALF_SPAN) / ZOOM_STEP + 1u)
static uint16_t zoomHist[ZOOM_PTS];
static uint16_t zoomCount = 0;       // points measured so far
static uint32_t zoomLo = 0, zoomHi = 0, zoomMarkF = 0;
static bool     zoomView = false;    // zoom picture held during the listen
static uint32_t zoomShowUntil = 0;   // systick: brief hold after a miss
static uint32_t zoomCentreF = 0;     // the coarse hit the zoom is centred on

static bool ZoomVisible(void)
{
    return zoomActive || (zoomView && isListening) ||
           (int32_t)(zoomShowUntil - gGlobalSysTickCounter) > 0;
}

static void RenderZoom(void)
{
    const uint16_t total = (uint16_t)((zoomHi - zoomLo) / ZOOM_STEP + 1u);
    for (uint8_t x = 0; x < 128; x++)
    {
        // max of the zoom points that fall in this column
        const uint16_t a = (uint16_t)((uint32_t)x * total / 128u);
        uint16_t b = (uint16_t)((uint32_t)(x + 1) * total / 128u);
        if (b <= a) b = a + 1;
        uint16_t r = 0;
        bool any = false;
        for (uint16_t k = a; k < b && k < zoomCount; k++)
        {
            any = true;
            if (zoomHist[k] > r) r = zoomHist[k];
        }
        if (!any || r == 0)
            continue;
        const uint8_t y0 = Rssi2Y(r);
        for (uint8_t y = y0; y <= DrawingEndY; y++)
            if (y == y0 || ((x + y) & 1) == 0)
                PutPixel(x, y, true);
    }
    // gate line (dotted)
    if (settings.rssiTriggerLevel != RSSI_MAX_VALUE && !monitorMode)
    {
        const uint8_t gy = Rssi2Y(settings.rssiTriggerLevel);
        for (uint8_t x = 0; x < 128; x += 4)
            PutPixel(x, gy, true);
    }
    // marker on the carrier found / listened to
    if (zoomHi > zoomLo && zoomMarkF >= zoomLo && zoomMarkF <= zoomHi)
        DrawArrow((uint8_t)((zoomMarkF - zoomLo) * 127u / (zoomHi - zoomLo)));

    // the zoom's centre (the hit) while zooming, the carrier found after
    DrawF(zoomActive ? zoomCentreF : zoomMarkF);
    GUI_DisplaySmallest(zoomActive ? "ZOOM..." : "ZOOM", 0, 1, false, true);
    if (!zoomActive && isListening)
    {
        // chip noise meter while listening: <= 48 = clean (speaker on)
        sprintf(String, "N%u", (unsigned)lastListenNoise);
        GUI_DisplaySmallest(String, 0, 8, false, true);
    }
    FormatFrequency(zoomLo, String);
    GUI_DisplaySmallest(String, 0, 49, false, true);
    FormatFrequency(zoomHi, String);
    GUI_DisplaySmallest(String, 128, 49, false, true);
}

static void ZoomAroundPeak(void)
{
    const uint32_t fs = GetFStart(), fe = GetFEnd();
    const uint32_t c  = peak.f;
    uint32_t lo = (c > fs + ZOOM_HALF_SPAN) ? c - ZOOM_HALF_SPAN : fs;
    uint32_t hi = (c + ZOOM_HALF_SPAN < fe) ? c + ZOOM_HALF_SPAN : fe;

    zoomActive = true;
    zoomLo = lo;
    zoomHi = hi;
    zoomCentreF = c;
    zoomMarkF = c;
    zoomCount = 0;
    RenderStatus();

    uint32_t best = c;
    uint16_t bestR = 0;
    for (uint32_t f = lo; f <= hi && zoomCount < ZOOM_PTS; f += ZOOM_STEP)
    {
        uint16_t r = 0;
        if (!IsBlacklistedFreq(f))
        {
            SetFScan(f);
            r = GetRssi();
            if (r > bestR) { bestR = r; best = f; }
            // feed the display column of this frequency
            const uint32_t idx = (f - fs) / scanInfo.scanStep;
            if (idx < scanInfo.measurementsCount)
                SetRssiHistory((uint16_t)idx, r);
        }
        zoomHist[zoomCount++] = r;
        if ((zoomCount & 15u) == 0u)       // live picture every 16 points
        {
            zoomMarkF = best;
            UI_DisplayClear();
            RenderZoom();
            ST7565_BlitFullScreen();
        }
    }

    zoomActive = false;
    zoomMarkF  = best;

    // The zoom judges its best against its OWN readings (full settle wait,
    // so not the coarse floor's scale): it must stand FLOOR_MARGIN above
    // the zoom's median, else it is just the local noise/splatter level.
    {
        static uint16_t tmp[ZOOM_PTS];   // static: keep it off the 1 KB stack
        uint16_t n = 0;
        for (uint16_t k = 0; k < zoomCount; k++)
        {
            const uint16_t v = zoomHist[k];
            if (v == 0) continue;               // blocked points
            uint16_t j = n++;
            while (j > 0 && tmp[j - 1] > v) { tmp[j] = tmp[j - 1]; j--; }
            tmp[j] = v;
        }
        lastZoomDbm = Rssi2DBm(bestR);
        lastZoomWhy = '?';
        if (n >= 8 && bestR < (uint16_t)(tmp[n / 2] + FLOOR_MARGIN))
        {
            bestR = 0;                          // no real carrier: no open
            lastZoomWhy = 'M';
        }
    }
    zoomView   = true;                      // held while listening to it
    zoomShowUntil = gGlobalSysTickCounter + 100u;   // 1 s if nothing opens
    redrawStatus = true;
    redrawScreen = true;

    peak.f    = best;
    peak.rssi = bestR;
    {
        uint32_t idx = (best - fs + scanInfo.scanStep / 2) / scanInfo.scanStep;
        if (idx >= scanInfo.measurementsCount) idx = scanInfo.measurementsCount - 1;
        peak.i = (uint16_t)idx;
    }
}

// Scan-to-main (menu ScnMain): the aviation lists (CIV / MIL / CIV+MIL) and
// the AIRBAND / MIL AIR scans hand a signal they open on to the main screen
// - VFO on the frequency with its demodulation, filter and step, the name
// shown in the second VFO line - and leave; the main screen's receiver
// (AM servo, chip squelch) plays it, and after a quiet spell the same scan
// resumes (app/scanhand.c). Returns true when the scan has been left.
static uint8_t HandoffSource(void)
{
    if (!gSetting_scan_main)
        return SCANHAND_SRC_NONE;
    if (scanList == LIST_CIV)    return SCANHAND_SRC_CIV;
    if (scanList == LIST_MIL)    return SCANHAND_SRC_MIL;
    if (scanList == LIST_CIVMIL) return SCANHAND_SRC_CIVMIL;
    if (!scanList && activePreset == &presetAirband) return SCANHAND_SRC_AIRBAND;
    if (!scanList && activePreset == &presetMil)     return SCANHAND_SRC_MILAIR;
    return SCANHAND_SRC_NONE;
}

static bool HandoffToMain(void);

// ---- Channel scans: open on the spot, revisit recently active channels ----
// A list sweep used to open only at the END of each half-sweep, and only on
// the sweep's single strongest reading: a short call heard early in the
// sweep was confirmed up to a sweep later (often gone by then), a second
// active channel in the same sweep was never opened, and a stale strong
// peak blocked a new one for two half-sweeps. Now every channel opens the
// moment it reads over its own gate. Channels that were just active (ATC:
// the reply comes on the same frequency within seconds) are re-measured
// between every HOT_EVERY list steps for 2 minutes. A channel that keeps
// failing the confirmation (steady noise over the gate) is checked only
// every other sweep (strikes).
#define CH_STRIKES     4
#define HOT_N          4
#define HOT_EVERY      12
#define HOT_KEEP_TICKS 12000u           // 120 s in 10 ms ticks
static uint32_t strikeF[CH_STRIKES];
static uint8_t  strikeN[CH_STRIKES];
static uint32_t hotF[HOT_N], hotT[HOT_N];
static uint16_t hotCh[HOT_N];
static uint8_t  hotOwner = 0xFF, hotMemoryList = 0, hotNext = 0, hotGap = 0;
static uint16_t hotOwnerN = 0;

static bool StruckOut(uint32_t f)
{
    for (uint8_t k = 0; k < CH_STRIKES; k++)
        if (strikeN[k] && AbsDiff(strikeF[k], f) <= 100u)
            return strikeN[k] >= 2;
    return false;
}

static void Strike(uint32_t f, bool add)
{
    uint8_t w = 0;
    for (uint8_t k = 0; k < CH_STRIKES; k++)
    {
        if (strikeN[k] && AbsDiff(strikeF[k], f) <= 100u)
        {
            if (!add)            strikeN[k] = 0;
            else if (strikeN[k] < 3) strikeN[k]++;
            return;
        }
        if (strikeN[k] < strikeN[w]) w = k;
    }
    if (add)
    {
        strikeF[w] = f;
        strikeN[w] = 1;
    }
}

static void DecayStrikes(void)
{
    for (uint8_t k = 0; k < CH_STRIKES; k++)
        if (strikeN[k]) strikeN[k]--;
}

static void HotOwnerCheck(void)
{
    const uint8_t memoryList = scanList ? 0 : gEeprom.SCAN_LIST_DEFAULT;
    if (hotOwner != scanList || hotMemoryList != memoryList || hotOwnerN != scanChannelCount)
    {
        memset(hotF, 0, sizeof(hotF));
        hotOwner  = scanList;
        hotMemoryList = memoryList;
        hotOwnerN = scanChannelCount;
    }
}

static void HotAdd(uint32_t f, uint16_t ch)
{
    uint8_t w = 0;
    for (uint8_t k = 0; k < HOT_N; k++)
    {
        if (hotF[k] == f) { w = k; break; }
        if (hotF[k] == 0 || (int32_t)(hotT[k] - hotT[w]) < 0) w = k;
        if (hotF[w] == 0) break;
    }
    hotF[w]  = f;
    hotCh[w] = ch;
    hotT[w]  = gGlobalSysTickCounter;
}

// One channel reading against that channel's gate; on a confirmed carrier
// it opens (listen, or hand-off to the main screen). True = opened.
static bool ChannelTryOpen(uint32_t f, uint16_t rssi, uint16_t ch)
{
    if (rssi == 0 || rssi >= RSSI_MAX_VALUE || StruckOut(f))
        return false;

    const PeakInfo savedPeak = peak;
    const uint16_t savedPeakCh = peakCh, savedCh = scanChannel;
    peak.f = f;
    peak.rssi = rssi;
    peak.i = scanInfo.i;
    peak.t = 0;
    peakCh = ch;
    uint16_t gate = ComputeTriggerLevel();
    gate = (gate <= (uint16_t)(RSSI_MAX_VALUE - LISTEN_OPEN_HYST_RSSI))
               ? (uint16_t)(gate + LISTEN_OPEN_HYST_RSSI) : RSSI_MAX_VALUE;
    if (rssi < gate)
    {
        peak = savedPeak;
        peakCh = savedPeakCh;
        return false;
    }

    scanChannel = ch;                   // the opened channel (modulation, bins)
    AutoTriggerLevel();
    if (!TryOpenPeak())
    {
        Strike(f, true);
        scanChannel = savedCh;
        peak = savedPeak;
        peakCh = savedPeakCh;
        AutoTriggerLevel();
        return false;
    }
    Strike(peak.f, false);
    HotAdd(peak.f, ch);
    if (HandoffToMain())
        return true;
    ToggleRX(true);
    TuneToPeak();
    ListSetHeard(peak.f, ch);
    redrawScreen = true;
    return true;
}

// Between every HOT_EVERY list steps: re-measure the next recently active
// channel. True = it opened.
static bool HotCheck(void)
{
    if (++hotGap < HOT_EVERY)
        return false;
    hotGap = 0;
    for (uint8_t n = 0; n < HOT_N; n++)
    {
        const uint8_t k = hotNext;
        hotNext = (uint8_t)((hotNext + 1u) % HOT_N);
        if (hotF[k] == 0)
            continue;
        if (gGlobalSysTickCounter - hotT[k] > HOT_KEEP_TICKS)
        {
            hotF[k] = 0;                // quiet for 2 minutes: drop it
            continue;
        }
        if (hotF[k] == scanInfo.f || IsBlacklistedFreq(hotF[k]))
            continue;
        SetFScan(hotF[k]);
        const uint16_t r = GetRssi();
        return ChannelTryOpen(hotF[k], r, hotCh[k]);
    }
    return false;
}

void SPECTRUM_KeepFloorsOnce(void)
{
    keepFloorsReq = true;
}

static bool HandoffToMain(void)
{
    const uint8_t src = HandoffSource();
    if (src == SCANHAND_SRC_NONE || peak.f == 0)
        return false;

    // demodulation as TuneToPeak would pick it
    scanInfo.f = peak.f;
    ModulationMode_t mod = scanBaseModulation;
    if (scanSource == SCAN_SRC_CHANNELS)
        mod = FetchChannelModulation(scanChannel);
    if (peak.f >= 10800000u && peak.f <= 13700000u)
        mod = MODULATION_AM;

    const char *name = 0;
    if (scanList)
        for (uint16_t k = 0; k < scanListN; k++)
            if (AbsDiff(ListAt(k)->f, peak.f) <= 100u)
            {
                name = ListAt(k)->n;
                lastListName = name;
                break;
            }

    handList = scanList;               // a resume of this scan keeps its floors
    handCh   = scanChannel;            // and starts on this channel
    SpecSaveNow();                     // as on EXIT
#ifdef ENABLE_FEAT_F4HWN_RESUME_STATE
    gEeprom.CURRENT_STATE = 0;
    SETTINGS_WriteCurrentState();
#endif
    DeInitSpectrum();
    SCANHAND_Start(src, peak.f, mod, name);
    return true;
}

static void UpdateScan()
{
    if (scanSource == SCAN_SRC_CHANNELS)
    {
        if (scanChannelCount == 0)
            return;
        if (HotCheck())
            return;
        const bool measured = Scan();
        // Each channel is counted on the outward leg. The return leg rechecks
        // channels already visited in this sweep.
        if (scanForward)
        {
            ++listProgress.visited;
            if (measured)
                ++listProgress.measured;
        }
        if (measured && ChannelTryOpen(scanInfo.f, scanInfo.rssi, scanChannel))
            return;
    }
    else
        Scan();

#if SPECTRUM_INTERLACE_LARGE_SWEEPS
    if (UseInterlacedSweep())
    {
        bool atEnd = (scanInfo.i + interlaceStride >= scanInfo.measurementsCount);

        if (!atEnd)
        {
            ++peak.t;
            (void)NextScanStepInterlaced();
            return;
        }

        preventKeypress = false;

        // every column has a sample after the first phase: show the graph
        if (graphWarmup && interlacePhase == 0)
            graphWarmup = false;

        bool zoomed = false, zoomSuppressed = false;
        if (IsSurveyPreset())
        {
            // this phase's best candidate relative to its own column floor
            ResetPeak();
            if (candF && floorsLearned && candExcess > sweepBestEx)
            {
                sweepBestEx = candExcess;
                sweepBestF  = candF;
            }
            if (candF && (!floorsLearned || candExcess >= (int16_t)COL_HIT_MARGIN))
            {
                peak.f    = candF;
                peak.rssi = candR;
                peak.i    = candI;
            }
            candF = 0;
        }
        else
            UpdatePeakInfo();
        // Survey: once the column floors are learned, a hit standing 8 dB
        // over its column zooms regardless of the dBm setting (fast coarse
        // readings come out low); the dBm gate then applies to the zoom's
        // properly settled best reading.
        if (IsSurveyPreset() && peak.f &&
            (floorsLearned || IsPeakOverOpenLevel()))
        {
            // A carrier that a recent zoom already rejected sits within
            // +-150 kHz: don't zoom on it (or its splatter) again
            bool inDone = false;
            for (uint8_t k = 0; k < zoomDoneN; k++)
                if (peak.f >= zoomDoneLo[k] && peak.f <= zoomDoneHi[k])
                    inDone = true;
            if (inDone || NearActiveSkip(peak.f, 2500u))   // +-25 kHz: splatter
            {
                ResetPeak();               // falls through as "no hit"
                zoomSuppressed = true;
            }

            else
            {
                ZoomAroundPeak();
                zoomed = true;
                if (statZooms < 999) statZooms++;
            }
        }
        if (zoomed && lastZoomWhy != 'M')
            lastZoomWhy = IsPeakOverOpenLevel() ? 'C' : 'G';   // 'C' -> 'O' below
        if (TryOpenPeak())
        {
            if (HandoffToMain())
                return;
            if (zoomed) lastZoomWhy = 'O';
            if (IsSurveyPreset() && statOpens < 999) statOpens++;
            listenHeard   = false;
            resumeValid   = true;
            resumeI       = scanInfo.i;
            resumeF       = scanInfo.f;
            lockStartTick = gGlobalSysTickCounter;
            ToggleRX(true);
            TuneToPeak();
            return;
        }
        if (zoomed || zoomSuppressed)
        {
            // Zoomed but nothing opened (carrier unstable, e.g. digital TDMA,
            // or below the gate): skip the strongest carrier the zoom found
            // (30 s, escalating to 4 min), so the sweep does not zoom on the
            // same busy spot every phase. Then forget this hit.
            // Skip only on the 2nd failure of the same carrier in a row (one
            // failed confirm on e.g. a PMR channel must not blank it).
            if (zoomed && peak.f && peak.rssi >= GetOpenLevel())
            {
                if (lastZoomFailF && AbsDiff(peak.f, lastZoomFailF) <= 1249u)
                {
                    AddNoiseSkip(peak.f);
                    lastZoomFailF = 0;
                }
                else
                    lastZoomFailF = peak.f;
            }
            // remember this span as examined for the rest of the sweep
            if (zoomed && zoomDoneN < ARRAY_SIZE(zoomDoneLo))
            {
                zoomDoneLo[zoomDoneN] = zoomLo;
                zoomDoneHi[zoomDoneN] = zoomHi;
                zoomDoneN++;
            }
            ResetPeak();
            if (!IsSurveyPreset())
            {
                scanInfo.rssiMax = 0;
                scanInfo.fPeak   = 0;
                scanInfo.iPeak   = 0;
            }
        }

        ++peak.t;
        if (!NextScanStepInterlaced())
            return;

        FinalizeCompletedSweep();
        return;
    }
#endif

    bool atEnd = scanForward ? (scanInfo.i >= scanInfo.measurementsCount - 1)
                             : (scanInfo.i <= 1);

    if (!atEnd)
    {
        NextScanStep();
        return;
    }

    // End of half-sweep: unlock keypad; Render() fires on its own timer.
    preventKeypress = false;

    UpdatePeakInfo();
    // (channel sweeps open per channel in ChannelTryOpen)
    if (scanSource != SCAN_SRC_CHANNELS && TryOpenPeak())
    {
        if (HandoffToMain())
            return;
        ToggleRX(true);
        TuneToPeak();
        return;
    }

    if (scanReturnPending)
    {
        // Finish the opposite half-sweep before finalizing this cycle.
        scanReturnPending = false;
        scanForward = !scanForward;
        NextScanStep();
        return;
    }

    // Full round trip done.
    FinalizeCompletedSweep();
}

static void UpdateStill()
{
    Measure();
    redrawScreen = true;
    preventKeypress = false;

    peak.rssi = scanInfo.rssi;
    // EMA α=0.25 for display only; seed on first sample
    rssiSmoothed = rssiSmoothed ? (rssiSmoothed * 3 + scanInfo.rssi) >> 2
                                : scanInfo.rssi;
    AutoTriggerLevel();

    if (IsPeakOverOpenLevel() || monitorMode) {
        ToggleRX(true);
    }
}

// End a listen: back to sweeping (resumes an interrupted interlaced sweep).
static void ReleaseListen(void)
{
    zoomView = false;
    zoomShowUntil = 0;
    ToggleRX(false);
    ResetScanStats();
    ResetPeak();
    RequestAutoTriggerRecalibration();
    redrawStatus = true;

#if SPECTRUM_INTERLACE_LARGE_SWEEPS
    if (resumeValid && currentState == SPECTRUM && UseInterlacedSweep())
    {
        // continue the interrupted sweep at the next phase
        resumeValid = false;
        sweepStartTick += gGlobalSysTickCounter - lockStartTick; // pure sweep time
        if (settings.modulationType != scanBaseModulation)
        {
            settings.modulationType = scanBaseModulation;
            SetModulationSpec(scanBaseModulation);
        }
        scanInfo.i = resumeI;
        scanInfo.f = resumeF;
        if (NextScanStepInterlaced())
            FinalizeCompletedSweep();      // that was the last phase
        return;
    }
#endif
    newScanStart = true;
}

static void UpdateListening()
{
    preventKeypress = false;
    AmfService();                   // AMF: AM servo on the 10 ms systick

    // listenT counts down with 1ms delay per tick — no SPI during this phase.
    if (listenT)
    {
        listenT--;
        SYSTEM_DelayMs(1);
        // DMR/TDMA check: one RSSI read every 20 ms, first 0.5 s only
        if (settings.modulationType == MODULATION_FM && !monitorMode &&
            digN < DIG_WINDOW && ++digTick >= 20)
        {
            digTick = 0;
            const uint16_t r = BK4819_GetRSSI();
            if (digPrev)
            {
                const uint16_t d = (r > digPrev) ? r - digPrev : digPrev - r;
                if (d >= DIG_SWING) digSwing++;
            }
            digPrev = r;
            if (++digN == DIG_WINDOW && digSwing >= DIG_MIN)
            {
                digFound = true;
                ToggleAudio(false);
                listenT = 0;            // decide on this tick
            }
        }
        return;
    }

    // --- Single SPI burst: all BK4819 accesses happen here, once per
    // listenT expiry (every 320 ms).  SPI repeats at ~3 Hz — below the
    // audible range.  Between bursts the bus is completely silent.

#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
    bool tailFound = checkIfTailFound();
    if (tailFound)
    {
        ReleaseListen();
        return;
    }
#endif

    if (currentState == SPECTRUM)
    {
        // UHF/SATCOM: the sweep filter is in 25k mode, the listen filter in
        // 12.5k mode. Flipping the mode every tick and reading the noise
        // meter right after made it report static -> the speaker stayed
        // muted and every lock was released. Measure on the listen filter.
        if (IsSurveyPreset())
            Measure();      // listen filter differs from the sweep's: no flip
        else
        {
            BK4819_WriteRegister(0x43, GetBWRegValueForScan());
            Measure();
            BK4819_WriteRegister(0x43, ListenBWReg());
        }
    }
    else
    {
#ifndef ENABLE_FEAT_F4HWN_SPECTRUM
        if (currentState == STILL)
        {
            ToggleRX(false);
            ResetScanStats();
            ResetPeak();
            RequestAutoTriggerRecalibration();
            newScanStart = true;
            redrawStatus = true;
            return;
        }
#endif
        Measure();
    }

    peak.rssi = scanInfo.rssi;
    // zoom picture: keep the listened carrier's point live
    if (zoomView && zoomMarkF >= zoomLo && zoomMarkF <= zoomHi)
    {
        const uint32_t k = (zoomMarkF - zoomLo + ZOOM_STEP / 2) / ZOOM_STEP;
        if (k < zoomCount) zoomHist[k] = scanInfo.rssi;
    }
    rssiSmoothed = rssiSmoothed ? (rssiSmoothed * 3 + scanInfo.rssi) >> 2
                                : scanInfo.rssi;
    redrawScreen = true;
    redrawStatus = true;

    bool abruptDrop = false;
    if (!monitorMode && listenPrevRssi != RSSI_MAX_VALUE &&
        listenPrevRssi > LISTEN_DROP_EXIT_RSSI)
    {
        // End TX usually appears as a sharp RSSI fall; leave RX quickly and
        // resume sweep instead of waiting for the debounce path. The fall
        // must also take the level below the open gate: a strong carrier
        // that dips 10 dB but is still well above it (fading aircraft,
        // flutter, the chip AGC stepping its gain down) is still there - it
        // used to be dropped mid-sentence and re-found a sweep later.
        abruptDrop = (scanInfo.rssi + LISTEN_DROP_EXIT_RSSI) <= listenPrevRssi &&
                     scanInfo.rssi < GetOpenLevel();
    }
    listenPrevRssi = scanInfo.rssi;

    // (V0.0.38-0.0.45 had a "steady carrier" auto-block here. Removed: an AM
    // carrier's level does NOT follow the voice - average power changes by
    // < 1 dB with modulation - so it blocked real ATC transmissions.)

    // Stock KA52M noise gate (NOISE LVL 48): a lock parked on demodulated
    // static is not a voice carrier. After ~1 s of continuous noise the scan
    // releases instead of holding the channel until a manual SKIP. AM is
    // exempt: the chip noise indicator is not meaningful there and airband
    // weak signals must never be dropped.
    lastListenNoise = (uint8_t)(BK4819_ReadRegister(BK4819_REG_65) & 0x007F);
    const bool noiseHigh =
        settings.modulationType != MODULATION_AM &&
        lastListenNoise > NOISE_LVL_OFF;
    if (!noiseHigh && !listenHeard)
    {
        listenHeard = true;
        if (IsSurveyPreset() && statAudible < 999) statAudible++;
    }
    if (!noiseHigh)
        noiseHighCount = 0;

    // FM (PMR446 etc.): mute the speaker right away while the chip reports
    // static, instead of playing ~1 s of hiss before the release below.
    // Monitor mode keeps the audio open on purpose.
    const bool hearIt = monitorMode || (!noiseHigh && !digFound);  // AM: noiseHigh never set
    ToggleAudio(hearIt);
    BK4819_ToggleGpioOut(BK4819_GPIO6_PIN2_GREEN, hearIt);

    // stuck-on-noise tracking (see LISTEN_QUIET_*)
    {
        const uint16_t r = scanInfo.rssi;
        if (r > lsnMax) lsnMax = r;
        if (r < lsnMin) lsnMin = r;
        if (lsnMax >= (uint16_t)(lsnMin + LISTEN_QUIET_SPREAD) &&
            r <= (uint16_t)(lsnMin + LISTEN_QUIET_BAND))
        {
            if (lsnQuietTicks < 255) lsnQuietTicks++;
        }
        else
            lsnQuietTicks = 0;
    }

    // AM carrier gone: back at this channel's noise floor (see LISTEN_GONE_*)
    if (settings.modulationType == MODULATION_AM && lsnFloor != 0 &&
        scanInfo.rssi <= (uint16_t)(lsnFloor + LISTEN_GONE_MARGIN))
    {
        if (lsnGoneTicks < 255) lsnGoneTicks++;
    }
    else
        lsnGoneTicks = 0;

    bool keepListening = monitorMode;
    bool noiseRelease = false;
    if (!keepListening)
    {
        if (digFound)
        {
            noiseRelease = true;    // digital: release and skip right away
            lastNoiseRelF = peak.f; // (skip on this first release, see below)
        }
        else if (noiseHigh)
        {
            noiseHighCount++;
            if (noiseHighCount < NOISE_RELEASE_TICKS)
            {
                listenT = NOISE_RECHECK_MS;
                return;             // parked on static: re-check soon
            }
            noiseHighCount = 0;     // sustained static: release below
            noiseRelease = true;
        }
        else if (lsnGoneTicks >= LISTEN_GONE_TICKS)
        {
            listenLowCount = 0;     // AM transmission over: carrier gone
            keepListening = false;
        }
        else if (abruptDrop)
        {
            listenLowCount = 0;
            keepListening = false;
        }
        else if (lsnQuietTicks >= LISTEN_QUIET_TICKS)
        {
            listenLowCount = 0;     // ~10 s of after-transmission noise
            keepListening = false;
        }
        else if (IsListeningSignalPresent(scanInfo.rssi))
        {
            listenLowCount = 0;
            keepListening = true;
        }
        else if (++listenLowCount < (AirDxOn() ? AIR_DX_RELEASE_LOW : LISTEN_RELEASE_LOW_COUNT))
        {
            keepListening = true;
        }
        else
        {
            listenLowCount = 0;
            keepListening = false;
        }
    }

    if (keepListening)
    {
        listenT = 320;
        return;
    }

    // Skip only on the SECOND static release of the same carrier in a row:
    // one noisy second (weak but readable voice) must not cost 30 s.
    if (noiseRelease && peak.f)
    {
        const uint32_t d = (peak.f > lastNoiseRelF) ? peak.f - lastNoiseRelF
                                                    : lastNoiseRelF - peak.f;
        if (lastNoiseRelF && d <= 1249u)
        {
            AddNoiseSkip(peak.f);
            lastNoiseRelF = 0;
        }
        else
            lastNoiseRelF = peak.f;
    }
    else if (!noiseRelease)
        lastNoiseRelF = 0;                   // a real (non-static) lock in between

    ReleaseListen();
}

static void Tick()
{
    SpecSaveIfDue();                // key changes: written ~1 s later
#ifdef ENABLE_FEAT_F4HWN_K5VIEWER
    // Parse incoming packets on every tick so serial keys are never missed,
    // regardless of whether the screen needs redrawing.
    K5VIEWER_ParseInput();
#endif

    if (gNextTimeslice)
    {
        gNextTimeslice = false;
        BACKLIGHT_Update();
    }

#ifdef ENABLE_SCAN_RANGES
    if (scanSource != SCAN_SRC_CHANNELS && gNextTimeslice_500ms)
    {
        gNextTimeslice_500ms = false;

        // For large scans (>128 steps), refresh display periodically but
        // wait for the full sweep to complete before triggering listen mode.
        // This avoids showing stale rssiHistory data from a previous sweep.
        if (GetStepsCount() > 128 && !isListening)
        {
            redrawScreen = true;
            preventKeypress = false;
        }
    }
#endif

    if (!preventKeypress || scanSource == SCAN_SRC_CHANNELS)
    {
        HandleUserInput();
        if (!isInitialized)
            return;
    }
    if (newScanStart)
    {
        InitScanPosition();
        newScanStart = false;
    }
    if (isListening && currentState != FREQ_INPUT)
    {
        UpdateListening();
    }
    else
    {
        if (currentState == SPECTRUM)
        {
            for (uint8_t n = 0; n < SCAN_STEPS_PER_TICK; n++)
            {
                UpdateScan();
                // stop the burst on anything that needs the outer loop:
                // a lock (listen), a finished sweep (re-init), a mode change
                if (!isInitialized || isListening || newScanStart || currentState != SPECTRUM)
                    break;
            }
        }
        else if (currentState == STILL)
        {
            UpdateStill();
        }
    }
    if (!isInitialized)
        return;

    if (scanSource == SCAN_SRC_CHANNELS)
    {
        if (gNextTimeslice_500ms)
        {
            gNextTimeslice_500ms = false;
            BOARD_ADC_GetBatteryInfo(&gBatteryVoltages[gBatteryCheckCounter++ % 4], &gBatteryCurrent);
            BATTERY_GetReadings(false);
            if (gLowBattery && !gLowBatteryConfirmed && !listLowBatt)
            {
                listLowBatt = true;
                strcpy(listNote, "LOW BATTERY");
                listNoteTick = gGlobalSysTickCounter;
                redrawScreen = true;
            }
            UI_DisplayStatus();
        }
        const uint32_t now = gGlobalSysTickCounter;
        if (redrawScreen || now - listProgressPaintTick >= 15u)
        {
            listProgress.note = ListStripNote();
            UI_MAIN_RefreshScanProgress();
            listProgressPaintTick = now;
            redrawScreen = false;
        }
        return;
    }

    if (redrawStatus || ++statuslineUpdateTimer > 4096)
    {
        RenderStatus();
        redrawStatus = false;
        statuslineUpdateTimer = 0;
    }
    // Render at a fixed rate (RENDER_PERIOD_TICKS) independent of step count,
    // so the CPU burst from Render() never falls below the ~9 Hz flutter-fusion
    // threshold regardless of how many steps the scan uses.  redrawScreen can
    // still force an immediate repaint (key presses, settings changes, etc.).
    if (redrawScreen || ++renderTimer >= RENDER_PERIOD_TICKS)
    {
        Render();
        // For K5Viewer
        #ifdef ENABLE_FEAT_F4HWN_K5VIEWER
            K5VIEWER_Update(false);
        #endif
        redrawScreen = false;
        renderTimer = 0;
    }

    // Send one framebuffer page to the display per tick (~47 Hz full refresh).
    ST7565_BlitLine(renderPage);
    if (++renderPage >= FRAME_LINES)
        renderPage = 0;
}

void APP_RunSpectrum()
{
    settings.backlightState = gEeprom.BACKLIGHT_TIME == 0 ? false : true;

#ifdef ENABLE_AM_FIX
    // The spectrum has its own squelch and never runs the AM gate tick: start
    // with the main-screen AM gate open, or AM listening here would be silent.
    AM_fix_mute_audio(false);
#endif

    // TX here coz it always? set to active VFO
    vfo = gEeprom.TX_VFO;
#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
    LoadSettings();
#endif
    // Shared KA52M DynSQL (same persisted D value as Close Call) and a
    // fresh noise baseline for this session.
    SPECTRUM_LoadParams();
    manualSetFlag = false;
    // Scan-to-main auto-resume of the same scan (seconds later): keep the
    // learned noise floors and skips - relearning them started every resume
    // with a deaf/false-open first sweep.
    keepFloorsNow = keepFloorsReq && handList == scanList;
    keepFloorsReq = false;
    if (!keepFloorsNow)
    {
        scanFloor = 0;
        memset(chanFloorSlots, 0, sizeof(chanFloorSlots));
        memset(noiseSkipF, 0, sizeof(noiseSkipF));
        memset(noiseSkipLevel, 0, sizeof(noiseSkipLevel));
        memset(strikeN, 0, sizeof(strikeN));
    }
    blacklistFreqsCount = 0;
    lastNoiseRelF = 0;
    confirmFailF = 0;
    bandMenuOpen = false;
    lastSweepMs = 0;
    SPECTRUM_LoadUserBlocks();
    // No stale gate from the EEPROM: the first sweep must learn the noise
    // floor before anything can open (prevents an instant noise-open).
    settings.rssiTriggerLevel = RSSI_MAX_VALUE;

    // Sweep source requested by F+6/F+7/F+8 or the Quick Menu.
    scanSource = requestedScanSource;
    requestedScanSource = SCAN_SRC_RANGE;
    if (scanSource == SCAN_SRC_CHANNELS)
    {
        LoadScanChannels();
        SetState(SPECTRUM);
        kbd = (KeyboardState){KEY_INVALID, KEY_INVALID, 0};
        listNote[0] = listHeard[0] = '\0';
        listProgress.note = NULL;
        listLowBatt = false;
    }
    activePreset = requestedPreset;
    requestedPreset = 0;
    if (activePreset)
    {
        scanSource = SCAN_SRC_BANDS;
        scanBands[0].start = activePreset->start;
        scanBands[0].stop  = activePreset->stop;
        memcpy(scanBands[0].name, activePreset->name, sizeof(scanBands[0].name));
        scanBandCount = 1;
        scanBandIndex = 0;
        settings.scanStepIndex = activePreset->stepIdx;
        settings.listenBw      = activePreset->listenBw;
        if (activePreset == &presetMil)
        {
            for (uint8_t k = 0; k < ARRAY_SIZE(milBands); k++)
            {
                scanBands[k].start = milBands[k].start;
                scanBands[k].stop  = milBands[k].stop;
                memcpy(scanBands[k].name, milBands[k].name, sizeof(scanBands[k].name));
            }
            scanBandCount = ARRAY_SIZE(milBands);
        }
        if (activePreset == &presetUhf)
        {
            for (uint8_t k = 0; k < ARRAY_SIZE(uhfBands); k++)
            {
                scanBands[k].start = uhfBands[k].start;
                scanBands[k].stop  = uhfBands[k].stop;
                memcpy(scanBands[k].name, uhfBands[k].name, sizeof(scanBands[k].name));
            }
            scanBandCount = ARRAY_SIZE(uhfBands);
        }
        if (activePreset == &presetSatcom)
        {
            for (uint8_t k = 0; k < ARRAY_SIZE(satcomBands); k++)
            {
                scanBands[k].start = satcomBands[k].start;
                scanBands[k].stop  = satcomBands[k].stop;
                memcpy(scanBands[k].name, satcomBands[k].name, sizeof(scanBands[k].name));
            }
            scanBandCount = ARRAY_SIZE(satcomBands);
        }
        // (the airband ACARS / VDL channels are permanently blocked for every
        // scan now, see IsAirbandData)
    }
    else if (scanSource == SCAN_SRC_BANDS)
    {
        LoadScanBands();
        if (scanBandCount == 0)
            scanSource = SCAN_SRC_RANGE;   // no band entries — fall back
    }

    // set the current frequency in the middle of the display
#ifdef ENABLE_SCAN_RANGES
    if (gScanRangeStart)
    {
        currentFreq = initialFreq = gScanRangeStart;
        // Keep saved spectrum step/count in scan-range mode.
        // Previously this branch forced scanStepIndex from VFO step and
        // stepsCount to STEPS_128 on every entry, which made the user think
        // spectrum settings were not persisted.
        #ifdef ENABLE_FEAT_F4HWN_RESUME_STATE
            gEeprom.CURRENT_STATE = 5;
        #endif
    }
    else {
#endif
        currentFreq = initialFreq = gTxVfo->pRX->Frequency -
                                    ((GetStepsCount() / 2) * GetScanStep());
        #ifdef ENABLE_FEAT_F4HWN_RESUME_STATE
            gEeprom.CURRENT_STATE = 4;
        #endif
#ifdef ENABLE_SCAN_RANGES
    }
#endif

    #ifdef ENABLE_FEAT_F4HWN_RESUME_STATE
        SETTINGS_WriteCurrentState();
    #endif

    BackupRegisters();

    isListening = true; // to turn off RX later
    newScanStart = true;
    scanStartFromLeft = true;

    // The speaker flag survives between scans; if the main screen opened the
    // audio path meanwhile, ToggleAudio(false) below would skip the GPIO
    // ("already off") and the sweep would be heard. Force the real switch.
    audioState = true;
    ToggleRX(true), ToggleRX(false); // hack to prevent noise when squelch off
    SetModulationSpec(settings.modulationType =
        activePreset ? (ModulationMode_t)activePreset->modulation : gTxVfo->Modulation);
    scanBaseModulation = settings.modulationType;

#ifdef ENABLE_FEAT_F4HWN_SPECTRUM
    BK4819_SetFilterBandwidth(settings.listenBw, false);
#else
    BK4819_SetFilterBandwidth(settings.listenBw = BK4819_FILTER_BW_WIDE, false);
#endif
    // ... and sweep on the scan filter from the very first step: it used to
    // stay on the listen filter set above (REG_43 0x3028, weak-signal 4 kHz)
    // until the first lock and release, so the first sweeps read the band
    // differently (floor, gate) from every later one.
    BK4819_WriteRegister(BK4819_REG_43, GetBWRegValueForScan());

    // Reset dynamic spectrum state on every entry.
    // Persisted settings are step/count/listenBW only; trigger and dB window
    // are runtime values and should not carry over between sessions.
    // manualSetFlag = false;
    // settings.rssiTriggerLevel = RSSI_MAX_VALUE;

    RearmRuntimeState();

    isInitialized = true;
    if (scanSource == SCAN_SRC_CHANNELS)
    {
        UI_DisplayStatus();
        UI_DisplayMain();
        listProgressPaintTick = gGlobalSysTickCounter;
        redrawScreen = false;
    }

    while (isInitialized)
    {
#if defined(ENABLE_USB)
        if (UART_IsCommandAvailable(UART_PORT_VCP)) {
            UART_HandleCommand(UART_PORT_VCP);
        }
#endif
#if defined(ENABLE_UART)
        if (UART_IsCommandAvailable(UART_PORT_UART)) {
            UART_HandleCommand(UART_PORT_UART);
        }
#endif
        Tick();
    }

    BACKLIGHT_TurnOn();
}

// Quick Menu: whole civil airband 118-137 MHz, AM, 25 kHz raster.
void APP_RunAirbandSpectrum(void)
{
    requestedPreset = &presetAirband;
    APP_RunSpectrum();
    activePreset = 0;
}

// Quick menu: the built-in lists (MIL / CIV / CIV+MIL / SAT LIST).
static void RunList(uint8_t id, const ListEntry_t *a, const ListEntry_t *const *ptrs, uint16_t n)
{
    scanList  = id;
    scanListA = a;
    scanListP = ptrs;
    scanListN = n;
    lastListName = 0;
    SPECTRUM_SetScanSource(SCAN_SRC_CHANNELS);
    APP_RunSpectrum();
    scanList  = LIST_NONE;
    scanListA = 0;
    scanListP = 0;
    scanListN = 0;
}

void APP_RunSatListSpectrum(void)
{
    gSetting_satcom_afc = 1;            // Doppler / off-raster: as the SATCOM scan
    RunList(LIST_SAT, satList, 0, (uint16_t)ARRAY_SIZE(satList));
    gSetting_satcom_afc = 0;
}

void APP_RunCivListSpectrum(void)
{
    RunList(LIST_CIV, civList, 0, (uint16_t)ARRAY_SIZE(civList));
}

void APP_RunMilListSpectrum(void)
{
    RunList(LIST_MIL, milList, 0, (uint16_t)ARRAY_SIZE(milList));
}

void APP_RunCivMilListSpectrum(void)
{
    RunList(LIST_CIVMIL, 0, civMilList, (uint16_t)ARRAY_SIZE(civMilList));
}

// Quick Menu: military aviation UHF (AM) 225-380 MHz.
void APP_RunMilSpectrum(void)
{
    requestedPreset = &presetMil;
    APP_RunSpectrum();
    activePreset = 0;
}

// Quick Menu: fast UHF survey 400-470 MHz.
void APP_RunUhfSpectrum(void)
{
    requestedPreset = &presetUhf;
    APP_RunSpectrum();
    activePreset = 0;
}

// Quick Menu: the 16 PMR446 channels, narrow FM.
void APP_RunPmrSpectrum(void)
{
    requestedPreset = &presetPmr;
    APP_RunSpectrum();
    activePreset = 0;
}

void APP_RunSatcomSpectrum(void)
{
    // UHF SATCOM scanner preset (240-270 MHz family): KA52M recipe (V5.5
    // changelog: BW32 + AFC for +-10 kHz Doppler correction). We only pin the
    // center frequency and force AFC on for the duration of the scan via
    // gSetting_satcom_afc (consumed by RADIO_SetModulation in radio.c); the
    // engine's own persisted step/bandwidth settings are left untouched.
    gSetting_satcom_afc = 1;
    requestedPreset = &presetSatcom;
    APP_RunSpectrum();
    activePreset = 0;
    gSetting_satcom_afc = 0;
}
