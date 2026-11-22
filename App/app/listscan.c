// Main-screen scanner for the aviation lists and ranges (see listscan.h).
//
// Sweep: the BK4829 is retuned channel after channel with the chip squelch
// held shut (REG_78 open threshold 255), the audio off and a fixed full
// front-end gain (REG_13 0x03FF, AGC off), and the RSSI is read after a
// 1.5 ms settle. A channel whose RSSI reaches the squelch's own open level
// (menu Sql, the calibration table of its band: VHF / UHF) is looked at once
// more 25 ms later - RSSI again and the noise indicator against the same
// Sql level - and only then tuned on the main screen (VFO frequency, AM/FM,
// filter, step). There the radio's own squelch decides: it opens (the call
// is heard as on any main-screen frequency) or it does not within 0.6 s and
// the channel is skipped for 10 s. After a call the main screen keeps the
// channel for 2 s for the reply, then the sweep continues. The 6 channels
// heard most recently (5 minutes) are measured again between every 4 sweep
// steps and never get an automatic skip.

#include <string.h>

#include "app/listscan.h"
#include "app/spectrum.h"
#ifdef ENABLE_AM_FIX
    #include "driver/am_fix.h"
#endif
#include "driver/bk4819.h"
#include "driver/bk4819-regs.h"
#include "driver/py25q16.h"
#include "driver/gpio.h"
#include "driver/keyboard.h"
#include "driver/st7565.h"
#include "driver/system.h"
#include "driver/systick.h"
#include "external/printf/printf.h"
#include "frequencies.h"
#include "functions.h"
#include "misc.h"
#include "radio.h"
#include "settings.h"
#include "ui/helper.h"
#include "ui/ui.h"

// Scan speed, key 7 (S1 default):
//   S1  F4HWN fast scan (its ENABLE_FEAT_F4HWN_SCAN_FASTER): no fixed settle
//       - the glitch indicator settles (<= 50 us), the first RSSI read is
//       discarded - 6 channels per 10 ms tick (~600 ch/s); a reading near the
//       candidate level is read again 350 us later (the higher counts).
//   S2 1.5 ms / S3 3 ms / S4 6 ms / S5 10 ms / S6 15 ms settle.
// Candidate (as F4HWN): at least 4 dB over the running noise floor of the
// sweep (VHF / UHF path each: down at once, up 1/8 per reading, relearned
// every pass) AND at most 8 / 6 / 5 / 4 / 3 / 2 dB (S1..S6) under the Sql
// open level - the quicker the read, the lower it comes out. The floor
// keeps plain noise out, the settled second look (25 ms, RSSI + noise +
// glitch at the Sql level) decides.
static const uint16_t lsSettleUs[6]  = {0, 1500, 3000, 6000, 10000, 15000};
static const uint8_t  lsPerTick[6]   = {6, 4, 2, 1, 1, 1};
static const uint8_t  lsCandMargin[6] = {16, 12, 10, 8, 6, 4};
static uint8_t        lsSpeed        = 0;
#define LS_SPEEDS       6
#define LS_CAND_MARGIN  (lsCandMargin[lsSpeed])
#define LS_FLOOR_MARGIN 8       // raw: 4 dB over the running floor
#define LS_RECHECK_US   350
static uint16_t lsFloor[2] = {0xFFFF, 0xFFFF};     // VHF / UHF path
static uint16_t OpenRssi(uint32_t f);
#define LS_VERIFY_MS    15      // second look: RSSI + noise + glitch indicator
#define LS_WAIT_TICKS   40      // tuned: 0.4 s for the chip squelch to open
#define LS_HANG_TICKS   100     // 1 s quiet after a call (a fade of a far aircraft
                                // must not end the call), then ...
// ... the sweep goes on in the background and the channel just heard is
// re-measured between every LS_PRIO_EVERY steps for LS_PRIO_TICKS: the
// reply is back on the main screen within milliseconds, and calls on
// other channels are no longer missed during a 2 s wait for it.
#define LS_PRIO_EVERY   2
#define LS_PRIO_TICKS   500u    // 5 s
#define LS_SKIP_N       12
#define LS_SKIP_LONG    3000u   // 30 s: UP/DOWN skip while listening
#define LS_HOT_N        6       // busy channels remembered ...
#define LS_HOT_EVERY    4       // ... re-measured between every 4 sweep steps ...
#define LS_HOT_KEEP     30000u  // ... for 5 min after they were last heard
#define LS_DISP_TICKS   4       // screen refresh while sweeping: 40 ms (25 Hz)
#define LS_SWEEP_R78    0xFFFEu // squelch: open 255 / close 254 = never opens

enum { ST_SWEEP = 0, ST_WAIT, ST_LISTEN };

static uint8_t     lsSrc   = LISTSCAN_SRC_NONE;
static uint8_t     lsState = ST_SWEEP;
static uint8_t     lsList  = 0;         // spectrum list id (0 = range)
static uint32_t    lsStart = 0, lsStep = 0;
static uint16_t    lsCount = 0, lsIdx = 0;
static uint32_t    lsF     = 0;         // channel on screen / tuned
static const char *lsName  = 0;
static uint16_t    lsTimer = 0;
static uint16_t    lsReg30 = 0;
static uint32_t    lsPathF = 0;
static uint8_t     lsDisp  = 0;
static uint8_t     lsHotGap = 0, lsHotNext = 0;
static uint32_t    hotF[LS_HOT_N], hotT[LS_HOT_N];
static uint32_t    skipF[LS_SKIP_N], skipUntil[LS_SKIP_N];
static uint8_t     skipNext = 0;
// No pauses / timeouts on channels (user request). A channel that did not
// open - failed the second look (a weak carrier under the Sql,
// interference), or was tuned and the squelch stayed shut, or is a silent
// carrier - is remembered with its sweep reading; it is still measured
// every pass, and looked at again as soon as it reads 2 dB stronger than
// that (a call starts, a stronger aircraft): no second look, no tune, no
// stutter for the same old carrier. A silent carrier is also listened to
// again every 10 s (voice may start on it). Forgotten once it opens.
#define LS_NO_N         10
#define LS_NO_RISE      4       // raw: 2 dB stronger = something changed
#define LS_NO_SILENT_RE 1000u   // 10 s
static uint32_t    noF[LS_NO_N], noT[LS_NO_N];
static uint16_t    noR[LS_NO_N];
static uint8_t     noSilent[LS_NO_N];
static uint32_t    lsFoundF = 0;        // sweep frequency / reading of the tune
static uint16_t    lsFoundR = 0;
// Silent carrier (AM): the squelch is open but nothing is said - the RSSI
// of a voice-modulated AM carrier swings with the voice, a bare carrier
// stays flat. The chip's RSSI is averaged: calm speech can swing little -
// 3 s under 2 dB cut real calls off. Now 8 s under 1 dB (a bare carrier
// reads dead flat): back to the sweep (remembered as a silent carrier).
#define LS_SILENT_WIN   40      // ticks per window
#define LS_SILENT_SPAN  2       // raw: 1 dB
#define LS_SILENT_WINS  20      // 8 s
static int16_t     ssMin, ssMax;
static uint8_t     ssTicks, ssFlat;
static uint32_t    lsPrioF, lsPrioUntil;  // the channel just heard
static const char *lsPrioName;
static uint8_t     lsPrioGap;
static ModulationMode_t lsChMod = MODULATION_FM;  // CHANNELS: the channel's / RANGE: the VFO's
static char        lsChName[17];

bool LISTSCAN_Active(void)   { return lsSrc != LISTSCAN_SRC_NONE; }
bool LISTSCAN_Sweeping(void) { return lsSrc != LISTSCAN_SRC_NONE && lsState == ST_SWEEP; }

static uint32_t AbsD(uint32_t a, uint32_t b) { return a > b ? a - b : b - a; }

// Channel i of the scan; 0 = not a channel (empty memory / not in the list).
static uint32_t ChanAt(uint16_t i, const char **name)
{
    if (lsList)
        return SPECTRUM_ListEntry(lsList, i, name);
    if (lsSrc == LISTSCAN_SRC_CHANNELS) {
        if (name) *name = 0;
        if (!RADIO_CheckValidChannel(i, true, gEeprom.SCAN_LIST_DEFAULT))
            return 0;
        uint8_t flags = 0;
        PY25Q16_ReadBuffer(ADRESS_CHANNELS + (uint32_t)i * 16u + 11u, &flags, 1);
        lsChMod = ((flags >> 4) < MODULATION_UKNOWN) ? (ModulationMode_t)(flags >> 4) : MODULATION_FM;
        if (name) {
            SETTINGS_FetchChannelName(lsChName, i);
            lsChName[sizeof(lsChName) - 1] = 0;
            *name = lsChName[0] ? lsChName : 0;
        }
        return SETTINGS_FetchChannelFrequency(i);
    }
    if (name) *name = 0;
    return lsStart + (uint32_t)i * lsStep;
}

static ModulationMode_t ModFor(uint32_t f)
{
    switch (lsSrc) {
        case LISTSCAN_SRC_SAT: case LISTSCAN_SRC_SATCOM:
        case LISTSCAN_SRC_PMR: case LISTSCAN_SRC_UHF:
            return MODULATION_FM;
        case LISTSCAN_SRC_CHANNELS: case LISTSCAN_SRC_RANGE:
            return (f >= 10800000u && f <= 13700000u) ? MODULATION_AM : lsChMod;
        default:                                       // aviation
            return (f < 10800000u) ? MODULATION_FM : MODULATION_AM;   // DHC low-VHF FM
    }
}

static bool Skipped(uint32_t f)
{
    for (uint8_t k = 0; k < LS_SKIP_N; k++)
        if (skipF[k] && AbsD(skipF[k], f) <= 100u &&
            (int32_t)(skipUntil[k] - gGlobalSysTickCounter) > 0)
            return true;
    return false;
}

static void Skip(uint32_t f, uint32_t ticks)
{
    // the same frequency's entry, else a free / expired one, else round robin
    uint8_t k = 0xFF;
    for (uint8_t i = 0; i < LS_SKIP_N; i++)
        if (skipF[i] && AbsD(skipF[i], f) <= 100u) { k = i; break; }
    for (uint8_t i = 0; k == 0xFF && i < LS_SKIP_N; i++)
        if (skipF[i] == 0 || (int32_t)(skipUntil[i] - gGlobalSysTickCounter) <= 0) k = i;
    if (k == 0xFF) {
        k = skipNext;
        skipNext = (uint8_t)((skipNext + 1u) % LS_SKIP_N);
    }
    skipF[k]     = f;
    skipUntil[k] = gGlobalSysTickCounter + ticks;
}

static int8_t NoFind(uint32_t f)
{
    for (uint8_t k = 0; k < LS_NO_N; k++)
        if (noF[k] && AbsD(noF[k], f) <= 100u)
            return (int8_t)k;
    return -1;
}

// True: the same carrier that did not open before - skip the second look.
static bool NoOpenKnown(uint32_t f, uint16_t r)
{
    const int8_t k = NoFind(f);
    if (k < 0)
        return false;
    if (r > noR[k] + LS_NO_RISE)
        return false;                   // stronger: look again
    if (noSilent[k] && gGlobalSysTickCounter - noT[k] > LS_NO_SILENT_RE)
        return false;                   // silent carrier: listen again
    if (r + 6u < noR[k])
        noR[k] = r;                     // faded 3 dB+: follow it down
    return true;
}

static void NoRemember(uint32_t f, uint16_t r, bool silent)
{
    int8_t k = NoFind(f);
    if (k < 0) {
        k = 0;
        for (uint8_t i = 0; i < LS_NO_N; i++) {
            if (noF[i] == 0) { k = (int8_t)i; break; }
            if ((int32_t)(noT[i] - noT[k]) < 0) k = (int8_t)i;   // oldest
        }
    }
    noF[k] = f;
    noR[k] = r;
    noSilent[k] = silent;
    noT[k] = gGlobalSysTickCounter;
}

static void NoForget(uint32_t f)
{
    const int8_t k = NoFind(f);
    if (k >= 0)
        noF[k] = 0;
}

static void HotAdd(uint32_t f)
{
    uint8_t w = 0;
    for (uint8_t k = 0; k < LS_HOT_N; k++) {
        if (hotF[k] == f) { w = k; break; }
        if (hotF[k] == 0 || (int32_t)(hotT[k] - hotT[w]) < 0) w = k;
    }
    hotF[w] = f;
    hotT[w] = gGlobalSysTickCounter;
}

// The sweep's chip state: squelch shut, audio off, fixed full gain.
static void SweepRegs(void)
{
    BK4819_WriteRegister(BK4819_REG_78, LS_SWEEP_R78);
    BK4819_SetAGC(false);
    BK4819_WriteRegister(BK4819_REG_13, 0x03FF);
    BK4819_SetFilterBandwidth(BK4819_FILTER_BW_WIDE, true);
    lsReg30 = BK4819_ReadRegister(BK4819_REG_30);
    if (lsReg30 == 0) {                 // asleep (battery save): wake it
        BK4819_RX_TurnOn();
        lsReg30 = BK4819_ReadRegister(BK4819_REG_30);
    }
    lsPathF = 0;
    RADIO_InvalidateAGC();              // the main screen must rebuild it
}

static void EnterSweep(void)
{
    if (gCurrentFunction != FUNCTION_FOREGROUND)
        FUNCTION_Select(FUNCTION_FOREGROUND);
    GPIO_DisableAudioPath();
    gEnableSpeaker = false;
    gListScanSweeping = true;
    lsState = ST_SWEEP;
    lsTimer = 0;
    SweepRegs();
}

static uint16_t Measure(uint32_t f)
{
    if (lsPathF == 0 || (f < 28000000u) != (lsPathF < 28000000u))
        BK4819_PickRXFilterPathBasedOnFrequency(f);
    lsPathF = f;
    BK4819_SetFrequency(f);
    BK4819_WriteRegister(BK4819_REG_30, 0);
    BK4819_WriteRegister(BK4819_REG_30, lsReg30);
    if (lsSettleUs[lsSpeed] == 0) {
        // F4HWN: wait for the glitch indicator only (<= 50 us), discard
        // the first read (stale right after the retune)
        uint8_t guard = 50;
        while (guard-- && BK4819_GetGlitchIndicator() >= 200)
            SYSTICK_DelayUs(1);
        BK4819_GetRSSI();
        return BK4819_GetRSSI();
    }
    SYSTICK_DelayUs(lsSettleUs[lsSpeed]);
    // two quick reads, the higher counts: a momentary dip (AM modulation
    // trough, the reading still settling) no longer drops a channel
    const uint16_t a = BK4819_GetRSSI();
    const uint16_t b = BK4819_GetRSSI();
    return (a > b) ? a : b;
}

// Candidate test of a sweep reading (F4HWN's): over the running noise
// floor of its path and near the Sql open level. Not a candidate: the
// reading feeds the floor.
static bool Candidate(uint32_t f, uint16_t r)
{
    const uint16_t open = OpenRssi(f);
    uint16_t *fl = &lsFloor[f >= 28000000u];
    if (*fl == 0xFFFF) {                // first reading of the pass
        *fl = r;
        return r >= open;
    }
    if (r + LS_CAND_MARGIN >= open && r >= *fl + LS_FLOOR_MARGIN)
        return true;
    *fl = (r < *fl) ? r : (uint16_t)((7u * *fl + r + 4u) >> 3);
    return false;
}

// The squelch's open RSSI for f in the sweep's reading. AM is heard on the
// main screen at full gain on weak signals (the servo), as the sweep reads;
// FM at the AGC top entry (-2 dB): its threshold sits 2 dB higher here.
static uint16_t OpenRssi(uint32_t f)
{
    return (uint16_t)(RADIO_SqlThreshold(f, 0, ModFor(f) == MODULATION_AM) + (ModFor(f) == MODULATION_FM ? 4u : 0u));
}

// Second look at a candidate, 25 ms later, with all three criteria of the
// chip squelch at the Sql level's calibration thresholds: RSSI over the open
// level, noise indicator AND glitch indicator under their open thresholds.
// (V0.0.113/114 skipped the glitch criterion: on a well settled sweep (S3)
// plain noise over the RSSI level got through, every such channel was tuned
// and waited 0.6 s for a squelch that never opened - "a second a channel".)
static bool Verify(uint32_t f)
{
    SYSTEM_DelayMs(LS_VERIFY_MS);
    BK4819_GetRSSI();
    if (BK4819_GetRSSI() < OpenRssi(f))
        return false;
    if (BK4819_GetExNoiceIndicator() > RADIO_SqlThreshold(f, 2, false))
        return false;
    return BK4819_GetGlitchIndicator() <= RADIO_SqlThreshold(f, 5, false);
}

// AIRBAND sweeps the 25 kHz raster; 2 of 3 European 8.33 kHz channels sit
// 8.33 kHz off it: listen on the strongest of f - 8.33, f, f + 8.33.
// UHF / SATCOM sweep the 25 kHz raster; channels sit on the 12.5 kHz one
// too: listen on the strongest of f - 12.5, f, f + 12.5 kHz.
static uint32_t Centre833(uint32_t f)
{
    const int32_t off = (lsSrc == LISTSCAN_SRC_AIRBAND) ? 833 :
                        (lsSrc == LISTSCAN_SRC_UHF || lsSrc == LISTSCAN_SRC_SATCOM) ? 1250 : 0;
    if (off == 0)
        return f;
    uint32_t best = f;
    uint32_t bestR = 0;
    for (int8_t d = -1; d <= 1; d++) {
        const uint32_t c = f + (uint32_t)((int32_t)d * off);
        if (SPECTRUM_IsPermanentlyBlocked(c))
            continue;
        uint32_t sum = 0;
        Measure(c);
        for (uint8_t k = 0; k < 3; k++) {
            SYSTICK_DelayUs(1500);
            sum += BK4819_GetRSSI();
        }
        if (sum > bestR + 6) {           // >= 1 dB (3 reads) to move off f
            bestR = sum;
            best  = c;
        }
    }
    return best;
}

static uint8_t StepFor(uint32_t f, ModulationMode_t m)
{
    if (m == MODULATION_AM)
        return (f >= 10800000u && f <= 13700000u) ? STEP_8_33kHz : STEP_25kHz;
    return (RADIO_BestBandwidth(f, m) == BANDWIDTH_WIDE) ? STEP_25kHz : STEP_12_5kHz;
}

// Put f on the main screen: the VFO (RAM) and the full RX setup.
static void Tune(uint32_t f)
{
    VFO_Info_t *v = &gEeprom.VfoInfo[gEeprom.TX_VFO];
    const ModulationMode_t m = ModFor(f);
    RADIO_InitInfo(v, FREQ_CHANNEL, f);
    v->Modulation        = m;
    v->CHANNEL_BANDWIDTH = RADIO_BestBandwidth(f, m);   // per band (AM BW AUTO)
    v->STEP_SETTING      = StepFor(f, m);
    v->StepFrequency     = gStepFrequencyTable[v->STEP_SETTING];
    RADIO_ConfigureSquelchAndOutputPower(v);
    gTxVfo = v;
    gRxVfo = v;
    gListScanSweeping = false;
    RADIO_InvalidateAGC();
    RADIO_SetupRegisters(true);
    gUpdateDisplay = true;
}

static void Found(uint32_t f, const char *name, uint16_t r)
{
    lsFoundF = f;
    lsFoundR = r;
    lsF    = Centre833(f);
    lsName = name ? name : SPECTRUM_KnownName(lsF);
    Tune(lsF);
    lsState = ST_WAIT;
    lsTimer = 0;
}

// Between every LS_HOT_EVERY steps: the next recently heard channel.
static bool HotCheck(void)
{
    if (++lsHotGap < LS_HOT_EVERY)
        return false;
    lsHotGap = 0;
    for (uint8_t n = 0; n < LS_HOT_N; n++) {
        const uint8_t k = lsHotNext;
        lsHotNext = (uint8_t)((lsHotNext + 1u) % LS_HOT_N);
        if (hotF[k] == 0)
            continue;
        if (gGlobalSysTickCounter - hotT[k] > LS_HOT_KEEP) {
            hotF[k] = 0;
            continue;
        }
        if (Skipped(hotF[k]))
            continue;
        const uint16_t r = Measure(hotF[k]);
        if (r + LS_CAND_MARGIN >= OpenRssi(hotF[k]) && !NoOpenKnown(hotF[k], r)) {
            if (Verify(hotF[k])) {
                Found(hotF[k], 0, r);
                return true;
            }
            NoRemember(hotF[k], r, false);
        }
        return false;
    }
    return false;
}

static void SweepTick(void)
{
    // something reconfigured the chip (e.g. a VFO reload): back to sweep state
    if (BK4819_ReadRegister(BK4819_REG_78) != LS_SWEEP_R78)
        SweepRegs();

    for (uint8_t n = 0; n < lsPerTick[lsSpeed]; n++) {
        // the channel just heard, between every 2 steps for 5 s
        if (lsPrioF && (int32_t)(lsPrioUntil - gGlobalSysTickCounter) > 0 &&
            ++lsPrioGap >= LS_PRIO_EVERY) {
            lsPrioGap = 0;
            const uint16_t r = Skipped(lsPrioF) ? 0 : Measure(lsPrioF);
            if (r && r + LS_CAND_MARGIN >= OpenRssi(lsPrioF) && !NoOpenKnown(lsPrioF, r)) {
                if (Verify(lsPrioF)) {
                    Found(lsPrioF, lsPrioName, r);
                    return;
                }
                NoRemember(lsPrioF, r, false);
            }
        }
        if (HotCheck())
            return;
        const char *name;
        uint32_t f = ChanAt(lsIdx, &name);
        // memory channels: run over empty / unlisted slots without a reading
        for (uint8_t k = 0; f == 0 && k < 64; k++) {
            lsIdx = (uint16_t)((lsIdx + 1u) % lsCount);
            f = ChanAt(lsIdx, &name);
        }
        if (f && !SPECTRUM_IsPermanentlyBlocked(f) && !Skipped(f)) {
            uint16_t r = Measure(f);
            if (lsSettleUs[lsSpeed] == 0 && r + LS_CAND_MARGIN + 8u >= OpenRssi(f)) {
                SYSTICK_DelayUs(LS_RECHECK_US);         // near: read again
                BK4819_GetRSSI();
                const uint16_t r2 = BK4819_GetRSSI();
                if (r2 > r) r = r2;
            }
            if (Candidate(f, r) && !NoOpenKnown(f, r)) {
                if (Verify(f)) {
                    Found(f, name, r);
                    return;
                }
                NoRemember(f, r, false);
            }
        }
        lsIdx = (uint16_t)((lsIdx + 1u) % lsCount);
        if (lsIdx == 0)                 // a new pass: relearn the floors
            lsFloor[0] = lsFloor[1] = 0xFFFF;
    }

    // The main screen shows where the sweep is (RAM only) 25 times a second:
    // at 5 Hz the frequency, name and progress bar jumped 40-80 channels at
    // a time ("in blocks"); now they run through continuously. (A redraw +
    // the 12 MHz SPI blit is ~1-2 ms: the sweep keeps its pace.)
    if (++lsDisp >= LS_DISP_TICKS) {
        lsDisp = 0;
        VFO_Info_t *v = &gEeprom.VfoInfo[gEeprom.TX_VFO];
        const char *nm;
        const uint32_t f = ChanAt(lsIdx, &nm);
        if (f) {                        // (an empty memory slot: keep the last)
            lsF    = f;
            lsName = (lsList || lsSrc == LISTSCAN_SRC_CHANNELS) ? nm : 0;
            v->freq_config_RX.Frequency = lsF;
            v->Modulation = ModFor(lsF);
        }
        gUpdateDisplay = true;
    }
}

void LISTSCAN_Tick10ms(void)
{
    if (lsSrc == LISTSCAN_SRC_NONE)
        return;
    gBatterySaveCountdown_10ms = battery_save_count_10ms;   // no battery save

    if (lsState == ST_SWEEP) {
        SweepTick();
        return;
    }

    // tuned: the main screen's squelch decides (on AM the noise gate too)
    bool busy = FUNCTION_IsRx();
#ifdef ENABLE_AM_FIX
    if (busy && gRxVfo && gRxVfo->Modulation == MODULATION_AM &&
        gEeprom.SQUELCH_LEVEL != 0 && !AM_fix_GateIsOpen())
        busy = false;
#endif
    if (gEeprom.SQUELCH_LEVEL == 0) {
        // Sql 0 = squelch always open: judge the carrier by its level (SQL 1
        // close RSSI, the reading referred back to full gain on AM)
        int32_t r = BK4819_GetRSSI();
#ifdef ENABLE_AM_FIX
        if (gRxVfo && gRxVfo->Modulation == MODULATION_AM)
            r -= (int32_t)AM_fix_GetGain_dB() * 2;
#endif
        busy = r >= (int32_t)RADIO_SqlThreshold(lsF, 1, ModFor(lsF) == MODULATION_AM);
    }
    if (lsState == ST_WAIT) {
        if (busy) {
            lsState = ST_LISTEN;
            lsTimer = 0;
            ssTicks = 0;
            ssFlat  = 0;
            HotAdd(lsF);
            gUpdateDisplay = true;
        } else if (++lsTimer >= LS_WAIT_TICKS) {
            // carrier but the squelch stayed shut: remember its level (no
            // pause: it is tuned again as soon as it reads stronger)
            NoRemember(lsFoundF, lsFoundR, false);
            lsIdx = (uint16_t)((lsIdx + 1u) % lsCount);
            EnterSweep();
        }
        return;
    }

    // ST_LISTEN
    if (busy) {
        lsTimer = 0;
        HotAdd(lsF);
        NoForget(lsFoundF);
#ifdef ENABLE_AM_FIX
        if (gRxVfo && gRxVfo->Modulation == MODULATION_AM) {
            // silent carrier check (see LS_SILENT_*)
            const int16_t r = (int16_t)((int16_t)BK4819_GetRSSI() - AM_fix_GetGain_dB() * 2);
            if (ssTicks == 0) { ssMin = r; ssMax = r; }
            if (r < ssMin) ssMin = r;
            if (r > ssMax) ssMax = r;
            if (++ssTicks >= LS_SILENT_WIN) {
                ssFlat = (ssMax - ssMin < LS_SILENT_SPAN) ? (uint8_t)(ssFlat + 1u) : 0;
                ssTicks = 0;
                if (ssFlat >= LS_SILENT_WINS) {
                    // silent carrier: remembered, listened to again in 10 s
                    // or as soon as it reads stronger
                    NoRemember(lsFoundF, lsFoundR, true);
                    lsPrioF = 0;
                    lsIdx = (uint16_t)((lsIdx + 1u) % lsCount);
                    EnterSweep();
                    return;
                }
            }
        }
#endif
    } else if (++lsTimer >= LS_HANG_TICKS) {
        lsPrioF     = lsF;              // back to the sweep, watching it closely
        lsPrioName  = lsName;
        lsPrioUntil = gGlobalSysTickCounter + LS_PRIO_TICKS;
        lsPrioGap   = 0;
        lsIdx = (uint16_t)((lsIdx + 1u) % lsCount);
        EnterSweep();
    }
}

void LISTSCAN_Start(uint8_t src)
{
    lsList = 0;
    switch (src) {
        case LISTSCAN_SRC_CIV:     lsList = 2; break;
        case LISTSCAN_SRC_MIL:     lsList = 1; break;
        case LISTSCAN_SRC_CIVMIL:  lsList = 3; break;
        case LISTSCAN_SRC_SAT:     lsList = 4; break;
        case LISTSCAN_SRC_NL:      lsList = 5; break;
        case LISTSCAN_SRC_AIRBAND: lsStart = 11800000u; lsStep = 2500u; break;
        case LISTSCAN_SRC_MILAIR:  lsStart = 22500000u; lsStep = 2500u; break;
        case LISTSCAN_SRC_PMR:     lsStart = 44600625u; lsStep = 1250u; lsCount = 16; break;
        case LISTSCAN_SRC_UHF:     lsStart = 40000000u; lsStep = 2500u; lsCount = 2801; break;
        case LISTSCAN_SRC_SATCOM:  lsStart = 24300000u; lsStep = 2500u; lsCount = 1081; break;
        case LISTSCAN_SRC_CHANNELS: lsCount = MR_CHANNEL_LAST + 1u; break;
        case LISTSCAN_SRC_RANGE: {
            const VFO_Info_t *v = &gEeprom.VfoInfo[gEeprom.TX_VFO];
            const uint32_t c = v->pRX ? v->pRX->Frequency : v->freq_config_RX.Frequency;
            uint32_t st = v->StepFrequency ? v->StepFrequency : 1250u;
            uint32_t half = 100000u / st;       // +-1 MHz ...
            if (half > 400u) half = 400u;       // ... at most 801 steps
            if (half * st > c) half = c / st;
            lsStep  = st;
            lsStart = c - half * st;
            lsCount = (uint16_t)(2u * half + 1u);
            lsChMod = v->Modulation;
            break;
        }
        default: return;
    }
    if (lsList)
        lsCount = SPECTRUM_ListCount(lsList);
    else if (src == LISTSCAN_SRC_AIRBAND)
        lsCount = (uint16_t)((13667500u - lsStart) / lsStep + 1u);   // to 136.675 (VDL above)
    else if (src == LISTSCAN_SRC_MILAIR)
        lsCount = (uint16_t)((39997500u - lsStart) / lsStep + 1u);
    if (lsCount == 0)
        return;

    if (gCurrentFunction == FUNCTION_POWER_SAVE)
        FUNCTION_Select(FUNCTION_FOREGROUND);
    if (gRxIdleMode) {
        BK4819_Conditional_RX_TurnOn_and_GPIO6_Enable();
        gRxIdleMode = false;
    }
    if (!IS_FREQ_CHANNEL(gEeprom.ScreenChannel)) {
        gEeprom.ScreenChannel = FREQ_CHANNEL;     // VFO mode
        SETTINGS_SaveVfoIndices();
    }
    gSetting_satcom_afc = (src == LISTSCAN_SRC_SAT || src == LISTSCAN_SRC_SATCOM);

    lsSrc   = src;
    lsIdx   = 0;
    lsDisp  = LS_DISP_TICKS - 1;        // show the first channel at once
    lsPrioF  = 0;
    memset(noF, 0, sizeof(noF));
    lsHotGap = 0;
    lsFloor[0] = lsFloor[1] = 0xFFFF;
    memset(hotF, 0, sizeof(hotF));
    memset(skipF, 0, sizeof(skipF));
    gListScanActive = true;
    EnterSweep();
    gRequestDisplayScreen = DISPLAY_MAIN;
    gUpdateDisplay = true;
}

void LISTSCAN_Stop(void)
{
    if (lsSrc == LISTSCAN_SRC_NONE)
        return;
    const bool sweeping = lsState == ST_SWEEP;
    if (sweeping) {
        const uint32_t f = ChanAt(lsIdx, 0);
        if (f) lsF = f;
    }
    gListScanActive = false;
    if (sweeping)
        Tune(lsF);                       // leave the radio on the shown channel
    gListScanSweeping = false;
    lsSrc = LISTSCAN_SRC_NONE;
    gSetting_satcom_afc = 0;
    RADIO_SetupRegisters(true);          // AFC off again, normal squelch
    // keep the frequency (as typing it would)
    SETTINGS_SaveChannel(FREQ_CHANNEL, gEeprom.TX_VFO, &gEeprom.VfoInfo[gEeprom.TX_VFO], 2);
    gUpdateDisplay = true;
}

bool LISTSCAN_Key(uint8_t key, bool pressed, bool held)
{
    if (lsSrc == LISTSCAN_SRC_NONE)
        return false;
    if (!pressed || held)
        return true;                    // consumed
    switch (key) {
        case KEY_EXIT:
            LISTSCAN_Stop();
            break;
        case KEY_UP:
        case KEY_DOWN:
            if (lsState != ST_SWEEP) {  // skip this call / carrier for 30 s
                Skip(lsF, LS_SKIP_LONG);
                lsPrioF = 0;
                lsIdx = (uint16_t)((lsIdx + 1u) % lsCount);
                EnterSweep();
            } else {                    // jump 10 % through the list
                const uint16_t j = (uint16_t)(lsCount / 10u ? lsCount / 10u : 1u);
                lsIdx = (key == KEY_UP) ? (uint16_t)((lsIdx + j) % lsCount)
                                        : (uint16_t)((lsIdx + lsCount - (j % lsCount)) % lsCount);
                lsDisp = LS_DISP_TICKS - 1;
            }
            break;
        case KEY_7:                     // scan speed S1 .. S6
            lsSpeed = (uint8_t)((lsSpeed + 1u) % LS_SPEEDS);
            lsFloor[0] = lsFloor[1] = 0xFFFF;
            break;
        case KEY_SIDE1:
            if (lsState != ST_SWEEP) {  // block this frequency for good
                SPECTRUM_AddUserBlock(lsF);
                lsPrioF = 0;
                lsIdx = (uint16_t)((lsIdx + 1u) % lsCount);
                EnterSweep();
            }
            break;
        default:
            break;
    }
    gUpdateDisplay = true;
    return true;
}

static const char *SrcName(void)
{
    switch (lsSrc) {
        case LISTSCAN_SRC_CIV:     return "CIV";
        case LISTSCAN_SRC_MIL:     return "MIL";
        case LISTSCAN_SRC_CIVMIL:  return "CIV+MIL";
        case LISTSCAN_SRC_SAT:     return "SAT";
        case LISTSCAN_SRC_AIRBAND: return "AIR";
        case LISTSCAN_SRC_MILAIR:  return "MIL AIR";
        case LISTSCAN_SRC_PMR:     return "PMR";
        case LISTSCAN_SRC_UHF:     return "UHF";
        case LISTSCAN_SRC_SATCOM:  return "SATCOM";
        case LISTSCAN_SRC_CHANNELS: return "CH";
        case LISTSCAN_SRC_RANGE:   return "RANGE";
        case LISTSCAN_SRC_NL:      return "NL";
        default:                   return "";
    }
}

void LISTSCAN_Draw(uint8_t line)
{
    char s[24];
    // row 1: list, position and state (RX = a call, ? = waiting for the squelch)
    snprintf(s, sizeof(s), "%s %u/%u%s", SrcName(), (unsigned)lsIdx + 1u, (unsigned)lsCount,
             lsState == ST_LISTEN ? " RX" : lsState == ST_WAIT ? " ?" : "");
    UI_PrintStringSmallNormal(s, 0, 0, line);

    // row 2: progress bar (frame + fill), settle setting and Sql to its right
    {
        uint8_t *p = gFrameBuffer[line + 1];
        const uint8_t w = 90;
        const uint8_t fill = (uint8_t)(1u + (uint32_t)(lsIdx + 1u) * (w - 3u) / lsCount);
        for (uint8_t x = 0; x < w; x++) {
            uint8_t b = (x == 0 || x == w - 1) ? 0x7C : 0x44;   // frame rows 2..6
            if (x > 0 && x < w - 1 && x <= fill)
                b = 0x7C;
            p[x] |= b;
        }
        snprintf(s, sizeof(s), "S%u SQL%u", (unsigned)lsSpeed + 1u, (unsigned)gEeprom.SQUELCH_LEVEL);
        GUI_DisplaySmallest(s, 94, (uint8_t)((line + 1) * 8 + 2), false, true);
    }

    // row 3: channel name (bold when tuned)
    if (lsName) {
        snprintf(s, sizeof(s), "%.18s", lsName);
        if (lsState == ST_SWEEP)
            UI_PrintStringSmallNormal(s, 0, 0, line + 2);
        else
            UI_PrintStringSmallBold(s, 0, 0, line + 2);
    }
}
