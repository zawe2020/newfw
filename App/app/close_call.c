//Close Call
/* Copyright 2026 Robby
 * https://github.com/Robby69400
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

// Dedicated Close Call screen.
//
// The BK4819 "frequency scan" block is a direct RF frequency counter at the
// LNAIN pin (not an RSSI sweep). It reports the actual frequency of a strong
// nearby transmitter (roughly > -40 dBm) with 10 Hz resolution. Close Call
// arms that counter, waits for a capture, then re-tunes to the reported spot
// and verifies it with a real RSSI read before opening the audio. This mirrors
// the Uniden analog "Close Call" behaviour: grab a strong nearby signal and
// hold on it.

#include "close_call.h"
#include "app/spectrum.h"
#include "app/scanhand.h"

#include <string.h>
#include <stdio.h>

#include "driver/am_fix.h"
#include "driver/backlight.h"
#include "driver/bk4819.h"
#include "driver/gpio.h"
#include "driver/keyboard.h"
#include "driver/py25q16.h"
#include "driver/st7565.h"
#include "driver/system.h"
#include "driver/systick.h"
#include "dcs.h"
#include "external/printf/printf.h"
#include "functions.h"
#include "misc.h"
#include "radio.h"
#include "settings.h"
#include "ui/helper.h"
#include "ui/inputbox.h"
#include "ui/main.h"
#include "ui/ui.h"
#include "ui/status.h"
#include "board.h"
#include "helper/battery.h"

// Right-aligned small-bold text helper (the F4HWN tree only ships the
// left/centered variants).
static void CC_PrintSmallBoldRight(const char *pString, uint8_t End)
{
    uint8_t len = (uint8_t)strlen(pString);
    const uint8_t charWidth = 6;
    uint8_t width = (uint8_t)(len * (charWidth + 1));
    uint8_t start = (End > width) ? (uint8_t)(End - width) : 0;
    UI_PrintStringSmallBold(pString, start, End, 0);
}

// Arm the BK4819 frequency-scan integration gate. The F4HWN driver only exposes
// a fixed 0.2 s scan, so write REG_32 directly: <15:14> gate (0=0.2 s, 1=0.4 s,
// 2=0.8 s, 3=1.6 s), <13:1> fixed window, <0> enable.
static void CC_SetFrequencyScanGate(uint8_t gate)
{
    BK4819_WriteRegister(BK4819_REG_32,
        ((uint16_t)(gate & 0x3u) << 14) | (290u << 1) | 1u);
}

// Persisted Close Call settings ride in spare EEPROM bytes so the layout (and
// everyone's existing settings) is untouched. field78 = preset (the old
// field77 threshold byte is retired: the capture threshold is now the shared
// KA52M DynSQL value persisted with the spectrum parameters).

// ============================================================
// Configuration
// ============================================================
#define CC_MIN_LISTEN_MS        500     // minimum hold once locked
#define CC_MAX_LISTEN_MS        120000u // audible carrier: release after 2 min (stuck carrier)
#define CC_UNLOCK_FADE          5       // weak 20 ms slices before releasing
#define CC_RELEASE_DWELL_MS     2500    // hang time: wait (muted) this long for a reply
#define CC_RELEASE_MARGIN       6       // 0.5 dB units below the gate = "gone"
#define CC_TONE_PEEK_MS         100     // detector settle before the first tone poll of a lock
#define CC_THRESH_SAVE_DELAY_MS 1000    // idle time after a UP/DOWN press before
                                        // the threshold is written to flash (was
                                        // written on every press, so holding a
                                        // key down wore the EEPROM)
#define CC_SHOWN_TIMEOUT_MS     5000    // blank the shown freq if no fresh hit for this long
#define CC_MAX_BLOCKED          32      // temporary skip list
#define CC_MAX_DISCOVERY        48      // newest-first discovery history
#define CC_CONSISTENT_HITS      1       // capture count required before locking
#define CC_CONSISTENT_TOL       100     // 100 * 10 Hz = 1 kHz
#define CC_FM_LO                8750000u// 87.5 MHz (10 Hz units)
#define CC_FM_HI                10800000u//108.0 MHz (10 Hz units)
#define CC_SQUELCH_HYST         3       // 0.5 dB (REG_67) units of close/open hysteresis
#define CC_KEY_REPEAT_DELAY     15      // 20 ms ticks before UP/DOWN auto-repeat (300 ms)
#define CC_KEY_REPEAT_INTERVAL  6       // 20 ms ticks between repeats (120 ms)
#define CC_VERIFY_COOLDOWN_MS   40      // pause after a failed verify before retrying
    #define CC_VERIFY_MARGIN        20      // REG_67 LSB (0.5 dB each): candidates
                                                // down to threshold-10 dBm are
                                                // fine-tuned and judged (user request)
                                        // below the user floor before rejecting
#define CC_ARM_SETTLE_MS_FAST   260     // cold window after arming the fast 0.2 s gate
#define CC_ARM_SETTLE_MS_SLOW   460     // cold window after arming the slow 0.4 s gate
#define CC_ARM_SETTLE_MS_MAX    1800    // cold window after arming the longest 1.6 s gate
#define CC_SKIP_QUIET_MS        1500    // suppress a SKIPped freq so a live carrier
                                        // does not immediately re-lock
#define CC_SILENT_RELEASE_MS    2000    // inaudible hold: release and keep scanning

// Capture threshold model (KA52M DynSQL, shared with the spectrum): every
// context gates on its own tracked REG_67 noise baseline plus the shared
// DynSQL offset (UP/DOWN, shown as D<n>; 50 = OFF falls back to the
// DynSQL Off delta).
// There is no absolute dBm gate: weak carriers (e.g. aircraft at -140 dBm)
// open as long as they stand clear of the locally tracked floor, exactly like
// the stock 5.9.w engine. CC_GateRssi() builds the gate from the baseline of
// the current context; a zero gate (baseline not measured yet) is permissive.

// Airband RSSI sweep fallback: the hardware counter is a strong-signal
// detector, so when AIR stays quiet for a while the receiver is stepped
// across the band on the wide AM filter at max gain and anything above the
// tracked noise floor is handed to the normal verify/centre/lock path.
#define CC_AIR_SWEEP_STEP       2500u   // 25 kHz step (10 Hz units). Was 250u =
                                        // 2.5 kHz: 7601 steps, ~25 s per pass
                                        // instead of the intended ~2.5 s (761)
#define CC_AIR_SWEEP_SETTLE_US  3000    // settle after the retune before the RSSI read
                                        // (the spectrum default scan delay is 3.2 ms)
#define CC_AIR_SWEEP_CHUNK      24u     // steps per loop pass (keys stay alive)
#define CC_AIR_SWEEP_QUIET_MS   2000u   // counter silence before a sweep starts
// (The old peak-centring walk is gone: the KA52M scanner locks the measured
// counter word verbatim - see CC_Verify and CC_LockOn.)
#define CC_FAIL_PATH_TOGGLE     2       // consecutive verify fails -> switch LNA path
#define CC_FAIL_AUTOBLOCK       3       // consecutive verify fails -> auto-block
#define CC_CAP_ESCALATE_MS      5000    // 2nd cap of same freq: longer suppression
#define CC_CAP_FINAL_MS         15000   // 3rd cap of same freq: longest suppression
#define CC_CAP_AUTOBLOCK        4       // 4th cap of same freq -> auto-block
#define CC_DEFER_FRESH_MS       1500    // strongest-first candidate stays fresh
#define CC_DEFER_MARGIN         12      // 6 dBm advantage needed to defer a weaker hit
#define CC_FAIL_LEDGER_N        6       // per-freq verify-fail ledger entries
#define CC_FAIL_LEDGER_MS       10000   // ledger entry lifetime (ms)
#define CC_SKIP_ESCALATE_MS     5000    // 2nd consecutive SKIP of same freq
#define CC_SKIP_FINAL_MS        15000   // 3rd+ consecutive SKIP of same freq
// Dual-span presets (VHF+UHF, ALL): the receiver has ONE counter on ONE LNA
// path at a time, so "both at once" means alternating as fast as the counter
// allows: one integration gate per path (+ the cold window and ~60 ms to read
// the fresh capture), i.e. a full VHF+UHF cycle every ~0.85 s (was 3 s each).
#define CC_PATH_DWELL_UHF_MS    320     // 0.2 s gate, 260 ms cold window
#define CC_PATH_DWELL_VHF_MS    520     // 0.4 s gate, 460 ms cold window

// ============================================================
// Tone history (Uniden-style): record sustained, tone-qualified hits
// ============================================================
// Close Call qualifies a hit only if the signal stays present for at least this
// long, so the log holds real "someone was talking" catches, not noise/spurs.
#define CC_LOG_TIME_MS          3000    // signal must be continuously present this long
#define CC_LOG_MAX              100     // ring buffer, newest first (bounded flash)
#define CC_LOG_FLASH_ADDR       0x00E000u // free 4 KiB sector above the settings block
#define CC_LOG_HDR_ADDR         0x00F000u // separate free 4 KiB sector: header journal
#define CC_LOG_HDR_REC          8         // bytes per appended header record
#define CC_LOG_HDR_MAX          (0x1000u / CC_LOG_HDR_REC)
#define CC_LOG_FLASH_MAGIC      0x314C4343u // "CCL1"
#define CC_LOG_TONE_NONE        0
#define CC_LOG_TONE_CTCSS       1
#define CC_LOG_TONE_DCS         2

// One stored entry. Kept tiny (16 B) so 100 entries fit in one 1600-byte block.
typedef struct __attribute__((packed)) {
    uint32_t freq;      // caught RX frequency (10 Hz units)
    uint32_t talkback;  // repeater input / talk-back frequency (10 Hz units)
    uint16_t rssi;      // REG_67 units at capture
    uint8_t  toneType;  // CC_LOG_TONE_*
    uint8_t  toneCode;  // CTCSS index (1..50) or DCS index (0..103)
    uint8_t  shiftDir;  // 0 none, 1 plus, 2 minus
    uint8_t  reserved;  // pad to 16 B
} cc_log_entry_t;

// Repeater input offset applied to derive the talk-back frequency (Uniden-style
// standard band splits). Values are 10 Hz units; 0 = no split for that band.
typedef struct {
    uint32_t lo;        // inclusive lower bound (10 Hz units)
    uint32_t hi;        // inclusive upper bound (10 Hz units)
    uint32_t offset;    // split magnitude
    uint8_t  dir;       // 1 = +offset, 2 = -offset
} cc_repeater_shift_t;

static const cc_repeater_shift_t ccRepeaterShifts[] = {
    {  2800000u,  2970000u,  100000u, 2 },  // 10 m:   -1.0 MHz
    {  5000000u,  5400000u,  100000u, 2 },  // 6 m:    -1.0 MHz
    { 14400000u, 14800000u,   60000u, 2 },  // 2 m:    -600 kHz
    { 22200000u, 22500000u,  160000u, 2 },  // 1.25 m: -1.6 MHz
    { 43000000u, 45000000u,  500000u, 2 },  // 70 cm:  -5.0 MHz
};
#define CC_REPEATER_SHIFT_COUNT (sizeof(ccRepeaterShifts) / sizeof(ccRepeaterShifts[0]))

// Preset frequency ranges, in 10 Hz units. Sentinel frequencies select the
// front-end LNA path (VHF < 28 MHz, UHF otherwise). Presets whose name is
// marked "spans both" alternate the LNA path on each sweep.
enum {
    CC_PRESET_AIR = 0,
    CC_PRESET_VHF,
    CC_PRESET_2M,
    CC_PRESET_MARINE,
    CC_PRESET_MILAIR,
    CC_PRESET_UHF,
    CC_PRESET_SATCOM,
    CC_PRESET_VUHF,
    CC_PRESET_ALL,
    CC_PRESET_10M,
    CC_PRESET_6M,
    CC_PRESET_COUNT
};

typedef struct {
    uint32_t start;
    uint32_t stop;
    uint32_t start2;    // optional second sub-range (0 = unused)
    uint32_t stop2;
    const char *name;
} cc_preset_t;

static const cc_preset_t ccPresets[CC_PRESET_COUNT] = {
    { 11800000u, 13700000u, 0u,         0u,         "AIR"     },   // 118-137 MHz civil air
    { 13700000u, 17400000u, 0u,         0u,         "VHF"     },   // 137-174 MHz VHF
    { 14400000u, 14800000u, 0u,         0u,         "2M"      },   // 144-148 MHz 2m amateur
    { 15600000u, 16300000u, 0u,         0u,         "MARINE"  },   // 156-163 MHz maritime VHF
    { 22500000u, 40000000u, 0u,         0u,         "MIL-AIR" },   // 225-400 MHz military air (UHF)
    { 40000000u, 47000000u, 0u,         0u,         "UHF"     },   // 400-470 MHz UHF
    { 24000000u, 27000000u, 0u,         0u,         "SATCOM"  },   // 240-270 MHz SATCOM
    { 11800000u, 17400000u, 40000000u,  47000000u,  "VHF+UHF" },   // 118-174 and 400-470 MHz
    { 11800000u, 47000000u, 0u,         0u,         "ALL"     },   // 118-470 MHz, alternates VHF/UHF
    { 28000000u, 29700000u, 0u,         0u,         "10M"     },   // 28.0-29.7 MHz 10m amateur
    { 50000000u, 54000000u, 0u,         0u,         "6M"      },   // 50-54 MHz 6m amateur
};

// Presets that span the VHF/UHF LNA split and therefore alternate the front-end
// path each sweep.
static bool CC_PresetSpansBoth(uint8_t p)
{
    return (p == CC_PRESET_VUHF || p == CC_PRESET_ALL);
}

// True when a captured frequency is inside a preset's range(s). VHF+UHF has two
// disjoint sub-ranges so the gap between them is never scanned or accepted.
static bool CC_PresetInRange(uint8_t p, uint32_t f)
{
    if (f >= ccPresets[p].start && f <= ccPresets[p].stop) return true;
    if (ccPresets[p].start2 != 0u && f >= ccPresets[p].start2 && f <= ccPresets[p].stop2) return true;
    return false;
}

// Counter integration gate per preset. The BK4819 frequency counter is a
// strong-signal detector, so faint bands need a longer gate to accumulate enough
// energy to be counted. Airband AM carriers are the weakest and most marginal,
// so AIR uses the longest 1.6 s gate; SATCOM uses 0.4 s. VHF/UHF and the wide
// presets keep the fast 0.2 s gate.
static uint8_t CC_PresetSlowGate(uint8_t p)
{
    if (p == CC_PRESET_AIR) return 3u;                              // 1.6 s
    if (p == CC_PRESET_SATCOM) return 1u;                           // 0.4 s
    return 0u;                                                      // 0.2 s
}

// Front-end LNA path sentinels. Frequencies are in 10 Hz units, matching the
// BK4819 driver and spectrum code. The driver switches to the UHF LNA at
// 28000000 (280 MHz in 10 Hz units); below that it selects the VHF LNA.
// (Mirrors spectrum.c which uses 10000000 for VHF and 40000000 for UHF.)
#define CC_SENTINEL_VHF         10000000u   // 100 MHz -> below 280 MHz -> VHF LNA
#define CC_SENTINEL_UHF         40000000u   // 400 MHz -> at/above 280 MHz -> UHF LNA

// ============================================================
// State
// ============================================================
static uint8_t  ccPreset      = CC_PRESET_ALL;  // default: everything 118-470 MHz
static bool     ccRunning     = false;
static bool     ccFirstUHF    = false;  // when a preset spans both paths

static uint32_t ccFoundFreq   = 0;      // currently held frequency
static uint32_t ccKnownGood   = 0;      // last verified frequency
static uint16_t ccRssi        = 0;
static bool     ccLocked      = false;
static uint32_t ccLockMs      = 0;      // how long we have been holding
static uint8_t  ccWeakSlices  = 0;

static uint32_t ccBlocked[CC_MAX_BLOCKED];
static uint8_t  ccBlockedCount = 0;

static uint32_t ccDiscovery[CC_MAX_DISCOVERY];
static uint16_t ccDiscoveryRssi[CC_MAX_DISCOVERY];  // REG_67 units at capture
static uint8_t  ccDiscoveryCount = 0;
static uint8_t  ccDiscoveryView  = 0;   // 0 = live, else 1..count

static uint8_t  ccLastHitCount = 0;
static uint32_t ccLastHitFreq  = 0;
static uint32_t ccSeenFreq     = 0;     // last freq detected by the counter but
                                        // NOT strong enough to tune/listen to
static uint16_t ccGoneMs       = 0;     // sustained signal-absent time while locked
static uint16_t ccAgeMs        = 0;     // time since the last counter hit / lock;
                                        // the shown frequency is blanked once stale
static uint16_t ccThrHintMs    = 0;     // transient "DSQL: n" overlay timer
static const char *ccHintMsg   = 0;     // transient message shown on row 6 (SKIP/BLOCK)
static uint16_t ccHintMs       = 0;     // transient message timer
static uint16_t ccSilentMs     = 0;
static uint16_t ccRssiAvg      = 0;     // smoothed level while holding
// "Stuck after the transmission" guard (as in the spectrum scans): track the
// lock's highest/lowest smoothed level; once it dropped >= 6 dB below what
// was heard and then sits at that low level (+-3 dB) for 6 s, release - the
// remaining "carrier" is noise that happens to pass the gate/noise meter.
#define CC_TAIL_SPREAD   12u    // 6 dB
#define CC_TAIL_BAND      6u    // 3 dB
#define CC_TAIL_MS     6000u
static uint16_t ccTailMin = 0, ccTailMax = 0;
static uint16_t ccTailMs  = 0;
// No-audio timer: counts while the speaker is closed for ANY reason (signal
// gone or present-but-inaudible) and resets only on audio. A level hovering
// around the gate flipped between "gone" and "silent", each flip resetting
// the other's timer, so neither release ever completed (10-15 s holds).
#define CC_MUTE_RELEASE_MS 3000u
static uint16_t ccMuteMs  = 0;

// DMR / TDMA digital detector: a TDMA transmitter keys its carrier in 30 ms
// bursts (60 ms frame), so the level read every 20 ms jumps up and down
// ~2 of every 3 samples; analog voice FM has a steady level. Counted over
// the first 25 samples (0.5 s) of an FM lock.
#define CC_DIG_WINDOW   25
#define CC_DIG_SWING    12      // 6 dB jump between two 20 ms samples
#define CC_DIG_MIN      8       // >= 8 jumps in the window = TDMA digital
static uint16_t ccDigPrev  = 0;
static uint8_t  ccDigN     = 0;
static uint8_t  ccDigSwing = 0;
static uint32_t ccDigFreq  = 0;
static uint8_t  ccDigStreak = 0;
static bool     ccPeakBusy     = false; // peak search running (UI: TUNE)
static uint16_t ccSpotRssi     = 0;     // level at the counted (spotted) frequency
static uint16_t ccPeakRssi     = 0;     // level of the better channel FIND PEAK moved to (0 = no move)
static uint32_t ccPeakProbeF   = 0;     // channel being measured right now
static char     ccPeakHint[16];         // "PEAK +40.0k" after a move
static bool     ccFmQuiet      = false; // FM noise meter says "carrier"
static uint8_t  ccFmNoise      = 0;     // last REG_65 ex-noise read (shown as N..)
static bool     ccAudioOn      = false; // soft-squelch speaker state
// Steady-carrier detector while holding: a voice carrier's level moves with
// the modulation every few ms; a birdie / data / interference carrier
// (heard as a tone or plain hiss) stays flat. Flat for CC_STEADY_MS -> block
// (session) and move on.
#define CC_STEADY_MS      2500u
#define CC_STEADY_SPREAD  3       // 1.5 dB in REG_67 units
static uint16_t ccSteadyMin    = 0xFFFF;
static uint16_t ccSteadyMax    = 0;
static uint16_t ccSteadyMs     = 0;     // sustained inaudible time while locked
static uint16_t ccLiveRssi     = 0;     // raw REG_67 sample for the live dBm row
static uint16_t ccAirFloor    = 0;      // airband AM noise floor (REG_67 at max gain);
                                        // 0 = not measured yet (gate permissive)
static uint16_t ccFmFloor     = 0;      // FM/other noise floor (REG_67 at normal AGC);
                                        // 0 = not measured yet (gate permissive)
static uint16_t ccCooldownMs   = 0;     // pause after a failed verify (anti-retry-storm)
static uint16_t ccArmSettleMs  = 0;
// Counter watchdog: no result at all for this long while scanning (e.g. the
// counter hung after a strong transmitter right next to the radio) -> full
// re-arm, so Close Call recovers without a power cycle.
#define CC_NO_RESULT_REARM_MS 5000u
static uint16_t ccNoResultMs   = 0;     // block counter reads until the gate has re-integrated
static uint32_t ccSkipFreq     = 0;     // last SKIPped frequency
static uint16_t ccSkipMs       = 0;     // SKIP suppression timer (lets scanning move on)
static uint16_t ccPathDwellMs  = 0;     // time on the current LNA path while scanning
static uint32_t ccCapFreq      = 0;     // last hard-cap/silence-released frequency
static uint8_t  ccCapStreak    = 0;     // consecutive caps of that frequency
static uint8_t  ccStaleFires   = 0;     // consecutive stale-latch watchdog fires
static uint8_t  ccSkipStreak   = 0;     // consecutive SKIPs of the same frequency
static uint8_t  ccStaleMatchStreak = 0; // consecutive reads matching the stale latch
static struct {
    uint32_t freq;                       // verify-failed frequency (10 Hz units)
    uint8_t  count;                      // fails on that frequency
    uint16_t ms;                         // entry lifetime (0 = dead)
} ccFailLedger[CC_FAIL_LEDGER_N];
static uint32_t ccDefFreq      = 0;     // strongest-first deferred candidate
static uint16_t ccDefRssi      = 0;     // its measured RSSI
static uint16_t ccDefMs        = 0;     // freshness timer

// The hardware counter latches its last completed capture in REG_0D/0E and has
// no "consumed" flag, so right after (re)arming the counter (and on first open,
// when the registers still hold power-on garbage or the previous session's
// capture) BK4819_GetFrequencyScanResult() keeps returning that OLD value
// forever. Re-reading it every loop either freezes the display on a dead
// "frequency" (it may even pass the threshold and lock) or keeps failing the
// threshold with the cooldown re-reading the same latch - the user sees the
// scan as completely stuck until a SKIP re-arms the counter.
// Snapshot the stale value at (re)arm time and ignore any read that matches it;
// once a different (fresh) capture shows up the block lifts automatically.
static uint32_t ccStaleLatchFreq  = 0;  // REG_0D/0E value latched before re-arm
static bool     ccStaleLatchValid = false;
static uint16_t ccStaleLatchAge   = 0;  // loop iterations spent ignoring it
#define CC_STALE_LATCH_REARM   100      // ~2 s of 20 ms loop ticks: re-capture

// Stay-on-screen hold: a verified signal is programmed into the RX VFO (RAM)
// and the full normal-receive chain (modulation/AM profile/AGC/gain - the same
// mechanics the MAIN screen uses) is opened right here on the CC screen. The
// loop never exits for a lock; scanning resumes via CC_Release()/CC_ArmScan()
// once the carrier is sustainedly gone. Flash is only written once, on exit,
// so a power loss mid-hold simply loses the tune.
static bool ccTuned = false;    // a verified signal was programmed into the VFO

// Backlight dim: 4 levels cycled with the F key, plus a two-stage auto-dim
// (full -> half after CC_DIM1_MS idle, half -> off after another CC_DIM2_MS).
// Level 3 keeps the screen bright all the time and never auto-dims.
#define CC_HALF_BRIGHTNESS  5           // index into value[11]; value[5] = 48
#define CC_DIM1_MS          30000u      // full -> half after 30 s idle
#define CC_DIM2_MS          30000u      // half -> off after another 30 s idle
static uint8_t  ccDimLevel = 0;         // 0 = full, 1 = half, 2 = off, 3 = always-on
static uint32_t ccDimMs    = 0;         // idle accumulator

// Band picker (opened with MENU): a full-screen scrollable list of bands.
static bool     ccMenuOpen = false;
static uint8_t  ccMenuSel  = 0;         // highlighted band index
#define CC_MENU_VISIBLE     6           // content rows 1..6 below the title (fb rows 0..6)

// Tone history (Uniden-style hit log): a flash-backed circular ring of
// qualified hits. Entries live ONLY in flash (RAM is nearly full); adding a hit
// writes just the 8-byte header and one 16-byte slot, so no large buffer is
// needed. ccLogHead is the slot holding the newest entry.
static uint8_t  ccLogCount   = 0;       // valid entries (0..CC_LOG_MAX)
static uint8_t  ccLogHead    = 0;       // flash slot of the newest entry
static bool     ccLogView    = false;   // true while the history list is on screen
static uint8_t  ccLogSel     = 0;       // highlighted entry (0 = newest)
static uint16_t ccLogHdrNext = 0;       // next free slot in the header journal

// Qualifying timer for the current lock: a hit is logged only once the signal
// has been continuously present for CC_LOG_TIME_MS.
static uint16_t ccQualifyMs  = 0;
static bool     ccLogged     = false;   // this lock already produced a log entry

// Tone detected on the current lock (filled by the CTCSS/DCS scan).
static uint8_t  ccToneType   = CC_LOG_TONE_NONE;
static uint8_t  ccToneCode   = 0;
static uint16_t ccTonePeekMs = 0;       // remaining settle before reading the tone
// Tone squelch: once the lock's CTCSS/DCS is identified, audio only plays
// while that same tone is still measured (CC_TONE_HOLD_MS bridges gaps in
// the chip's tone meter). Other users on the frequency without that tone,
// noise and digital stay muted.
#define CC_TONE_HOLD_MS 1000
static uint32_t ccToneLastMs = 0;       // ccLockMs when the tone was last seen
static bool     ccToneSql = false;      // key 0: tone squelch on/off (default off)

// Deferred threshold persistence: the live threshold change is applied at once
// (squelch + display), but the flash write is postponed until the user stops
// pressing, so holding UP/DOWN does not rewrite the EEPROM every 120 ms.
static uint16_t ccThrSaveMs  = 0;       // >0 = waiting this long before writing
static bool     ccThrDirty   = false;   // an unpersisted threshold change is pending

// ============================================================
// Helpers
// ============================================================
static bool CC_IsAirband(void);
static void CC_Render(void);
static void CC_FormatFreq(char *buf, size_t len, uint32_t f);
static void CC_SquelchFromConfig(void);
static void CC_ApplyDim(void);

// ============================================================
// Shared KA52M DynSQL capture threshold
// ============================================================
// Close Call owns the DynSQL value (the spectrum engine has its own trigger
// model), persisted in its own 8-byte flash record so UP/DOWN adjustments
// survive a power cycle.
#define CC_PARAMS_ADDR  0x00A160u   // free record right after the settings block
#define CC_PARAMS_MAGIC 0x32444443u // "CDD2": min-dBm record (CDD1 held D offsets)

// Minimum signal level (dBm) a capture must reach - replaces the old KA52M
// "D" offset above the noise floor. Three values, one per context:
//   ccMinDbm     Close Call      (raw REG_67 dBm, as shown on the CC screen)
//   specMinDbm   spectrum band / airband / PMR / range scans
//   specMinDbmCh spectrum channel scan
// The spectrum values are compared on the spectrum's own (band-corrected)
// dBm scale, so the number on screen always means the same as the setting.
// A floor margin (3 dB above the tracked noise floor) stays underneath, so a
// very low setting cannot make the radio open on plain noise.
#define MIN_DBM_LO      (-135)
#define MIN_DBM_HI      (-40)
#define MIN_FLOOR_MARGIN 6          // 3 dB in REG_67 units
static int16_t ccMinDbm     = -110;
static int16_t specMinDbm   = -115;
static int16_t specMinDbmCh = -115;
// Airband: its own value (the airband noise and the user's taste differ from
// UHF/PMR). Not stored yet (older record) = start from specMinDbm, i.e. the
// airband behaves exactly as before until it is adjusted there.
static int16_t specMinDbmAir = -115;

static int16_t MinDbmStep(int16_t v, int8_t dir)
{
    v = (int16_t)(v + dir);
    if (v < MIN_DBM_LO) v = MIN_DBM_LO;
    if (v > MIN_DBM_HI) v = MIN_DBM_HI;
    return v;
}

int16_t SPECTRUM_GetMinDbm(uint8_t ctx)
{
    return (ctx == SPEC_CTX_CHANNELS) ? specMinDbmCh :
           (ctx == SPEC_CTX_AIR)      ? specMinDbmAir : specMinDbm;
}

void SPECTRUM_AdjustMinDbm(uint8_t ctx, int8_t dir)
{
    if (ctx == SPEC_CTX_CHANNELS)  specMinDbmCh  = MinDbmStep(specMinDbmCh, dir);
    else if (ctx == SPEC_CTX_AIR)  specMinDbmAir = MinDbmStep(specMinDbmAir, dir);
    else                           specMinDbm    = MinDbmStep(specMinDbm, dir);
}

// Gate in raw REG_67 units: the minimum level converted with the caller's dBm
// correction (raw = (dBm - corr + 160) * 2), never below floor + 3 dB.
uint16_t SPECTRUM_GateRaw(int16_t minDbm, int16_t corr_dB, uint16_t floor)
{
    int32_t raw = ((int32_t)minDbm - corr_dB + 160) * 2;
    if (floor != 0 && raw < (int32_t)floor + MIN_FLOOR_MARGIN)
        raw = (int32_t)floor + MIN_FLOOR_MARGIN;
    if (raw < 0)   raw = 0;
    if (raw > 511) raw = 511;
    return (uint16_t)raw;
}

void SPECTRUM_SaveParams(void)
{
    uint8_t rec[16];
    memset(rec, 0xFF, sizeof(rec));
    rec[0] = (uint8_t)(CC_PARAMS_MAGIC & 0xFF);
    rec[1] = (uint8_t)((CC_PARAMS_MAGIC >> 8) & 0xFF);
    rec[2] = (uint8_t)((CC_PARAMS_MAGIC >> 16) & 0xFF);
    rec[3] = (uint8_t)((CC_PARAMS_MAGIC >> 24) & 0xFF);
    rec[4] = (uint8_t)(-ccMinDbm);       // stored as positive 40..135
    rec[5] = (uint8_t)(-specMinDbm);
    rec[6] = (uint8_t)(-specMinDbmCh);
    rec[7] = (uint8_t)(ccPreset + 1);   // 0 / 0xFF = never saved
    rec[8] = (uint8_t)(-specMinDbmAir); // 0xFF (older record) = not stored
    PY25Q16_WriteBuffer(CC_PARAMS_ADDR, rec, sizeof(rec), false);
}

void SPECTRUM_LoadParams(void)
{
    uint8_t rec[16];
    PY25Q16_ReadBuffer(CC_PARAMS_ADDR, rec, sizeof(rec));
    const uint32_t magic = (uint32_t)rec[0] | ((uint32_t)rec[1] << 8) |
                           ((uint32_t)rec[2] << 16) | ((uint32_t)rec[3] << 24);
    if (magic == CC_PARAMS_MAGIC) {
        if (rec[4] >= 40 && rec[4] <= 135) ccMinDbm     = -(int16_t)rec[4];
        if (rec[5] >= 40 && rec[5] <= 135) specMinDbm   = -(int16_t)rec[5];
        if (rec[6] >= 40 && rec[6] <= 135) specMinDbmCh = -(int16_t)rec[6];
        specMinDbmAir = (rec[8] >= 40 && rec[8] <= 135) ? -(int16_t)rec[8]
                                                        : specMinDbm;
        if (rec[7] >= 1 && rec[7] <= CC_PRESET_COUNT)
            ccPreset = (uint8_t)(rec[7] - 1);
    }
}

// Capture gate for the current context (raw REG_67 units): the radio's own
// squelch level (menu Sql, UP/DOWN here) - its calibration open RSSI for the
// band in use (VHF / UHF table: airband, marine, PMR, SATCOM ...), as the
// main screen opens on it - never closer than 3 dB to the tracked noise
// floor. (Was a separate minimum dBm.) The airband reads at full gain, as
// the AM main screen on weak signals; FM at the AGC top entry, as the
// calibration.
static int16_t CC_SqlDbm(bool air)
{
    uint32_t f = air ? 12500000u : (ccLocked ? ccFoundFreq : ccKnownGood);
    if (f == 0)
        f = ccPresets[ccPreset].start;
    return (int16_t)(RADIO_SqlThreshold(f, 0, air) / 2u) - 160;
}

static uint16_t CC_GateRssi(bool air)
{
    const uint16_t floor = air ? ccAirFloor : ccFmFloor;
    return SPECTRUM_GateRaw(CC_SqlDbm(air), 0, floor);
}

static void CC_LoadPersisted(void)
{
    // The band preset is persisted in the CC/DynSQL flash record (rec[7]),
    // read by SPECTRUM_LoadParams below. (It used to live in a RAM-only
    // gEeprom field that was never written to flash, so every reboot fell
    // back to index 0 = AIR.)
    // The capture threshold is the Close Call-owned KA52M DynSQL value,
    // persisted in its own flash record (UP/DOWN adjusts it here).
    SPECTRUM_LoadParams();
}

static void CC_SavePersisted(void)
{
    // persisted by SPECTRUM_SaveParams() (rec[7]), called right after
}

static bool CC_IsBlocked(uint32_t f)
{
    // spectrum SIDE1 blocks (flash) + known internal spurs (120.000 MHz)
    if (SPECTRUM_IsPermanentlyBlocked(f)) return true;
    // 421.000-421.999 MHz: only noise / interference here (user request)
    if (f >= 42100000u && f < 42200000u) return true;
    for (uint8_t i = 0; i < ccBlockedCount; i++) {
        int32_t d = (int32_t)ccBlocked[i] - (int32_t)f;
        if (d < 0) d = -d;
        if (d <= CC_CONSISTENT_TOL) return true;    // tolerant: counter jitters
    }
    return false;
}

static void CC_Block(uint32_t f)
{
    if (CC_IsBlocked(f)) return;
    if (ccBlockedCount < CC_MAX_BLOCKED) {
        ccBlocked[ccBlockedCount++] = f;
    } else {
        // Shift out the oldest entry to keep accepting new blocks.
        memmove(&ccBlocked[0], &ccBlocked[1], (CC_MAX_BLOCKED - 1) * sizeof(ccBlocked[0]));
        ccBlocked[CC_MAX_BLOCKED - 1] = f;
    }
}

static void CC_Discover(uint32_t f, uint16_t rssi)
{
    // Newest first, no duplicates. The capture RSSI (REG_67 units) is stored
    // alongside so the screen can show how strong the signal was.
    //
    // Deduped on CC_CONSISTENT_TOL rather than an exact match: since centring
    // was added, every capture of a given channel lands within a couple of
    // hundred Hz of the true carrier, so exact comparison filled the list with
    // near-copies of the same repeater instead of merging them.
    for (uint8_t i = 0; i < ccDiscoveryCount; i++) {
        const int32_t d = (int32_t)ccDiscovery[i] - (int32_t)f;
        if ((d < 0 ? -d : d) <= CC_CONSISTENT_TOL) {
            // Move to front and refresh the RSSI.
            for (uint8_t j = i; j > 0; j--) {
                ccDiscovery[j]     = ccDiscovery[j - 1];
                ccDiscoveryRssi[j] = ccDiscoveryRssi[j - 1];
            }
            ccDiscovery[0]     = f;
            ccDiscoveryRssi[0] = rssi;
            ccDiscoveryView    = 0;
            return;
        }
    }
    if (ccDiscoveryCount < CC_MAX_DISCOVERY) ccDiscoveryCount++;
    for (uint8_t j = ccDiscoveryCount - 1; j > 0; j--) {
        ccDiscovery[j]     = ccDiscovery[j - 1];
        ccDiscoveryRssi[j] = ccDiscoveryRssi[j - 1];
    }
    ccDiscovery[0]     = f;
    ccDiscoveryRssi[0] = rssi;
    ccDiscoveryView    = 0;
}

static bool CC_IsFmBroadcast(uint32_t f)
{
    return (f >= CC_FM_LO && f <= CC_FM_HI);
}

// ============================================================
// Tone history: repeater offset, persistence, tone scan
// ============================================================

// Derive the talk-back (repeater input) frequency from the caught RX frequency
// using standard band splits, exactly like a Uniden scanner's automatic offset.
// Sets *pDir to the shift direction used (0 = none).
static uint32_t CC_TalkbackFreq(uint32_t f, uint8_t *pDir)
{
    for (uint8_t i = 0; i < CC_REPEATER_SHIFT_COUNT; i++) {
        const cc_repeater_shift_t *s = &ccRepeaterShifts[i];
        if (f >= s->lo && f <= s->hi) {
            if (pDir) *pDir = s->dir;
            return (s->dir == 1) ? (f + s->offset) : (f - s->offset);
        }
    }
    if (pDir) *pDir = 0;
    return f;
}

// Append the 8-byte ring header (magic, count, head) to the journal. The header
// lives in its own sector so appending never erases the entry sector; the sector
// is only erased once the journal is full, which is far rarer than a hit.
static void CC_LogWriteHeader(void)
{
    uint8_t hdr[8];
    hdr[0] = (uint8_t)(CC_LOG_FLASH_MAGIC & 0xFF);
    hdr[1] = (uint8_t)((CC_LOG_FLASH_MAGIC >> 8) & 0xFF);
    hdr[2] = (uint8_t)((CC_LOG_FLASH_MAGIC >> 16) & 0xFF);
    hdr[3] = (uint8_t)((CC_LOG_FLASH_MAGIC >> 24) & 0xFF);
    hdr[4] = ccLogCount;
    hdr[5] = ccLogHead;
    hdr[6] = 0;
    hdr[7] = 0;
    if (ccLogHdrNext >= CC_LOG_HDR_MAX) {
        PY25Q16_SectorErase(CC_LOG_HDR_ADDR);
        ccLogHdrNext = 0;
    }
    PY25Q16_WriteBuffer(CC_LOG_HDR_ADDR + (uint32_t)ccLogHdrNext * CC_LOG_HDR_REC,
                        hdr, sizeof(hdr), false);
    ccLogHdrNext++;
}

// Scan the header journal for the newest valid record. A blank or torn record
// (magic mismatch) ends the scan; the last valid record wins.
static void CC_LogLoad(void)
{
    ccLogCount   = 0;
    ccLogHead    = 0;
    ccLogHdrNext = 0;
    for (uint16_t i = 0; i < CC_LOG_HDR_MAX; i++) {
        uint8_t hdr[8];
        PY25Q16_ReadBuffer(CC_LOG_HDR_ADDR + (uint32_t)i * CC_LOG_HDR_REC,
                           hdr, sizeof(hdr));
        uint32_t magic = (uint32_t)hdr[0] | ((uint32_t)hdr[1] << 8) |
                         ((uint32_t)hdr[2] << 16) | ((uint32_t)hdr[3] << 24);
        if (magic != CC_LOG_FLASH_MAGIC) break;
        uint8_t count = hdr[4];
        if (count > CC_LOG_MAX) count = CC_LOG_MAX;
        ccLogCount   = count;
        ccLogHead    = (count > 0) ? (uint8_t)(hdr[5] % CC_LOG_MAX) : 0;
        ccLogHdrNext = (uint16_t)(i + 1);
    }
}

// Read the idx-th entry (0 = newest) from flash into *e.
static void CC_LogRead(uint8_t idx, cc_log_entry_t *e)
{
    if (idx >= ccLogCount) { memset(e, 0, sizeof(*e)); return; }
    uint8_t slot = (uint8_t)((ccLogHead + CC_LOG_MAX - idx) % CC_LOG_MAX);
    PY25Q16_ReadBuffer(CC_LOG_FLASH_ADDR + 8 + (uint32_t)slot * sizeof(cc_log_entry_t),
                       e, sizeof(*e));
}

// Add a new entry as the newest hit. Only one slot and the header are written;
// the sector is erased first (a real qualified hit is rare, so this is bounded).
static void CC_LogAdd(uint32_t freq, uint16_t rssi, uint8_t toneType, uint8_t toneCode)
{
    cc_log_entry_t e;
    e.freq     = freq;
    e.talkback = CC_TalkbackFreq(freq, &e.shiftDir);
    e.rssi     = rssi;
    e.toneType = toneType;
    e.toneCode = toneCode;
    e.reserved = 0;

    uint8_t slot;
    if (ccLogCount == 0) {
        // Very first entry: start the ring at slot 0.
        slot = 0;
        ccLogCount = 1;
        PY25Q16_SectorErase(CC_LOG_FLASH_ADDR);
    } else if (ccLogCount < CC_LOG_MAX) {
        slot = ccLogCount;      // append
        ccLogCount++;
    } else {
        slot = (uint8_t)((ccLogHead + 1) % CC_LOG_MAX); // wrap: overwrite oldest
    }
    ccLogHead = slot;

    PY25Q16_WriteBuffer(CC_LOG_FLASH_ADDR + 8 + (uint32_t)slot * sizeof(cc_log_entry_t),
                        &e, sizeof(e), false);
    CC_LogWriteHeader();

    ccLogSel  = 0;
    ccLogView = false;
}

// Format the tone field into a small string ("88.5" or "D023N"); empty if none.
static void CC_ToneText(char *buf, size_t len, uint8_t toneType, uint8_t toneCode)
{
    if (toneType == CC_LOG_TONE_CTCSS && toneCode != 0xFF && toneCode < 50) {
        snprintf(buf, len, "%u.%u", CTCSS_Options[toneCode] / 10, CTCSS_Options[toneCode] % 10);
    } else if (toneType == CC_LOG_TONE_DCS && toneCode != 0xFF && toneCode < 104) {
        snprintf(buf, len, "D%03oN", DCS_Options[toneCode]);
    } else {
        buf[0] = '\0';
    }
}

// Poll the CTCSS/DCS detector once. Called repeatedly while locked; the first
// non-zero result is remembered for the log entry.
// Is the identified tone (still) on the carrier? Re-reads the tone meter.
static void CC_ToneTrack(void)
{
    uint32_t cdcssFreq = 0;
    uint16_t ctcssFreq = 0;
    const BK4819_CssScanResult_t r = BK4819_GetCxCSSScanResult(&cdcssFreq, &ctcssFreq);
    bool same = false;
    if (r == BK4819_CSS_RESULT_CTCSS && ccToneType == CC_LOG_TONE_CTCSS)
        same = (DCS_GetCtcssCode(ctcssFreq) == ccToneCode);
    else if (r == BK4819_CSS_RESULT_CDCSS && ccToneType == CC_LOG_TONE_DCS)
        same = (DCS_GetCdcssCode(cdcssFreq) == ccToneCode);
    if (same) ccToneLastMs = ccLockMs;
}

// Tone squelch verdict: no tone identified = open; else the tone must have
// been measured within the last CC_TONE_HOLD_MS.
static bool CC_ToneOk(void)
{
    if (!ccToneSql || ccToneType == CC_LOG_TONE_NONE) return true;
    return (ccLockMs - ccToneLastMs) <= CC_TONE_HOLD_MS;
}

static void CC_TonePoll(void)
{
    if (CC_IsAirband()) return;
    if (ccToneType != CC_LOG_TONE_NONE) { CC_ToneTrack(); return; }

    uint32_t cdcssFreq = 0;
    uint16_t ctcssFreq = 0;
    BK4819_CssScanResult_t r = BK4819_GetCxCSSScanResult(&cdcssFreq, &ctcssFreq);
    if (r == BK4819_CSS_RESULT_CTCSS) {
        uint8_t code = DCS_GetCtcssCode(ctcssFreq);
        if (code != 0xFF && code < 50) {
            ccToneType = CC_LOG_TONE_CTCSS;
            ccToneCode = code;
            ccToneLastMs = ccLockMs;
        }
    } else if (r == BK4819_CSS_RESULT_CDCSS) {
        uint8_t code = DCS_GetCdcssCode(cdcssFreq);
        if (code != 0xFF) {
            ccToneType = CC_LOG_TONE_DCS;
            ccToneCode = code;
            ccToneLastMs = ccLockMs;
        }
    }
}

// Select the front-end LNA path for the current sweep. Frequencies are in
// 10 Hz units; the driver selects the UHF LNA at/above 28000000 (280 MHz) and
// the VHF LNA below that.
static void CC_SelectPath(bool uhf)
{
    BK4819_PickRXFilterPathBasedOnFrequency(uhf ? CC_SENTINEL_UHF : CC_SENTINEL_VHF);
}

// ============================================================
// Audio / squelch
// ============================================================
// Program the BK4819 hardware squelch (REG_4D/4E/4F/78) from the KA52M
// DynSQL gate for the current context. The chip gates the AF demodulator: it
// stays muted until RSSI rises above the gate, so anything weaker is ignored
// and empty channels/noise stay silent. A small hysteresis keeps it from
// chattering. Noise/glitch thresholds are left permissive so RSSI decides.
static void CC_SquelchFromConfig(void)
{
    const uint16_t gate = CC_GateRssi(CC_IsAirband());
    const uint8_t open  = (gate > 255u) ? 255u : (uint8_t)gate;
    const uint8_t close = (open > (uint8_t)(2 * CC_SQUELCH_HYST))
                              ? (uint8_t)(open - (2 * CC_SQUELCH_HYST)) : 0;

    BK4819_SetupSquelch(
        open,                       // SquelchOpenRSSIThresh
        close,                      // SquelchCloseRSSIThresh
        127,                        // SquelchOpenNoiseThresh  (permissive)
        127,                        // SquelchCloseNoiseThresh (permissive)
        255,                        // SquelchCloseGlitchThresh (permissive)
        255);                       // SquelchOpenGlitchThresh  (permissive)
}

// Open/close the speaker path. The chip owns the actual AF mute via the
// hardware squelch armed above; here we only gate the external audio path and
// select the AF mode (matching the normal receive path). The previous version
// left the path open with no squelch programmed, so noise was always audible.
static void CC_OpenAudio(bool on)
{
    if (on) {
        // The physical RF front end must be enabled or nothing reaches the
        // demodulator, even when the chip-internal RX link is running. The
        // normal RX path (radio.c) and the spectrum lock path both assert this
        // GPIO; without it a verified lock produced no signal/audio.
        BK4819_ToggleGpioOut(BK4819_GPIO0_PIN28_RX_ENABLE, true);
        BK4819_RX_TurnOn();
        SYSTEM_DelayMs(20);
        // Restore the normal chip AGC (CC_ArmScan forced max/manual gain for the
        // counter). Do this explicitly rather than via RADIO_SetupAGC, whose
        // internal cache may already believe AGC is enabled. In AM the software
        // servo (am_fix) owns the gain: keep the chip AGC OFF and hand REG_13
        // back to it, then let RADIO_SetModulation enable the servo again.
        if (CC_IsAirband()) {
            BK4819_SetAGC(false);
            BK4819_InitAGC(MODULATION_AM);
        } else {
            BK4819_SetAGC(true);
            BK4819_InitAGC(MODULATION_FM);
        }
        CC_SquelchFromConfig();     // (re)arm the squelch for the current setting
        RADIO_SetModulation(CC_IsAirband() ? MODULATION_AM : MODULATION_FM);
        // Filter bandwidth follows RADIO_SetModulation (RADIO_GetAMFilterBandwidth
        // -> WIDE for airband); the old narrow-AM override here cut the passband
        // and turned faint air carriers into static.
        BK4819_SetRxAudioGain();
        gEnableSpeaker = true;
        GPIO_EnableAudioPath();
    } else {
        gEnableSpeaker = false;
        BK4819_SetAF(BK4819_AF_MUTE);
        GPIO_DisableAudioPath();
        BK4819_ToggleGpioOut(BK4819_GPIO0_PIN28_RX_ENABLE, false);
    }
}

static bool CC_IsAirbandForFreq(uint32_t f)
{
    // AM: 108..137 MHz civil air, and 225..400 MHz military air while the
    // MIL-AIR preset is active (military aviation UHF is AM too; it was
    // demodulated as FM). 10 Hz units.
    if (f >= 10800000u && f <= 13700000u) return true;
    return ccPreset == CC_PRESET_MILAIR && f >= 22500000u && f < 40000000u;
}

static bool CC_IsAirband(void)
{
    uint32_t f = ccLocked ? ccFoundFreq : ccKnownGood;
    return CC_IsAirbandForFreq(f);
}

// ============================================================
// Capture / verification
// ============================================================

// The RF frequency counter samples the signal present at LNAIN, so the analog
// front-end gain directly sets how faint a carrier it can see. Force the RX
// gain table to maximum while the counter runs so weak, distant transmissions
// still reach the counter. REG_7E<15>=1 selects AGC fix (manual) mode and
// bits<14:12> the gain-table index (011 = index 3 -> REG_13, the max table).
// The gain registers are bitfields (LNA-short/LNA/mixer/PGA) where all-ones is
// 0 dB and all-zeroes is minimum: 0x03FF is true max gain, NOT 0x0000. The
// normal AGC is restored in CC_OpenAudio(true).
static void CC_SetMaxGain(void)
{
    uint16_t regVal = BK4819_ReadRegister(BK4819_REG_7E);
    regVal |= (1u << 15);           // 1 = AGC fix (manual) mode
    regVal &= ~(0b111u << 12);      // clear gain index
    regVal |= (3u << 12);           // 3 = gain-table index 3 (REG_13)
    BK4819_WriteRegister(BK4819_REG_7E, regVal);

    BK4819_WriteRegister(BK4819_REG_10, 0x03FF); // max gain tables (all fields 0 dB)
    BK4819_WriteRegister(BK4819_REG_11, 0x03FF);
    BK4819_WriteRegister(BK4819_REG_12, 0x03FF);
    BK4819_WriteRegister(BK4819_REG_13, 0x03FF);
}

// Fully (re)initialise the receiver and arm the hardware counter.
// This must be used everywhere the scan is (re)started: after CC_Verify the
// chip is left tuned to a specific frequency with the scan stopped and a
// frequency/AGC loaded, and a bare SetFrequencyScan(true) does not reliably
// restart the counter from that state. Doing the full sequence here is what
// makes band changes and post-verify resumes actually keep scanning.
static void CC_RestartCounter(void)
{
    // Stop any pending hardware capture before reconfiguring the front end.
    BK4819_SetFrequencyScan(false);
    // Make sure every following register write really reaches the chip
    // (see BK4819_ResyncRegCache).
    BK4819_ResyncRegCache();

    // Re-establish the RX link/DSP so the counter sees a live front end, then
    // force maximum analog gain for faint-carrier pickup. RX_ENABLE is asserted
    // last, once the path and gain are configured.
    CC_SelectPath(ccFirstUHF);
    BK4819_RX_TurnOn();
    CC_SetMaxGain();
    BK4819_ToggleGpioOut(BK4819_GPIO0_PIN28_RX_ENABLE, true);

    // Longer integration gate for the weak/high bands (AIR/SATCOM) so faint
    // carriers accumulate enough energy for the counter; keep the fast 0.2 s
    // gate for VHF/UHF where there is more signal to see. For a dual-span
    // preset the VHF pass gets the long gate too: airband/MARINE carriers
    // are much fainter than typical UHF PMR traffic and would otherwise be
    // invisible under ALL/VHF+UHF.
    uint8_t gateIndex = CC_PresetSlowGate(ccPreset);
    if (CC_PresetSpansBoth(ccPreset) && !ccFirstUHF)
        gateIndex = 1u; // 0.4 s on the VHF pass: fast VHF/UHF alternation
                        // (was 0.8 s with 3 s per path)
    CC_SetFrequencyScanGate(gateIndex);

    SYSTEM_DelayMs(10);

    // Snapshot whatever is latched in REG_0D/0E right now: this is the value
    // that would be re-reported as "Finished" while the counter integrates its
    // first fresh capture (and possibly forever if the latch never updates).
    {
        const uint16_t reg0D = BK4819_ReadRegister(BK4819_REG_0D);
        if ((reg0D & 0x8000u) == 0) {
            ccStaleLatchFreq = ((uint32_t)(reg0D & 0x7FFu) << 16) |
                               BK4819_ReadRegister(BK4819_REG_0E);
            ccStaleLatchValid = true;
            ccStaleLatchAge = 0;
        } else {
            ccStaleLatchValid = false;
            ccStaleLatchAge = 0;
        }
    }

    // NOTE: do NOT call BK4819_SetFrequencyScan(true) here: that driver helper
    // writes REG_32 with the scan-time bits zeroed, which would clobber the
    // gate just selected above (AIR needs the 1.6 s integration to catch weak
    // AM carriers). CC_SetFrequencyScanGate() already enabled the counter with
    // the right gate.

    // The counter latches its last completed capture in REG_0D/0E and has no
    // "consumed" flag, so right after (re)arming it still holds the result from
    // before the lock (typically the frequency we just released). That stale
    // value re-verifies and re-locks the same dead channel forever. Block reads
    // until a whole fresh integration gate has elapsed, otherwise a single
    // skipped loop iteration still returns the stale capture. The window must
    // cover the full gate (0.2/0.4/0.8/1.6 s), so map the gate index to it.
    switch (gateIndex) {
        case 1u:  ccArmSettleMs = CC_ARM_SETTLE_MS_SLOW; break;  // 0.4 s
        case 2u:  ccArmSettleMs = 1000;                  break;  // 0.8 s
        case 3u:  ccArmSettleMs = CC_ARM_SETTLE_MS_MAX;   break;  // 1.6 s
        default:  ccArmSettleMs = CC_ARM_SETTLE_MS_FAST;  break;  // 0.2 s
    }
}

static void CC_ArmScan(void)
{
    // Keep the audio path muted so nothing leaks to the speaker while the
    // counter runs.
    gEnableSpeaker = false;
    BK4819_SetAF(BK4819_AF_MUTE);
    GPIO_DisableAudioPath();

    ccCooldownMs = 0;

    // The hardware counter only sees one LNA path at a time, so for a preset
    // that spans VHF and UHF (VHF+UHF / ALL) alternate the path on each sweep;
    // otherwise lock to the path the preset lives in.
    if (CC_PresetSpansBoth(ccPreset)) {
        ccFirstUHF = !ccFirstUHF;
    } else {
        ccFirstUHF = (ccPresets[ccPreset].start >= 28000000u);
    }

    CC_RestartCounter();
}

// One RSSI sample at f. The receiver is already configured as a measuring
// instrument by the caller (AGC, modulation and RF filter chosen for the pass).
// KA52M noise-baseline trackers: feed every probe sample (airband samples all
// share the fixed max-gain scale; FM/other samples share the normal AGC
// scale). Adopt the first reading, then a slow IIR both ways. Floors freeze
// while a carrier is locked (feeders only run in the scan path), so release
// stays anchored to the scan-time noise.
// Retune the running receiver. Writing REG_38/39 alone does not reliably
// move the synthesizer: the spectrum engine (SetF/SetFScan) and the normal
// RX path both re-trigger the RX chain via REG_30 after a frequency change.
static void CC_Retune(uint32_t f)
{
    BK4819_SetFrequency(f);
    const uint16_t r30 = BK4819_ReadRegister(BK4819_REG_30);
    BK4819_WriteRegister(BK4819_REG_30, 0);
    BK4819_WriteRegister(BK4819_REG_30, r30);
}

// Noise-floor tracker: follows the noise down quickly but rises only very
// slowly, so carriers sampled in the band cannot drag the floor (and with it
// the capture gate) up and make the scanner deaf to weaker stations.
static void CC_FloorTrack(uint16_t *pFloor, uint16_t rssi)
{
    if (rssi == 0) return;
    if (*pFloor == 0) { *pFloor = rssi; return; }
    if (rssi < *pFloor)
        *pFloor = (uint16_t)((*pFloor * 3u + rssi) / 4u);
    else
        *pFloor = (uint16_t)((*pFloor * 31u + rssi + 31u) / 32u);
}

static void CC_AirFloorFeed(uint16_t rssi) { CC_FloorTrack(&ccAirFloor, rssi); }
static void CC_FmFloorFeed(uint16_t rssi)  { CC_FloorTrack(&ccFmFloor, rssi); }

#ifdef ENABLE_AM_FIX
// Airband holds keep the AM audio servo alive (it owns the front-end gain), so
// the raw REG_67 reading is regulated, not signal-driven. Re-reference it to
// the 0 dB (max-gain) scale the scan path and the noise floor use: the servo
// gain converts 1 dB -> 2 REG_67 counts.
static uint16_t CC_AirNormalizeRssi(uint16_t rssi)
{
    int32_t v = (int32_t)rssi - (int32_t)AM_fix_GetGain_dB() * 2;
    if (v < 0)   v = 0;
    if (v > 511) v = 511;
    return (uint16_t)v;
}
#endif

// Quick tune-and-measure: retunes the RX chain to f exactly like the verify
// head and returns the settled RSSI. Used by the strongest-first arbitration
// so candidate strength can be compared before committing to a full sweep.
static uint16_t CC_ProbeRssi(uint32_t f)
{
    const bool air = CC_IsAirbandForFreq(f);

    BK4819_SetFrequencyScan(false);
    BK4819_SetFrequency(f);
    BK4819_PickRXFilterPathBasedOnFrequency(f);
    BK4819_RX_TurnOn();
    BK4819_ToggleGpioOut(BK4819_GPIO0_PIN28_RX_ENABLE, true);
    BK4819_SetAGC(true);
    BK4819_InitAGC(air ? MODULATION_AM : MODULATION_FM);
    RADIO_SetModulation(air ? MODULATION_AM : MODULATION_FM);
    if (air) {
        // Airband: measure on the same fixed max gain the hardware counter uses
        // (servo out of the loop) and on the wide AM passband, so the reading
        // shares the scale of the tracked airband noise floor.
        CC_SetMaxGain();
        BK4819_SetFilterBandwidth(BK4819_FILTER_BW_WIDE, true);
    }

    SYSTICK_DelayUs(air ? 20000 : 12000);
    uint16_t rssi = BK4819_GetRSSI();
    SYSTICK_DelayUs(2000);
    { const uint16_t r2 = BK4819_GetRSSI(); if (r2 > rssi) rssi = r2; }

    // Noise floor: sample OFF the candidate (+-100 kHz, keep the quieter one)
    // with the identical receiver setup. Feeding the candidate itself (a
    // carrier!) made the "noise floor" equal to the first signal caught, so
    // every weaker station afterwards failed the gate.
    {
        CC_Retune(f + 10000u);
        SYSTICK_DelayUs(6000);
        uint16_t n = BK4819_GetRSSI();
        CC_Retune(f - 10000u);
        SYSTICK_DelayUs(6000);
        const uint16_t n2 = BK4819_GetRSSI();
        if (n2 < n) n = n2;
        CC_Retune(f);
        SYSTICK_DelayUs(6000);
        if (n < rssi) {
            if (air) CC_AirFloorFeed(n); else CC_FmFloorFeed(n);
        }
    }
    return rssi;
}

static bool CC_Verify(uint32_t *pf, uint16_t preRssi)
{
    // Measure the carrier at the reported frequency. The hardware counter
    // shares the front end with the RX chain, so scanning must be disabled and
    // the normal RX link re-powered before REG_67 is meaningful. Use the NORMAL
    // AGC here (not the forced max gain used for the counter): a strong local
    // signal would otherwise compress the front end and the RSSI read becomes
    // unreliable, which is exactly why a strong carrier often failed
    // verification. When preRssi is non-zero the caller just probed this exact
    // frequency with CC_ProbeRssi and the chain is already configured.
    const bool air = CC_IsAirbandForFreq(*pf);

    uint16_t rssi;
    if (preRssi != 0) {
        rssi = preRssi;
    } else {
        BK4819_SetFrequencyScan(false);
        BK4819_SetFrequency(*pf);
        BK4819_PickRXFilterPathBasedOnFrequency(*pf);
        BK4819_RX_TurnOn();
        BK4819_ToggleGpioOut(BK4819_GPIO0_PIN28_RX_ENABLE, true);
        BK4819_SetAGC(true);
        BK4819_InitAGC(air ? MODULATION_AM : MODULATION_FM);

        // Apply the same demodulator chain the normal receive path uses so the
        // RSSI read reflects a living receiver: airband must be AM (REG_31 AM
        // demod + AM filter/AF registers), everything else FM/narrow.
        // SetModulation also picks the filter bandwidth
        // (RADIO_GetAMFilterBandwidth -> WIDE for airband); do NOT override it
        // here with the narrow AM preset, which cut the passband down and
        // turned faint air carriers into static.
        RADIO_SetModulation(air ? MODULATION_AM : MODULATION_FM);
        if (air) {
            // Airband: measure on the same fixed max gain the hardware counter
            // uses (the am_fix servo would otherwise regulate REG_67 to a
            // constant level) and force the wide AM passband, so the reading
            // shares the scale of the tracked airband noise floor.
            CC_SetMaxGain();
            BK4819_SetFilterBandwidth(BK4819_FILTER_BW_WIDE, true);
        }

        SYSTICK_DelayUs(air ? 20000 : 12000);
        rssi = BK4819_GetRSSI();
        SYSTICK_DelayUs(2000);
        { const uint16_t r2 = BK4819_GetRSSI(); if (r2 > rssi) rssi = r2; }
    }

    // Candidate gate (KA52M DynSQL model): every counter hit close to the
    // tracked noise baseline plus the shared DynSQL offset is judged here;
    // anything weaker is reported as a merely "SEEN" frequency and scanning
    // continues. A zero gate means the baseline is not measured yet -
    // permissive.
    {
        const uint16_t gate = CC_GateRssi(air);
        if (gate != 0 && rssi + CC_VERIFY_MARGIN < gate) return false;
    }

    // KA52M scanner: no centring sweep. The hardware counter word sits on the
    // carrier to within its native 10 Hz resolution - the stock scanner writes
    // the word verbatim into REG_38/39 (FUN_08000940) and never walks or
    // bisects. The candidate was already probed at the exact frequency by
    // CC_ProbeRssi; keep that reading and let the lock gate decide.
    ccRssi = rssi;
    CC_Render();

    // Lock gate: the lock requires the carrier to be at or above the DynSQL
    // gate (baseline + offset). Without this a noise floor a couple of counts
    // below the gate passes the pre-gate, locks, and holds until the 8 s cap -
    // the "stuck on a dead frequency" pause. Weaker than that: report as SEEN
    // and keep scanning.
    {
        const uint16_t gate = CC_GateRssi(air);
        if (gate != 0 && rssi < gate) return false;
    }

    // The user wants to open on any counter hit above the floor, accepting false
    // positives (they can SKIP/BLOCK). Images of broadcasters are handled by
    // blocking the broadcast band outright rather than a fragile f/2 compare.
    return true;
}

// Shared lock path used by both discovery engines (hardware counter and the
// tuned RSSI sweep) once a candidate frequency has passed CC_Verify.
// Snap a counter capture onto the channel raster when it is close (<=1.5 kHz).
// The counter measures a carrier WHILE it is modulated, so an FM voice signal
// can read a few hundred Hz to ~1-2 kHz off its channel; a narrow-FM receiver
// that far off-centre sounds distorted. Real transmitters sit on a raster:
//   airband: 8.33 kHz grid (25 kHz / 3, also covers 25 kHz channels)
//   others : 6.25 kHz grid (covers 12.5 / 25 kHz and PMR446 .00625 offsets)
static uint32_t CC_SnapToRaster(uint32_t f)
{
    uint32_t snapped;
    if (CC_IsAirbandForFreq(f)) {
        const uint32_t n = (f * 3u + 1250u) / 2500u;      // 25 kHz/3 steps
        snapped = (n * 2500u + 1u) / 3u;
    } else {
        snapped = ((f + 312u) / 625u) * 625u;            // 6.25 kHz steps
    }
    const uint32_t d = (snapped > f) ? snapped - f : f - snapped;
    return (d <= 150u) ? snapped : f;
}

static bool ccHandedOff = false;     // this session ended in a scan-to-main

static void CC_LockOn(uint32_t freq)
{
    freq = CC_SnapToRaster(freq);

    // Scan-to-main (menu ScnMain): put the capture on the main screen (its
    // receiver: AM servo, chip squelch) instead of listening here; the main
    // screen resumes Close Call after a quiet spell (app/scanhand.c).
    if (gSetting_scan_main) {
        const bool airHand = CC_IsAirbandForFreq(freq);
        ccHandedOff = true;
        ccRunning   = false;
        ccLocked    = false;
        SCANHAND_Start(SCANHAND_SRC_CC, freq,
                       airHand ? MODULATION_AM : MODULATION_FM,
                       SPECTRUM_KnownName(freq));
        return;
    }
    ccFoundFreq = freq;
    ccKnownGood = freq;
    ccSeenFreq  = 0;
    ccLocked    = true;
    ccLockMs    = 0;
    ccWeakSlices = 0;
    ccQualifyMs = 0;
    ccLogged    = false;
    ccAgeMs     = 0;
    ccToneType  = CC_LOG_TONE_NONE;
    ccToneCode  = 0;
    ccTonePeekMs = CC_TONE_PEEK_MS;   // re-settle the detector for this carrier
    ccSteadyMin = 0xFFFF;
    ccSteadyMax = 0;
    ccSteadyMs  = 0;
    ccRssiAvg   = 0;
    ccTailMin   = 0xFFFF;
    ccTailMax   = 0;
    ccTailMs    = 0;
    ccMuteMs    = 0;
    ccDigPrev   = 0;
    ccDigN      = 0;
    ccDigSwing  = 0;
    ccFmQuiet   = false;     // opens on the first clean noise read (< 52):
                             // starting "quiet" let static at 52..60 play
                             // until the 120 s cap (hysteresis never left)
    ccFmNoise   = 0;
    ccAudioOn   = true;      // CC_OpenAudio below enables the path
    // A captured signal is an event: wake the screen to full and restart the
    // idle timer, exactly like a key press. After it ends the 30 s auto-dim runs.
    // Always-on (level 3) is the user's explicit choice and is left untouched.
    if (ccDimLevel != 3) {
        ccDimLevel = 0;
        CC_ApplyDim();
    }
    CC_Discover(freq, ccRssi);

    // Program the verified carrier into the RX VFO (RAM only) exactly like a
    // manual tune, then open the full normal-receive audio path here on the CC
    // screen. CC_OpenAudio(true) applies the same chain the main screen uses:
    // RX front end, modulation (AM profile for airband incl. the WIDE filter
    // RADIO_GetAMFilterBandwidth picks), chip AGC/am_fix split, squelch and
    // AF gain. The loop keeps running and owns the hold logic.
    const bool air = CC_IsAirbandForFreq(freq);
    VFO_Info_t *vfo = &gEeprom.VfoInfo[gEeprom.TX_VFO];
    RADIO_InitInfo(vfo, FREQ_CHANNEL, freq);
    vfo->Modulation        = air ? MODULATION_AM : MODULATION_FM;
    vfo->CHANNEL_BANDWIDTH = RADIO_BestBandwidth(freq, vfo->Modulation);   // per band
    gEeprom.ScreenChannel = FREQ_CHANNEL;
    gEeprom.MrChannel     = FREQ_CHANNEL;
    ccTuned = true;

    // KA52M retune (FUN_08000940): the captured counter word goes straight
    // into REG_38/39, REG_51 = 0x300 (CxCSS TX off, both auto-bandwidth modes
    // off) and the RX chain is re-powered. the original BK4819_SetScanFrequency()
    // is exactly that sequence; CC_OpenAudio below layers the normal audio
    // path on top.
    BK4819_SetScanFrequency(freq);

    CC_OpenAudio(true);
    ccSilentMs   = 0;
}

// Ledger over verify-failed frequencies, so two spurs on two LNA paths can
// escalate independently instead of resetting each other's streak.
static int CC_FailFind(uint32_t f)
{
    for (unsigned i = 0; i < CC_FAIL_LEDGER_N; i++) {
        const int32_t d = (int32_t)f - (int32_t)ccFailLedger[i].freq;
        if (ccFailLedger[i].ms != 0 &&
            (d < 0 ? -d : d) <= CC_CONSISTENT_TOL) return (int)i;
    }
    return -1;
}

static void CC_FailRemove(int idx)
{
    if (idx >= 0 && idx < CC_FAIL_LEDGER_N)
        memset(&ccFailLedger[idx], 0, sizeof(ccFailLedger[0]));
}

// ---------------------------------------------------------------------------
// Airband RSSI sweep fallback (see CC_AIR_SWEEP_* above). One chunk of steps
// runs per call; returns true while a pass is in progress so the caller skips
// the hardware-counter poll for that iteration.
// ---------------------------------------------------------------------------
static uint16_t CC_SpecMeasure(uint32_t f, uint32_t settleUs, uint8_t n);
static bool     ccAirSweeping      = false;
static uint32_t ccAirSweepNext     = 0;
static uint32_t ccAirSweepBestF    = 0;
static uint16_t ccAirSweepBestRssi = 0;
static uint16_t ccAirSweepQuietMs  = 0;
// Round robin: a pass ends at its first hit, and every pass used to restart
// at 118.000 - so a busy (or marginal, verify-failing) channel low in the
// band was re-found every pass and everything above it was never reached.
// Each pass now starts right after the previous hit and wraps around, so it
// still covers the whole band once.
static uint32_t ccAirSweepResume   = 0;     // first channel of the next pass
static uint16_t ccAirSweepLeft     = 0;     // channels left in this pass

// A SKIPped carrier (1 kHz tolerance, like the counter path).
static bool CC_IsSkipped(uint32_t f)
{
    if (ccSkipFreq == 0) return false;
    const int32_t d = (int32_t)f - (int32_t)ccSkipFreq;
    return (d < 0 ? -d : d) <= (int32_t)CC_CONSISTENT_TOL;
}

static bool CC_AirSweepTick(void)
{
    const uint32_t lo = ccPresets[CC_PRESET_AIR].start;
    const uint32_t hi = ccPresets[CC_PRESET_AIR].stop;

    if (!ccAirSweeping) {
        // AIR: the counter rarely sees weak aircraft (-90..-110 dBm), so the
        // RSSI sweep IS the scanner here: run back-to-back, without waiting
        // for the counter's cold window or a quiet period (that made one
        // round ~7 s - longer than most aircraft transmissions).
        if (ccPreset != CC_PRESET_AIR || ccLocked || ccCooldownMs > 0) {
            ccAirSweepQuietMs = 0;
            return false;
        }
        // Start a pass: park the counter, configure the airband RX chain.
        ccAirSweeping      = true;
        ccAirSweepQuietMs  = CC_AIR_SWEEP_QUIET_MS;
        ccAirSweepNext     = (ccAirSweepResume >= lo && ccAirSweepResume <= hi)
                                 ? ccAirSweepResume : lo;
        ccAirSweepLeft     = (uint16_t)((hi - lo) / CC_AIR_SWEEP_STEP + 1u);
        ccAirSweepBestF    = 0;
        ccAirSweepBestRssi = 0;
        BK4819_SetFrequencyScan(false);
        RADIO_SetModulation(MODULATION_AM);
        CC_SetMaxGain();
        BK4819_SetFilterBandwidth(BK4819_FILTER_BW_WIDE, true);
        BK4819_ToggleGpioOut(BK4819_GPIO0_PIN28_RX_ENABLE, true);
    }

    for (uint8_t n = 0; n < CC_AIR_SWEEP_CHUNK; n++) {
        if (ccAirSweepLeft == 0) {
            // Pass finished: hand the strongest candidate to the normal path.
            ccAirSweeping = false;
            if (ccAirSweepBestF != 0) {
                uint32_t f = ccAirSweepBestF;
                if (ccDiscoveryView == 0) CC_Discover(f, ccAirSweepBestRssi);
                uint16_t probe = CC_ProbeRssi(f);
                // centre on the 8.33 kHz channel: 2 of 3 sit 8.33 kHz off
                // the 25 kHz sweep raster. Blocked / SKIPped neighbours are
                // measured too: when one of them is the strongest, this
                // raster point only hears that carrier (wide filter) - drop
                // it. (They used to be left out, so the raster point locked
                // and played the blocked/skipped carrier anyway.)
                {
                    uint32_t bf = f;
                    uint16_t br = probe;
                    for (int8_t d = -1; d <= 1; d += 2) {
                        const uint32_t fk = (uint32_t)((int32_t)f + d * 833);
                        const uint16_t rk = CC_SpecMeasure(fk, 10000u, 3);
                        if (rk >= (uint16_t)(br + 4u)) { br = rk; bf = fk; }
                    }
                    if (bf != f) { f = bf; probe = br; }
                    if (CC_IsBlocked(f) || CC_IsSkipped(f)) {
                        if (CC_IsSkipped(f) && ccSkipMs < CC_SKIP_QUIET_MS)
                            ccSkipMs = CC_SKIP_QUIET_MS;   // still on: keep its skip
                        ccCooldownMs  = CC_VERIFY_COOLDOWN_MS;
                        ccLastHitFreq = 0;
                        return true;
                    }
                    CC_Retune(f);
                    SYSTICK_DelayUs(5000);
                }
                if (CC_Verify(&f, probe)) {
                    CC_FailRemove(CC_FailFind(f));
                    ccDefFreq = 0;
                    ccDefRssi = 0;
                    ccDefMs   = 0;
                    CC_LockOn(f);
                } else {
                    ccCooldownMs  = CC_VERIFY_COOLDOWN_MS;   // next pass right after
                    ccSeenFreq    = f;
                    ccLastHitFreq = 0;
                }
            }
            return true;
        }
        const uint32_t fNow = ccAirSweepNext;
        ccAirSweepLeft--;
        ccAirSweepNext += CC_AIR_SWEEP_STEP;
        if (ccAirSweepNext > hi) ccAirSweepNext = lo;      // wrap around
        if (CC_IsBlocked(fNow)) continue;                  // (data link, spurs ...)
        CC_Retune(fNow);
        SYSTICK_DelayUs(CC_AIR_SWEEP_SETTLE_US);
        const uint16_t r = BK4819_GetRSSI();
        CC_AirFloorFeed(r);
        if (ccAirFloor > 0 && r >= CC_GateRssi(true) &&
            r > ccAirSweepBestRssi && !CC_IsSkipped(fNow)) {
            ccAirSweepBestRssi = r;
            ccAirSweepBestF    = fNow;
            // act now instead of at the end of the ~3 s pass: the next
            // iteration hands this channel to the verify/lock path; the
            // pass after that starts on the next channel
            ccAirSweepLeft   = 0;
            ccAirSweepResume = ccAirSweepNext;
        }
    }
    return true;
}

#define CC_PEAK_BETTER      6       // move only when >= 3 dB stronger
#define CC_PEAK_SETTLE_US   5000
// Very strong (nearby) carriers overload the front end and "leak" over
// hundreds of kHz; the counter can then count well off the real channel
// (~0.5 MHz seen on air) and every leak looks like a signal. Above this
// level a coarse +-600 kHz / 25 kHz pass runs first, then the fine pass
// around its best point: the real transmitter is the top of the hump.

// Peak search with a spectrum ("best signal"): the counter reports the
// frequency it counted, which is not always the channel carrying the
// strongest signal (adjacent transmitter, overload leakage up to ~0.5 MHz,
// image, a capture during key-up). Sweep +-500 kHz around it on the channel
// raster (12.5 kHz FM, 8.33 kHz airband) with normal RSSI reads, draw it as
// a spectrum while it runs, and move the lock to the strongest channel when
// it is clearly stronger than the counted one. When the capture locks, the
// spectrum stays on screen while listening; otherwise Close Call returns to
// its normal screen. The receiver is left configured like CC_ProbeRssi.
#define CC_SPEC_HALF_HZ10  50000u   // +-500 kHz
#define CC_SPEC_MAX        121u     // airband 8.33 kHz: 2*60+1 points
static uint16_t ccSpec[CC_SPEC_MAX];
static uint8_t  ccSpecN     = 0;     // points measured so far
static uint8_t  ccSpecTotal = 0;
static uint32_t ccSpecLo = 0, ccSpecStep = 0;
static uint32_t ccSpecMarkF = 0;     // strongest so far / locked channel
static bool     ccSpecValid = false; // a sweep is available for the lock view

// Slower, steadier per-channel reading for the +-500 kHz view: longer
// settle and the average of n reads 2 ms apart (noise spikes average out,
// so the strongest channel is picked more reliably).
#define CC_SPEC_SETTLE_US  10000u
#define CC_FINE_SETTLE_US  15000u
static uint16_t CC_SpecMeasure(uint32_t f, uint32_t settleUs, uint8_t n)
{
    CC_Retune(f);
    SYSTICK_DelayUs(settleUs);
    uint32_t sum = 0;
    for (uint8_t i = 0; i < n; i++) {
        if (i) SYSTICK_DelayUs(2000);
        sum += BK4819_GetRSSI();
    }
    return (uint16_t)(sum / n);
}

// Offset of channel k from the centre, 10 Hz units: airband on the exact
// 8.33 kHz grid (k * 25 kHz / 3; k * 833 drifted 200 Hz off at +-500 kHz,
// beyond CC_SnapToRaster's reach, so far locks/logs read e.g. 118.50020),
// FM on 12.5 kHz.
static int32_t CC_RasterOffset(int k, bool air)
{
    return air ? (int32_t)k * 2500 / 3 : (int32_t)k * 1250;
}

static void CC_AdjustThreshold(int8_t dir);
static uint32_t CC_PeakSearch(uint32_t f, uint16_t *pRssi)
{
    const bool air = CC_IsAirbandForFreq(f);
    const uint32_t step = air ? 833u : 1250u;
    const uint32_t c    = CC_SnapToRaster(f);
    const int half      = (int)(CC_SPEC_HALF_HZ10 / step);   // 60 / 40
    uint32_t bestF = f;
    uint16_t bestR = *pRssi;

    ccPeakBusy   = true;
    ccPeakProbeF = f;
    ccSeenFreq   = f;          // big digits show the capture while searching
    ccSpecLo     = (uint32_t)((int32_t)c + CC_RasterOffset(-half, air));
    ccSpecStep   = step;
    ccSpecTotal  = (uint8_t)(2 * half + 1);
    ccSpecN      = 0;
    ccSpecMarkF  = f;
    ccSpecValid  = true;
    CC_Render();

    for (int k = -half; k <= half; k++) {
        const uint32_t fk = (uint32_t)((int32_t)c + CC_RasterOffset(k, air));
        uint16_t r = 0;
        // Blocked / skipped channels ARE measured: if one of them is the top
        // of the hump, the capture is just its leakage (caller drops it).
        if (CC_PresetInRange(ccPreset, fk) && CC_IsAirbandForFreq(fk) == air) {
            r = CC_SpecMeasure(fk, CC_SPEC_SETTLE_US, 3);
            if (r > bestR) { bestR = r; bestF = fk; ccSpecMarkF = fk; }
        }
        if (ccSpecN < CC_SPEC_MAX) ccSpec[ccSpecN++] = r;
        // UP/DOWN (minimum dBm) also work during this ~2 s search
        {
            static KEY_Code_t prevK = KEY_INVALID;
            const KEY_Code_t kk = KEYBOARD_GetKey();
            if (kk != prevK && (kk == KEY_UP || kk == KEY_DOWN)) {
                CC_AdjustThreshold(kk == KEY_UP ? +1 : -1);
                CC_Render();
            }
            prevK = kk;
        }
        if ((ccSpecN & 7u) == 0) {             // live picture every 8 points
            ccPeakProbeF = fk;
            CC_Render();
        }
    }

    // Fine pass around the best channel: re-measure it and its neighbours
    // (FM: +-6.25 / +-12.5 kHz, i.e. the PMR/12.5 kHz in-between raster the
    // 12.5 kHz sweep skips; airband: +-8.33 kHz) slowly, move only when a
    // neighbour is clearly (>= 1.5 dB) stronger.
    {
        const int32_t fs = air ? 833 : 625;
        const uint32_t c0 = bestF;
        uint16_t cR = CC_SpecMeasure(c0, CC_FINE_SETTLE_US, 4);
        uint32_t fF = c0;
        uint16_t fR = cR;
        for (int8_t d = -2; d <= 2; d++) {
            if (d == 0 || (air && (d == -2 || d == 2))) continue;
            const uint32_t fk = (uint32_t)((int32_t)c0 + d * fs);
            if (!CC_PresetInRange(ccPreset, fk) || CC_IsAirbandForFreq(fk) != air) continue;
            const uint16_t r = CC_SpecMeasure(fk, CC_FINE_SETTLE_US, 4);
            if (r >= (uint16_t)(fR + 3u)) { fR = r; fF = fk; }
        }
        if (fF != c0) { bestF = fF; ccSpecMarkF = fF; }
        if (fR > bestR) bestR = fR;
    }

    ccPeakBusy = false;
    if (bestF != f && bestR >= (uint16_t)(*pRssi + CC_PEAK_BETTER)) {
        const int32_t d = (int32_t)bestF - (int32_t)f;      // 10 Hz units
        const int32_t a = d < 0 ? -d : d;
        snprintf(ccPeakHint, sizeof(ccPeakHint), "PEAK %c%ld.%ldk",
                 d < 0 ? '-' : '+', (long)(a / 100), (long)((a % 100) / 10));
        ccHintMsg = ccPeakHint;
        ccHintMs  = 1500;
        CC_Retune(bestF);
        SYSTICK_DelayUs(CC_PEAK_SETTLE_US);
        *pRssi = bestR;
        ccSpecMarkF = bestF;
        return bestF;
    }
    ccSpecMarkF = f;
    CC_Retune(f);
    SYSTICK_DelayUs(CC_PEAK_SETTLE_US);
    return f;
}

// Spectrum view of the last peak search (while searching and while locked).
static void CC_RenderSpectrum(void)
{
    char line[24];

    // Row 0: frequency (searching: the capture; locked: the channel) + state
    CC_FormatFreq(line, sizeof(line), ccLocked ? ccFoundFreq : ccSpecMarkF);
    UI_PrintStringSmallNormal(line, 0, 0, 0);
    {
        const char *st = ccPeakBusy ? "PEAK" :
                         (ccGoneMs > 0) ? "WAIT" : (ccSilentMs > 0) ? "WEAK" : "RX";
        CC_PrintSmallBoldRight(st, 128);
    }

    // Row 1: hint (e.g. TONE SQL ON), live level while locked, progress while searching
    if (ccThrHintMs > 0) {
        snprintf(line, sizeof(line), "SQL%u %ddBm<", (unsigned)gEeprom.SQUELCH_LEVEL,
                 (int)CC_SqlDbm(CC_IsAirband()));   // UP/DOWN
    } else if (ccHintMs > 0 && ccHintMsg) {
        snprintf(line, sizeof(line), "%s", ccHintMsg);
    } else if (ccLocked) {
        const uint16_t r = ccRssiAvg ? ccRssiAvg : ccRssi;
        snprintf(line, sizeof(line), "%ddBm %lus", (int)(r >> 1) - 160,
                 (unsigned long)(ccLockMs / 1000u));
        // tone found on this carrier (CTCSS Hz / DCS code), '*' = present now
        if (ccToneType == CC_LOG_TONE_CTCSS && ccToneCode < 50) {
            const uint16_t t = CTCSS_Options[ccToneCode];
            snprintf(line + strlen(line), sizeof(line) - strlen(line), " %s%u.%u%s",
                     ccToneSql ? "T" : "", (unsigned)(t / 10), (unsigned)(t % 10),
                     (ccToneSql && CC_ToneOk()) ? "*" : "");
        } else if (ccToneType == CC_LOG_TONE_DCS && ccToneCode < 104) {
            snprintf(line + strlen(line), sizeof(line) - strlen(line), " %sD%03o%s",
                     ccToneSql ? "T" : "", (unsigned)DCS_Options[ccToneCode],
                     (ccToneSql && CC_ToneOk()) ? "*" : "");
        }
    } else {
        snprintf(line, sizeof(line), "+-500k  %u/%u", (unsigned)ccSpecN, (unsigned)ccSpecTotal);
    }
    UI_PrintStringSmallNormal(line, 0, 0, 1);

    // ---- Graph (y 17..46): one solid bar per channel ----------------------
    const bool air = CC_IsAirbandForFreq(ccLocked ? ccFoundFreq : ccSpecMarkF);
    const uint16_t gate = CC_GateRssi(air);
    uint16_t lo = 0xFFFF, hi = 0;
    for (uint8_t k = 0; k < ccSpecN; k++) {
        const uint16_t v = ccSpec[k];
        if (v == 0) continue;
        if (v < lo) lo = v;
        if (v > hi) hi = v;
    }
    const uint8_t yTop = 17, yBot = 46;
    if (hi != 0 && ccSpecTotal > 1) {
        // scale: from just under the quietest channel, at least 20 dB tall,
        // and the gate always inside the picture
        lo = (lo > 4u) ? (uint16_t)(lo - 4u) : 0u;
        if (gate && gate < 0xFFF0u && gate + 4u > hi) hi = (uint16_t)(gate + 4u);
        if (hi < (uint16_t)(lo + 40u)) hi = (uint16_t)(lo + 40u);
        #define CC_Y(v) ((uint8_t)(yBot - (uint32_t)((v) < lo ? 0 : ((v) > hi ? hi - lo : (v) - lo)) * (yBot - yTop) / (hi - lo)))

        const uint32_t span = ccSpecStep * (uint32_t)(ccSpecTotal - 1);
        const uint32_t mf   = ccLocked ? ccFoundFreq : ccSpecMarkF;
        const int16_t  mk   = (span && mf >= ccSpecLo && mf <= ccSpecLo + span)
                                  ? (int16_t)((mf - ccSpecLo + ccSpecStep / 2) / ccSpecStep) : -1;

        for (uint8_t k = 0; k < ccSpecN && k < ccSpecTotal; k++) {
            uint16_t v = ccSpec[k];
            if (k == mk && ccLocked) v = ccRssiAvg ? ccRssiAvg : ccRssi;   // live
            if (v == 0) continue;
            // bar k covers x0..x1 (1 px gap when there is room)
            const uint8_t x0 = (uint8_t)((uint32_t)k * 128u / ccSpecTotal);
            uint8_t x1 = (uint8_t)((uint32_t)(k + 1) * 128u / ccSpecTotal);
            if (x1 > x0 + 1) x1--;
            if (x1 > 127) x1 = 127;
            const uint8_t y0 = CC_Y(v);
            for (uint8_t x = x0; x < x1 || x == x0; x++)
                for (uint8_t y = y0; y <= yBot; y++)
                    gFrameBuffer[y >> 3][x] |= (uint8_t)(1u << (y & 7));
        }

        // gate line (dotted): what stands above it is a capture
        if (gate && gate < hi) {
            const uint8_t gy = CC_Y(gate);
            for (uint8_t x = 0; x < 128; x += 3)
                gFrameBuffer[gy >> 3][x] ^= (uint8_t)(1u << (gy & 7));
        }
        // the minimum dBm set with UP/DOWN, left above the gate line
        {
            const uint8_t gy = (gate && gate < hi) ? CC_Y(gate) : yTop + 6;
            snprintf(line, sizeof(line), "SQL%u", (unsigned)gEeprom.SQUELCH_LEVEL);
            GUI_DisplaySmallest(line, 0, (uint8_t)(gy > yTop + 6 ? gy - 6 : yTop), false, true);
        }

        // marker: small arrow above the found / locked channel
        if (mk >= 0) {
            const uint8_t mx = (uint8_t)(((uint32_t)mk * 128u + 64u) / ccSpecTotal);
            uint16_t v = ccSpec[mk];
            if (ccLocked) v = ccRssiAvg ? ccRssiAvg : ccRssi;
            uint8_t ty = (uint8_t)(CC_Y(v) > yTop + 3 ? CC_Y(v) - 4 : yTop);
            for (int8_t d = -2; d <= 2; d++) {
                const int16_t x = (int16_t)mx + d;
                if (x < 0 || x > 127) continue;
                const uint8_t h = (uint8_t)(3 - (d < 0 ? -d : d));   // 3,2,1
                for (uint8_t y = ty; y < ty + h; y++)
                    gFrameBuffer[y >> 3][x] |= (uint8_t)(1u << (y & 7));
            }
        }

        // dBm scale (top-right / bottom-right)
        snprintf(line, sizeof(line), "%d", (int)(hi >> 1) - 160);
        GUI_DisplaySmallest(line, 128, yTop, false, true);
        snprintf(line, sizeof(line), "%d", (int)(lo >> 1) - 160);
        GUI_DisplaySmallest(line, 128, yBot - 5, false, true);
        #undef CC_Y
    }

    // ---- Axis: ticks at -500k / -250k / centre / +250k / +500k ------------
    for (uint8_t t = 0; t <= 4; t++) {
        const uint8_t x = (uint8_t)(t == 4 ? 127 : t * 32u);
        for (uint8_t y = yBot + 1; y <= yBot + 2 + (t == 2 ? 1 : 0); y++)
            gFrameBuffer[y >> 3][x] |= (uint8_t)(1u << (y & 7));
    }
    {
        const uint32_t cF = ccSpecLo + ccSpecStep * (uint32_t)(ccSpecTotal / 2u);
        GUI_DisplaySmallest("-500k", 0, 50, false, true);
        GUI_DisplaySmallest("+500k", 128, 50, false, true);
        CC_FormatFreq(line, sizeof(line), cF);
        GUI_DisplaySmallest(line, (uint8_t)(64 - strlen(line) * 2), 50, false, true);
    }

    ST7565_BlitFullScreen();
}

// Pre-lock takeover: the +-500 kHz search keeps the counter blind for
// 1.5-2 s. For a weak FM capture, run one counter gate afterwards: a carrier
// that is clearly stronger (CC_DEFER_MARGIN, 6 dB) outside the span just
// swept takes over. Once per capture (no ping-pong). The receiver is left
// configured (CC_ProbeRssi) on whichever channel is returned in *pF/*pR.
#define CC_WEAK_LOCK_RSSI 140u    // -90 dBm (REG_67): weaker captures peek
static bool CC_PeekStronger(uint32_t curF, uint16_t curR, uint32_t *pF, uint16_t *pR)
{
    CC_RestartCounter();                          // cold window + stale snapshot
    uint16_t waitMs = (uint16_t)(ccArmSettleMs + 120u);
    uint32_t res = 0;
    bool got = false;
    while (waitMs >= 20u) {
        SYSTEM_DelayMs(20);
        waitMs -= 20u;
        if (ccArmSettleMs >= 20u) { ccArmSettleMs -= 20u; continue; }
        ccArmSettleMs = 0;
        if (BK4819_GetFrequencyScanResult(&res)) {
            if (ccStaleLatchValid) {
                int32_t sd = (int32_t)res - (int32_t)ccStaleLatchFreq;
                if (sd < 0) sd = -sd;
                if (sd <= (int32_t)CC_CONSISTENT_TOL) continue;   // old latch
            }
            got = true;
            break;
        }
    }
    ccNoResultMs = 0;

    if (got) {
        res = CC_SnapToRaster(res);
        int32_t d = (int32_t)res - (int32_t)curF;
        if (d < 0) d = -d;
        int32_t sk = (int32_t)res - (int32_t)ccSkipFreq;
        if (sk < 0) sk = -sk;
        if (d > (int32_t)CC_SPEC_HALF_HZ10 &&
            CC_PresetInRange(ccPreset, res) && !CC_IsAirbandForFreq(res) &&
            !CC_IsBlocked(res) && res != ccDigFreq &&
            !(ccSkipFreq != 0 && sk <= (int32_t)CC_CONSISTENT_TOL)) {
            const uint16_t r = CC_ProbeRssi(res);
            if (r >= (uint16_t)(curR + CC_DEFER_MARGIN)) {
                *pF = res;
                *pR = r;
                return true;
            }
        }
    }
    *pF = curF;
    *pR = CC_ProbeRssi(curF);                     // back on the original channel
    return false;
}

static void CC_ProcessResult(void)
{
    // Back off after a failed verify: without this a steady carrier on a
    // borderline/unverifiable frequency makes the loop retry every ~20 ms,
    // starving key/render handling and looking like a freeze.
    if (ccCooldownMs > 0) return;

    // Do not read the counter during the cold window after (re)arming: REG_0D
    // still holds the previous sweep's latched result, and acting on it re-locks
    // the frequency we just released. This must span the whole integration gate,
    // not one loop iteration, or the stale capture still gets through.
    if (ccArmSettleMs > 0) return;

    uint32_t resultFreq = 0;
    if (!BK4819_GetFrequencyScanResult(&resultFreq)) return;
    ccNoResultMs = 0;                      // the counter is alive

    // KA52M scanner: the counter word IS the carrier. The stock scanner
    // retunes straight to the measured word at its native 10 Hz resolution
    // (FUN_08000940 writes it verbatim into REG_38/39); it never rounds. The
    // old 1 kHz snap could pull a capture up to 500 Hz off-centre.

    // The stale-latch block: while the counter keeps re-reporting the value
    // latched at (re)arm time, sit and wait for a genuinely fresh capture
    // instead of restarting (restarting would just re-latch the same stale
    // value). Doing nothing here is what keeps the sweep alive on first open
    // and after SKIP. If that never lifts (faulty head-end that never renews
    // the capture), force one full re-arm after ~2 s so the baseline can be
    // re-snapshotted.
    if (ccStaleLatchValid) {
        int32_t staleDelta = (int32_t)resultFreq - (int32_t)ccStaleLatchFreq;
        if (staleDelta < 0) staleDelta = -staleDelta;
        if (staleDelta <= CC_CONSISTENT_TOL) {
            ccAgeMs = 0;
            // Consecutive reads of the same value are NOT a latch artifact: real
            // carriers persist across reads. After a few identical reads let it
            // fall through to normal processing so a live-carrier stale entry
            // cannot eat the very capture it looks like.
            if (++ccStaleMatchStreak >= 3) {
                // Live carrier: lift the latch AND the mask so every following
                // read is processed normally until the next re-arm snapshot.
                ccStaleMatchStreak = 0;
                ccStaleLatchValid  = false;
            } else {
                if (++ccStaleLatchAge >= CC_STALE_LATCH_REARM) {
                    ccStaleLatchAge = 0;
                    // Two watchdog fires in a row mean the same persistent capture
                    // survives a full re-arm: switch the LNA path (spans-both
                    // presets) so a spur on one path cannot pin the sweep forever.
                    if (++ccStaleFires >= 2) {
                        ccStaleFires = 0;
                        if (CC_PresetSpansBoth(ccPreset)) ccFirstUHF = !ccFirstUHF;
                    }
                    CC_RestartCounter();
                }
                return;
            }
        } else {
            ccStaleMatchStreak = 0;
        }
        // Reached only when the capture is genuinely fresh (moved off the latched
        // value) or a live carrier just lifted the mask: either way the latch and
        // its watchdogs are done.
        ccStaleLatchValid = false;
        ccStaleLatchAge = 0;
        ccStaleFires = 0;
        ccStaleMatchStreak = 0;
    }
    // A SKIPped frequency is suppressed as long as its capture shows up with the
    // carrier still keyed: previously the counter would read it again after the
    // quiet-window expired, re-lock the same channel and freeze the sweep until
    // the next SKIP. Refresh the quiet window while the capture persists and do
    // NOT restart the counter here - a restart costs a full settle window (the
    // "paused until you press SKIP" symptom). A fresh capture elsewhere simply
    // stops matching and scanning carries on.
    // Captures inside the leak zone of a strong skipped carrier (+-600 kHz)
    // keep the skip alive - they are mostly that carrier's own overload
    // leakage (CC_PeakSearch drops those). Only a capture well away from it
    // ends the skip.
    bool skipExact = false;
    if (ccSkipFreq != 0) {
        int32_t skDelta = (int32_t)resultFreq - (int32_t)ccSkipFreq;
        if (skDelta < 0) skDelta = -skDelta;
        if (skDelta > (int32_t)60000) {
            ccSkipFreq = 0;
            ccSkipStreak = 0;
        } else {
            skipExact = (skDelta <= CC_CONSISTENT_TOL);
        }
    }
    if (ccSkipFreq != 0 && skipExact) {
        ccLastHitCount = 0;
        ccLastHitFreq = 0;
        // SKIP = "skip this transmission": while the skipped carrier keeps
        // being captured its quiet window is refreshed (never shortened below
        // a longer window set by a hard-cap/silent release); once it has been
        // quiet for that long the skip expires and the next over is heard.
        // (It used to escalate per capture and BLOCK the channel for the whole
        // session after ~3 captures, i.e. ~1.5 s of an ongoing conversation.
        // Permanent blocking stays on SIDE2.)
        if (ccSkipMs < CC_SKIP_QUIET_MS)
            ccSkipMs = CC_SKIP_QUIET_MS;
        return;
    }

    // A fresh counter capture: keep the shown frequency alive. (It no longer
    // resets the VHF/UHF path dwell: a persistent capture that is rejected
    // right below - out of band, blocked, spur - pinned a dual-span preset
    // to one path forever, e.g. VHF never scanned under VHF+UHF / ALL. The
    // dwell restarts on every re-arm and is paused while locked.)
    ccAgeMs = 0;

    // A capture elsewhere ends the hard-cap escalation streak (Bug 2 fix).
    if (ccCapFreq != 0) {
        int32_t capDelta = (int32_t)resultFreq - (int32_t)ccCapFreq;
        if (capDelta < 0) capDelta = -capDelta;
        if (capDelta > CC_CONSISTENT_TOL) {
            ccCapFreq = 0;
            ccCapStreak = 0;
        }
    }

    if (resultFreq < 1400000u || resultFreq > 116000000u) {
        ccLastHitCount = 0;
        ccLastHitFreq = 0;
        CC_RestartCounter();
        return;
    }

    // Band filter: the RF frequency counter has no band of its own, so a strong
    // out-of-band signal would still be captured even with the LNA path set.
    // Reject anything outside the selected preset's range(s) so AIR/VHF/UHF/etc.
    // actually constrain what we lock onto. VHF+UHF has two disjoint sub-ranges.
    if (!CC_PresetInRange(ccPreset, resultFreq)) {
        ccLastHitCount = 0;
        ccLastHitFreq = 0;
        CC_RestartCounter();
        return;
    }

    // Hard quarantine: blocked earlier this session, or an FM broadcast image.
    // Both are real carriers we deliberately never tune to.
    //
    // The BK4819 counter additionally reports an internal artefact at exact
    // multiples of 13 MHz, which used to be rejected here on frequency alone.
    // That was far too blunt: it silently threw away legitimate channels that
    // happen to sit on such a boundary - 130.000 (airband), 143.000 (VHF),
    // 156.000 (marine) and 403.000/416.000/429.000/442.000/455.000/468.000
    // (UHF) all fall inside the shipped presets. The artefact is only
    // identifiable by there being no real carrier behind it, so it is now
    // re-checked against a live RSSI probe below instead of being discarded on
    // the strength of its digits.
    if (CC_IsBlocked(resultFreq) || CC_IsFmBroadcast(resultFreq)) {
        ccLastHitCount = 0;
        ccLastHitFreq = 0;
        // (No path switch here any more: on the VHF path a strong FM broadcast
        // station is captured almost every gate, and switching to UHF on each
        // one starved VHF+UHF / ALL of its VHF half. The timed dwell below
        // alternates the paths.)
        CC_RestartCounter();
        return;
    }

    // Require a couple of consistent captures to reject one-off spurs.
    int32_t delta = (int32_t)resultFreq - (int32_t)ccLastHitFreq;
    if (delta < 0) delta = -delta;
    if (delta <= CC_CONSISTENT_TOL) {
        ccLastHitCount++;
    } else {
        ccLastHitCount = 1;
    }
    ccLastHitFreq = resultFreq;

    if (ccLastHitCount < CC_CONSISTENT_HITS) {
        CC_RestartCounter();
        return;
    }

    ccLastHitCount = 0;

    // A frequency freshly recorded in the fail ledger is not worth re-verifying
    // every capture - park it as SEEN until its entry expires (10 s).
    // One failed verify is NOT enough: a weak station often measures just
    // under the gate on its first capture (key-up, fading) and used to be
    // ignored for 10 s. Give it a second chance; park only repeat failures.
    const int prevFail = CC_FailFind(resultFreq);
    if (prevFail >= 0 && ccFailLedger[prevFail].count >= 2) {
        ccCooldownMs = CC_VERIFY_COOLDOWN_MS;
        ccSeenFreq = resultFreq;
        ccLastHitFreq = 0;
        CC_RestartCounter();
        ccArmSettleMs = CC_ARM_SETTLE_MS_FAST;
        return;
    }

    // Strongest-first arbitration (user request): probe the capture cheaply and
    // defer it when a fresh, clearly stronger candidate is already waiting - the
    // strong carrier gets verified and locked first on its next capture.
    uint16_t probeRssi = CC_ProbeRssi(resultFreq);

    // A capture on an exact 13 MHz multiple is only the counter's own artefact
    // if nothing is actually there. Judge it on the probe, not on its digits, so
    // a real channel on such a boundary still opens (see the note above).
    const uint16_t artGate = CC_GateRssi(CC_IsAirbandForFreq(resultFreq));
    if ((resultFreq % 1300000u) == 0 && artGate != 0 &&
        probeRssi + CC_VERIFY_MARGIN < artGate) {
        ccLastHitCount = 0;
        ccLastHitFreq = 0;
        CC_RestartCounter();
        return;
    }

    // Move to the strongest nearby channel (see CC_PeakSearch). Done after the
    // artefact check (judged on the counted frequency itself).
    {
        ccSpotRssi = probeRssi;
        ccPeakRssi = 0;
        const uint32_t peakF = CC_PeakSearch(resultFreq, &probeRssi);
        if (peakF != resultFreq)
            ccPeakRssi = probeRssi;
        // The strongest point nearby is a blocked or SKIPped transmitter:
        // this capture is only its overload leakage - ignore it entirely
        // (otherwise every leak around a strong local carrier locks).
        int32_t skd = (int32_t)peakF - (int32_t)ccSkipFreq;
        if (skd < 0) skd = -skd;
        if (CC_IsBlocked(peakF) || (ccSkipFreq != 0 && skd <= (int32_t)CC_CONSISTENT_TOL)) {
            ccHintMsg = "LEAK - SKIP";
            ccHintMs  = 800;
            // leakage of the skipped carrier keeps its skip alive
            if (ccSkipFreq != 0 && skd <= (int32_t)CC_CONSISTENT_TOL && ccSkipMs < CC_SKIP_QUIET_MS)
                ccSkipMs = CC_SKIP_QUIET_MS;
            ccLastHitCount = 0;
            ccLastHitFreq  = 0;
            ccCooldownMs   = CC_VERIFY_COOLDOWN_MS;
            CC_RestartCounter();
            ccArmSettleMs  = CC_ARM_SETTLE_MS_FAST;
            return;
        }
        resultFreq = peakF;
    }

    // A stronger carrier elsewhere takes over before we listen (weak FM).
    if (!CC_IsAirbandForFreq(resultFreq) && probeRssi < CC_WEAK_LOCK_RSSI) {
        uint32_t nf;
        uint16_t nr;
        if (CC_PeekStronger(resultFreq, probeRssi, &nf, &nr)) {
            ccHintMsg  = "STRONGER";
            ccHintMs   = 1000;
            ccSpotRssi = nr;
            ccPeakRssi = 0;
            const uint32_t pk = CC_PeakSearch(nf, &nr);
            if (pk != nf) ccPeakRssi = nr;
            if (CC_IsBlocked(pk)) {               // its peak is a blocked carrier
                ccLastHitCount = 0;
                ccLastHitFreq  = 0;
                ccCooldownMs   = CC_VERIFY_COOLDOWN_MS;
                CC_RestartCounter();
                return;
            }
            resultFreq = pk;
        }
        probeRssi = nr;
    }

    // Record every counter capture that survives the filters so the scrollable
    // list shows what the scanner actually hears, not just locked carriers.
    // While the user is browsing the list (view != 0) recording pauses so the
    // on-screen entry does not shift under them; EXIT returns to live view.
    if (ccDiscoveryView == 0) CC_Discover(resultFreq, probeRssi);

    if (ccDefMs > 0 && ccDefFreq != 0 && ccDefFreq != resultFreq &&
        ccDefRssi >= (uint16_t)(probeRssi + CC_DEFER_MARGIN)) {
        // Weaker hit: park as SEEN and let the counter keep alternating.
        ccCooldownMs = CC_VERIFY_COOLDOWN_MS;
        ccSeenFreq = resultFreq;
        ccLastHitFreq = 0;
        CC_RestartCounter();
        ccArmSettleMs = CC_ARM_SETTLE_MS_FAST;
        return;
    }
    if (ccDefFreq == 0 || ccDefFreq == resultFreq ||
        probeRssi + CC_DEFER_MARGIN >= ccDefRssi) {
        ccDefFreq = resultFreq;
        ccDefRssi = probeRssi;
        ccDefMs   = CC_DEFER_FRESH_MS;
    }

    if (!CC_Verify(&resultFreq, probeRssi)) {
        // Failed to confirm: back off briefly and restart the counter. Do not
        // stay pinned on this frequency. Remember it as a merely "SEEN"
        // frequency (detected by the counter but not strong enough to tune
        // into and listen to), which the UI shows distinctly.
        ccCooldownMs = CC_VERIFY_COOLDOWN_MS;
        ccSeenFreq = resultFreq;
        ccLastHitFreq = 0;

        // Escape logic: the same frequency failing over and over is either a
        // spur on the current LNA path (spans-both presets) or noise at the
        // capture gate. Ledger per frequency: toggle the path on the 2nd fail
        // of an entry, auto-block on the 3rd - two spurs on two paths escalate
        // independently instead of resetting each other's streak.
        int fi = CC_FailFind(resultFreq);
        if (fi >= 0) {
            ccFailLedger[fi].count++;
        } else {
            int slot = -1;
            for (unsigned i = 0; i < CC_FAIL_LEDGER_N; i++) {
                if (ccFailLedger[i].ms == 0) { slot = (int)i; break; }
            }
            if (slot < 0)
                slot = 0; // ledger full: overwrite the oldest slot
            ccFailLedger[slot].freq  = resultFreq;
            ccFailLedger[slot].count = 1;
            ccFailLedger[slot].ms    = CC_FAIL_LEDGER_MS;
            fi = slot;
        }
        // Auto-block only what is really at noise level (counter artefacts /
        // spurs); a weak but real carrier must never be blocked for the session.
        const uint16_t fbGate = CC_GateRssi(CC_IsAirbandForFreq(resultFreq));
        if (ccFailLedger[fi].count >= CC_FAIL_AUTOBLOCK &&
            fbGate != 0 && probeRssi + CC_VERIFY_MARGIN < fbGate) {
            CC_Block(resultFreq);
            ccHintMsg = "BLOCKED";
            ccHintMs  = 1000;
            CC_FailRemove(fi);
        }

        // The deferral pointed at this failed frequency: drop it so a fresh
        // candidate can win instead of a stale ghost.
        if (ccDefFreq == resultFreq) {
            ccDefFreq = 0;
            ccDefRssi = 0;
            ccDefMs = 0;
        }

        CC_RestartCounter();
        // The stale-latch snapshot taken by the restart is exactly this failed
        // frequency, so re-reads of it are ignored anyway: use only the fast
        // cold window instead of the full gate settle. A persistent noise
        // carrier sitting on the capture gate no longer costs a 0.4-1.6 s
        // pause per verify attempt - the sweep stays responsive.
        ccArmSettleMs = CC_ARM_SETTLE_MS_FAST;
        return;
    }

    // Confirmed. Hold on it. (Streaks and the deferral were for candidates
    // that failed - a real lock clears them.)
    CC_FailRemove(CC_FailFind(resultFreq));
    ccDefFreq = 0;
    ccDefRssi = 0;
    ccDefMs = 0;
    CC_LockOn(resultFreq);
}

static void CC_Release(void)
{
    CC_OpenAudio(false);
    ccSpecValid = false;           // back to the normal Close Call screen
    // The stale counter latch that used to re-lock the just-released frequency
    // is already handled by the ccArmSettleMs cold window after every re-arm, so
    // no per-frequency cooldown is kept here: back-and-forth traffic on the same
    // channel must re-open immediately when the carrier keys up again.
    ccLocked = false;
    ccLockMs = 0;
    ccWeakSlices = 0;
    ccGoneMs = 0;
    ccSilentMs = 0;
    ccPathDwellMs = 0;
    ccQualifyMs = 0;
    ccLogged = false;
}

static void CC_SaveConfig(void)
{
    CC_SavePersisted();
    SETTINGS_SaveSettings();
    SPECTRUM_SaveParams();
}

// Live minimum-dBm adjustment from the UP/DOWN keys (1 dB per step, held keys
// repeat). Raising it makes the radio ignore weaker signals; lowering it lets
// weaker signals through (never closer than 3 dB to the noise floor). The new value takes effect
// immediately, but is only written to flash once the user stops pressing (see
// ccThrSaveMs) so a held key cannot wear the EEPROM.
static void CC_AdjustThreshold(int8_t dir)
{
    // UP/DOWN = the radio's squelch level (as menu Sql), 1..9
    int8_t lvl = (int8_t)gEeprom.SQUELCH_LEVEL + dir;
    if (lvl < 1) lvl = 1;
    if (lvl > 9) lvl = 9;
    gEeprom.SQUELCH_LEVEL = (uint8_t)lvl;
    RADIO_ConfigureSquelchAndOutputPower(&gEeprom.VfoInfo[0]);
    RADIO_ConfigureSquelchAndOutputPower(&gEeprom.VfoInfo[1]);
    gFlagReconfigureVfos = true;

    CC_SquelchFromConfig();
    if (ccLocked) CC_OpenAudio(true);
    ccThrDirty  = true;
    ccThrSaveMs = CC_THRESH_SAVE_DELAY_MS;

    ccThrHintMs = 1200;     // show the transient threshold overlay for ~1.2 s
}

// Flash any pending threshold change once the user has stopped pressing. Called
// from the main loop every 20 ms and once more when the screen is left, so a
// change is never lost on the way out.
static void CC_FlushThresholdSave(void)
{
    if (!ccThrDirty || ccThrSaveMs > 0) return;
    ccThrDirty = false;
    CC_SaveConfig();
}

// ============================================================
// Rendering
// ============================================================
static void CC_FormatFreq(char *buf, size_t len, uint32_t f)
{
    // f is in 10 Hz units: MHz with 5 decimals (10 Hz resolution). The old
    // "%04u" padding showed 446.00625 as "446.0625" (any x.0xxxx MHz).
    snprintf(buf, len, "%u.%05u", (unsigned)(f / 100000u), (unsigned)(f % 100000u));
}

static void CC_Render(void)
{
    char line[24];
    UI_DisplayClear();


    const char *presetName = ccPresets[ccPreset].name;
    const bool browsing = (ccDiscoveryView > 0 && ccDiscoveryView <= ccDiscoveryCount);

    // Peak search running, or listening to what it found: spectrum view
    if (!browsing && ccSpecValid && (ccPeakBusy || ccLocked)) {
        CC_RenderSpectrum();
        return;
    }

    // ---- Row 0: band (left) + state (right, bold) ------------------------
    if (browsing) {
        CC_FormatFreq(line, sizeof(line), ccDiscovery[ccDiscoveryView - 1]);
        snprintf(line + strlen(line), sizeof(line) - strlen(line), "  %u/%u",
                 (unsigned)ccDiscoveryView, (unsigned)ccDiscoveryCount);
        UI_PrintStringSmallNormal(line, 0, 0, 0);
    } else {
        UI_PrintStringSmallNormal(presetName, 0, 0, 0);
        //  RX   = someone is talking (speaker open)
        //  WAIT = over ended, holding (muted) for the reply
        //  WEAK = carrier there but too weak to hear (AM gate)
        //  SEEN = detected, not strong enough to lock
        //  SCAN = searching
        const char *st;
        if (ccPeakBusy)           st = "TUNE";
        else if (ccLocked)        st = (ccGoneMs > 0) ? "WAIT" : (ccSilentMs > 0) ? "WEAK" : "RX";
        else if (ccSeenFreq != 0) st = "SEEN";
        else                      st = "SCAN";
        CC_PrintSmallBoldRight(st, 128);
        if (ccDimLevel == 3)   // backlight forced always-on (F key)
            UI_PrintStringSmallNormal("*", 80, 0, 0);
    }

    // ---- Row 1: level at which it was spotted, and after FIND PEAK ------
    //   "SPOT -95dBm"              counted frequency only
    //   "SPOT -95  PEAK -78dBm"    moved to a stronger channel
    if (!browsing && ccSpotRssi != 0 && (ccLocked || ccPeakBusy || ccSeenFreq != 0)) {
        const int spot = (int)(ccSpotRssi >> 1) - 160;
        if (ccPeakRssi != 0)
            snprintf(line, sizeof(line), "SP%d PEAK%ddBm", spot, (int)(ccPeakRssi >> 1) - 160);
        else
            snprintf(line, sizeof(line), "SPOT %ddBm", spot);
        UI_PrintStringSmallNormal(line, 0, 0, 1);
    }

    // ---- Rows 2-3: big frequency ----------------------------------------
    uint32_t shown;
    if (browsing)       shown = ccDiscovery[ccDiscoveryView - 1];
    else if (ccLocked)  shown = ccFoundFreq;
    else                shown = (ccLastHitFreq != 0) ? ccLastHitFreq : ccSeenFreq;
    if (shown != 0) {
        char freqLine[16];
        CC_FormatFreq(freqLine, sizeof(freqLine), shown);
        UI_DisplayFrequency(freqLine, 0, 2, false);
    } else {
        UI_PrintStringSmallNormal("SCANNING...", 0, 0, 2);
    }

    // ---- Row 4: dBm + signal bar -----------------------------------------
    uint16_t shownRssi = 0;
    if (browsing)       shownRssi = ccDiscoveryRssi[ccDiscoveryView - 1];
    else if (ccLocked)  shownRssi = ccRssiAvg ? ccRssiAvg : ccRssi;
    else                shownRssi = ccLiveRssi;
    if (ccPeakBusy && !browsing) {
        // row 4 shows the channel being measured right now
        char pf[16];
        CC_FormatFreq(pf, sizeof(pf), ccPeakProbeF);
        snprintf(line, sizeof(line), "@%s", pf);
        UI_PrintStringSmallNormal(line, 0, 0, 4);
    } else if (shownRssi != 0) {
        const int dbm = (int)(shownRssi >> 1) - 160;
        snprintf(line, sizeof(line), "%ddBm", dbm);
        UI_PrintStringSmallNormal(line, 0, 0, 4);
        // bar: -130 dBm (empty) .. -50 dBm (full) over x = 50..127
        int w = (dbm + 130) * 77 / 80;
        if (w < 0) w = 0;
        if (w > 77) w = 77;
        for (int x = 0; x < w; x++)
            gFrameBuffer[4][50 + x] = (x % 3 == 2) ? 0x00 : 0x3C;
    }

    // ---- Row 5: hint, or what we are hearing -----------------------------
    if (ccPeakBusy && !browsing) {
        // searching the strongest channel around the capture
        UI_PrintStringSmallNormal("FINDING PEAK", 0, 0, 5);
    } else if (ccHintMs > 0 && ccHintMsg) {
        UI_PrintStringSmallNormal((char *)ccHintMsg, 0, 0, 5);
    } else if (ccLocked && !browsing) {
        char id[16] = "";
        const uint32_t f = ccFoundFreq;
        if (CC_IsAirbandForFreq(f)) {
            snprintf(id, sizeof(id), "AIR AM");
        } else if (f >= 44600000u && f <= 44620000u) {
            // PMR446: 446.00625 + n * 12.5 kHz
            const int32_t d = (int32_t)f - 44600625;
            const int32_t n = (d + 625) / 1250;
            if (n >= 0 && n < 16) snprintf(id, sizeof(id), "PMR %d", (int)n + 1);
            else                  snprintf(id, sizeof(id), "PMR FM");
        } else {
            snprintf(id, sizeof(id), "FM");
        }
        // tone found during the hold
        if (ccToneType == CC_LOG_TONE_CTCSS && ccToneCode < 50) {
            const uint16_t t = CTCSS_Options[ccToneCode];
            snprintf(id + strlen(id), sizeof(id) - strlen(id), " %u.%u",
                     (unsigned)(t / 10), (unsigned)(t % 10));
        } else if (ccToneType == CC_LOG_TONE_DCS && ccToneCode < 104) {
            snprintf(id + strlen(id), sizeof(id) - strlen(id), " D%03o",
                     (unsigned)DCS_Options[ccToneCode]);
        }
        // hold time, right aligned; FM also shows the chip noise meter
        // (N.. = REG_65: low = clean carrier, > 60 = static/digital)
        if (!CC_IsAirbandForFreq(f) && ccFmNoise)
            snprintf(line, sizeof(line), "N%u %lus", (unsigned)ccFmNoise,
                     (unsigned long)(ccLockMs / 1000u));
        else
            snprintf(line, sizeof(line), "%lus", (unsigned long)(ccLockMs / 1000u));
        const uint8_t w = (uint8_t)(strlen(line) * 7);
        if ((uint16_t)strlen(id) * 7u + w < 128u)
            UI_PrintStringSmallNormal(id, 0, 0, 5);
        UI_PrintStringSmallNormal(line, (uint8_t)(128 - w), 0, 5);
    }

    // Row 6 (bottom) always shows the current DynSQL capture threshold, like
    // the vendor status row: D<n>, or DYN while 50 = OFF. It shows the DSQL
    // popup form briefly while adjusted.
    // The gate is never closer than 3 dB to the tracked noise floor: when that
    // floor margin is what decides, show it ("-96>-86dBm"), otherwise a
    // setting below the noise looked as if it did nothing.
    const int effDbm = (int)(CC_GateRssi(CC_IsAirband()) >> 1) - 160;
    const int sqlDbm = (int)CC_SqlDbm(CC_IsAirband());
    const unsigned lvl = gEeprom.SQUELCH_LEVEL;
    if (ccThrHintMs > 0)
        snprintf(line, sizeof(line), "SQL%u %ddBm<", lvl, sqlDbm);
    else if (effDbm > sqlDbm)
        snprintf(line, sizeof(line), "SQL%u>%ddBm", lvl, effDbm);   // floor decides
    else
        snprintf(line, sizeof(line), "SQL%u %ddBm", lvl, sqlDbm);
    UI_PrintStringSmallNormal(line, 0, 0, 6);

    // Row 6 right: what is being received/scanned right now.
    //   locked   -> demodulation of the carrier ("AM" / "FM")
    //   scanning -> the preset's range, or for VHF+UHF / ALL the half that
    //               the counter is currently on ("VHF 118-280" / "UHF 280-470")
    {
        char info[16];
        if (ccLocked)
            snprintf(info, sizeof(info), "%s", CC_IsAirbandForFreq(ccFoundFreq) ? "AM" : "FM");
        // dual presets alternate the path every ~0.3-0.5 s: show both
        else if (ccPreset == CC_PRESET_VUHF)
            snprintf(info, sizeof(info), "%s", ccFirstUHF ? "VHF+[UHF]" : "[VHF]+UHF");
        else if (CC_PresetSpansBoth(ccPreset))
            snprintf(info, sizeof(info), "%s", "118-470");
        else
            snprintf(info, sizeof(info), "%lu-%lu",
                     (unsigned long)(ccPresets[ccPreset].start / 100000u),
                     (unsigned long)(ccPresets[ccPreset].stop / 100000u));
        const uint8_t w = (uint8_t)(strlen(info) * 7);
        UI_PrintStringSmallNormal(info, (uint8_t)(w < 128 ? 128 - w : 0), 0, 6);
    }

    ST7565_BlitFullScreen();
}

// Full-screen band picker, opened with MENU. Shows a scrollable list with the
// highlighted row selected. UP/DOWN move, MENU or PTT confirm, EXIT cancels.
static void CC_RenderMenu(void)
{
    char line[24];
    UI_DisplayClear();
    // Title doubles as a scroll/position indicator: "SELECT BAND n/N".
    snprintf(line, sizeof(line), "SELECT BAND %u/%u",
             (unsigned)(ccMenuSel + 1), (unsigned)CC_PRESET_COUNT);
    UI_PrintStringSmallBold(line, 0, 0, 0);

    // Center the visible window on the highlighted entry. Only 6 content rows
    // (framebuffer rows 1..6) exist below the title; row 7 is out of bounds.
    uint8_t first = 0;
    if (ccMenuSel >= CC_MENU_VISIBLE) first = ccMenuSel - (CC_MENU_VISIBLE - 1);

    for (uint8_t row = 0; row < CC_MENU_VISIBLE; row++) {
        uint8_t p = first + row;
        if (p >= CC_PRESET_COUNT) break;
        if (p == ccMenuSel) {
            snprintf(line, sizeof(line), ">%s", ccPresets[p].name);
            UI_PrintStringSmallBold(line, 0, 0, (uint8_t)(row + 1));
        } else {
            snprintf(line, sizeof(line), " %s", ccPresets[p].name);
            UI_PrintStringSmallNormal(line, 0, 0, (uint8_t)(row + 1));
        }
    }

    ST7565_BlitFullScreen();
}

// Tone-history list (opened with KEY_1). Newest first. Each row shows the MHz,
// the CTCSS/DCS tone and the talk-back frequency. UP/DOWN scroll, EXIT back.
static void CC_RenderLog(void)
{
    char line[24];
    UI_DisplayClear();

    snprintf(line, sizeof(line), "HITS %u/%u", (unsigned)(ccLogCount == 0 ? 0 : ccLogSel + 1),
             (unsigned)ccLogCount);
    UI_PrintStringSmallBold(line, 0, 0, 0);

    if (ccLogCount == 0) {
        UI_PrintStringSmallNormal("NO HITS YET", 0, 0, 3);
        ST7565_BlitFullScreen();
        return;
    }

    // Three entries per screen (2 small rows each), newest at the top window.
    uint8_t first = 0;
    if (ccLogSel >= 3) first = ccLogSel - 2;

    for (uint8_t row = 0; row < 3; row++) {
        uint8_t idx = first + row;
        if (idx >= ccLogCount) break;
        cc_log_entry_t e;
        CC_LogRead(idx, &e);

        char freq[16];
        CC_FormatFreq(freq, sizeof(freq), e.freq);
        snprintf(line, sizeof(line), "%c%s", (idx == ccLogSel) ? '>' : ' ', freq);
        if (idx == ccLogSel) UI_PrintStringSmallBold(line, 0, 0, (uint8_t)(1 + row * 2));
        else                 UI_PrintStringSmallNormal(line, 0, 0, (uint8_t)(1 + row * 2));

        char tone[8];
        CC_ToneText(tone, sizeof(tone), e.toneType, e.toneCode);
        char tb[16];
        CC_FormatFreq(tb, sizeof(tb), e.talkback);
        if (tone[0]) {
            snprintf(line, sizeof(line), " %s  TX %s", tone, tb);
        } else {
            snprintf(line, sizeof(line), " TX %s", tb);
        }
        UI_PrintStringSmallNormal(line, 0, 0, (uint8_t)(2 + row * 2));
    }

    ST7565_BlitFullScreen();
}

// ============================================================
// Key handling
// ============================================================
static void CC_SetPreset(uint8_t p)
{
    if (p >= CC_PRESET_COUNT) p = 0;
    ccPreset = p;
    // Persist the chosen band (and current threshold) so it survives a power cycle.
    CC_SaveConfig();
    // Lock the LNA path to the selected band; combined presets alternate each sweep.
    ccFirstUHF = CC_PresetSpansBoth(ccPreset) ? !ccFirstUHF : (ccPresets[ccPreset].start >= 28000000u);
    CC_Release();
    ccLastHitCount = 0;
    ccLastHitFreq = 0;   // don't let a stale old-band frequency block the first new-band hit
    CC_ArmScan();
}

static void CC_HandleDiscovery(int8_t dir)
{
    if (ccDiscoveryCount == 0) return;
    if (ccDiscoveryView == 0) {
        ccDiscoveryView = (dir > 0) ? 1 : ccDiscoveryCount;
    } else {
        int8_t v = (int8_t)ccDiscoveryView + dir;
        if (v < 1) v = ccDiscoveryCount;
        if (v > ccDiscoveryCount) v = 1;
        ccDiscoveryView = (uint8_t)v;
    }
    // NOTE: deliberately do NOT write the browsed entry into ccFoundFreq. Every
    // consumer of ccFoundFreq (hold/release logic, AM servo,
    // hit logging and the exit-time VFO save) means "the frequency we actually
    // locked", and copying a browse cursor in there made Close Call persist a
    // never-verified channel into the VFO when the user exited while browsing.
    // CC_Render already reads ccDiscovery[] directly for the browse display, and
    // CC_Discover clears ccDiscoveryView whenever a new lock replaces the list.
}

// Apply the current dim level to the backlight and restart the idle timer.
static void CC_ApplyDim(void)
{
    switch (ccDimLevel) {
        case 0:
        case 3:  BACKLIGHT_SetBrightness(gEeprom.BACKLIGHT_MAX); break;
        case 1:  BACKLIGHT_SetBrightness(CC_HALF_BRIGHTNESS);    break;
        default: BACKLIGHT_SetBrightness(gEeprom.BACKLIGHT_MIN); break;
    }
    ccDimMs = 0;
}

// F key: cycle full -> half -> off -> always-on -> full.
static void CC_CycleBacklight(void)
{
    ccDimLevel = (uint8_t)((ccDimLevel + 1) % 4);
    CC_ApplyDim();
}

// Returns false when the screen should exit.
static bool CC_HandleKey(KEY_Code_t Key, bool bKeyPressed, bool bKeyHeld)
{
    (void)bKeyHeld;
    if (!bKeyPressed) return true;

    // Tone-history list has its own key map while open.
    if (ccLogView) {
        switch (Key) {
            case KEY_UP:
                if (ccLogCount > 0) {
                    ccLogSel = (uint8_t)((ccLogSel + ccLogCount - 1) % ccLogCount);
                }
                break;
            case KEY_DOWN:
                if (ccLogCount > 0) {
                    ccLogSel = (uint8_t)((ccLogSel + 1) % ccLogCount);
                }
                break;
            case KEY_EXIT:
            case KEY_STAR:
            case KEY_1:
                ccLogView = false;
                break;
            default:
                break;
        }
        return true;
    }

    // Band picker has its own key map while open.
    if (ccMenuOpen) {        switch (Key) {
            case KEY_UP:
                ccMenuSel = (uint8_t)((ccMenuSel + CC_PRESET_COUNT - 1) % CC_PRESET_COUNT);
                break;
            case KEY_DOWN:
                ccMenuSel = (uint8_t)((ccMenuSel + 1) % CC_PRESET_COUNT);
                break;
            case KEY_MENU:
            case KEY_PTT:
                ccMenuOpen = false;
                CC_SetPreset(ccMenuSel);
                break;
            case KEY_EXIT:
                ccMenuOpen = false;
                break;
            default:
                break;
        }
        return true;
    }

    switch (Key) {
        case KEY_EXIT:
            CC_Release();
            ccRunning = false;
            return false;

        case KEY_MENU:
            // Open the full-screen band picker, starting on the current band.
            ccMenuOpen = true;
            ccMenuSel = ccPreset;
            break;

        case KEY_STAR:
            // Jump straight back to live scanning and clear the browse view.
            ccDiscoveryView = 0;
            CC_Release();
            ccLastHitCount = 0;
            CC_ArmScan();
            break;

        case KEY_UP:
            // Live adjust the squelch threshold: raise it (ignore weaker signals).
            CC_AdjustThreshold(+1);
            break;

        case KEY_DOWN:
            // Live adjust the squelch threshold: lower it (allow weaker signals).
            CC_AdjustThreshold(-1);
            break;

        case KEY_2:
            CC_HandleDiscovery(+1);
            break;

        case KEY_0:
            // Tone squelch: only play a lock while its CTCSS/DCS is present
            ccToneSql = !ccToneSql;
            ccHintMsg = ccToneSql ? "TONE SQL ON" : "TONE SQL OFF";
            ccHintMs  = 1200;
            break;

        case KEY_8:
            CC_HandleDiscovery(-1);
            break;

        case KEY_1:
            // Open the tone-history list (newest first).
            if (ccLogCount > 0) {
                ccLogView = true;
                ccLogSel  = 0;
            } else {
                ccHintMsg = "NO HITS";
                ccHintMs  = 800;
            }
            break;

        case KEY_3:
        case KEY_PTT:
            // SKIP: not this one - release the current hold and immediately
            // resume scanning without adding it to any list. PTT does the same
            // (TX is disabled in this build, so PTT is repurposed to skip).
            ccDiscoveryView = 0;
            // not locked: the frequency on screen (last hit, else SEEN one);
            // ccLastHitFreq alone is zeroed on most paths, so SKIP often did nothing
            ccSkipFreq = ccLocked ? ccFoundFreq : (ccLastHitFreq ? ccLastHitFreq : ccSeenFreq);
            ccSkipMs = CC_SKIP_QUIET_MS;
            CC_Release();
            ccLastHitCount = 0;
            ccHintMsg = "SKIP";
            ccHintMs = 800;
            CC_ArmScan();
            break;

        case KEY_9:
            // Clear the temporary block list.
            ccBlockedCount = 0;
            ccHintMsg = "BLK CLEAR";
            ccHintMs = 800;
            break;

        case KEY_SIDE2:
            // BLOCK: never re-capture the shown/locked frequency again (also
            // after power-off; same list as SIDE1 in the scans), resume scanning.
            {
                uint32_t f = (ccDiscoveryView > 0 && ccDiscoveryView <= ccDiscoveryCount)
                                 ? ccDiscovery[ccDiscoveryView - 1]
                                 : (ccLocked ? ccFoundFreq : (ccLastHitFreq ? ccLastHitFreq : ccSeenFreq));
                if (f != 0) {
                    CC_Block(f);
                    SPECTRUM_AddUserBlock(f);   // permanent, shared with the scans
                    ccHintMsg = "BLOCKED";
                    ccHintMs = 800;
                    if (ccLocked && f == ccFoundFreq) CC_Release();
                    ccDiscoveryView = 0;
                    ccLastHitCount = 0;
                    CC_ArmScan();
                }
            }
            break;

        case KEY_F:
            // Cycle the screen backlight: full -> half -> off -> full.
            CC_CycleBacklight();
            break;

        default:
            break;
    }
    return true;
}

// ============================================================
// Main entry
// ============================================================
void APP_RunCloseCall(void)
{
    if (ccRunning) return;
    ccRunning = true;
    ccHandedOff = false;

    // Preserve whatever the main app was doing.
    GUI_DisplayType_t previousScreen = gScreenToDisplay;

    // Snapshot the user's VFO: a lock reprograms it in RAM for the CC audio
    // path; on exit the main screen must return to the user's own frequency.
    const uint8_t  savedVfoIdx    = gEeprom.TX_VFO;
    const VFO_Info_t savedVfo     = gEeprom.VfoInfo[savedVfoIdx];
    const uint16_t savedScreenCh  = gEeprom.ScreenChannel;
    const uint16_t savedMrCh      = gEeprom.MrChannel;
    const uint16_t savedFreqCh    = gEeprom.FreqChannel;

    // Restore the persisted band preset and threshold.
    CC_LoadPersisted();

    // Enter a deterministic receive state.
    ccFirstUHF = CC_PresetSpansBoth(ccPreset) ? true : (ccPresets[ccPreset].start >= 28000000u);

    // Full reset of the scan state. There is no resume entry anymore: the lock
    // hold now lives entirely inside the loop below, so every entry starts a
    // fresh scanning session (discovery/log/blocked RAM state is kept where it
    // makes sense; discovery view and menu start closed).
    ccLocked = false;
    ccWeakSlices = 0;
    ccLockMs = 0;
    ccDiscoveryView = 0;
    ccBlockedCount = 0;
    ccDiscoveryCount = 0;
    ccLastHitCount = 0;
    ccLastHitFreq = 0;
    ccSeenFreq = 0;
    ccGoneMs = 0;
    ccAgeMs = CC_SHOWN_TIMEOUT_MS;   // start blank until the first real hit
    ccThrHintMs = 0;
    ccHintMsg = 0;
    ccHintMs = 0;
    ccCooldownMs = 0;
    ccSilentMs = 0;
    ccLiveRssi = 0;
    ccAirFloor    = 0;
    ccFmFloor     = 0;
    ccAirSweeping      = false;
    ccAirSweepNext     = 0;
    ccAirSweepBestF    = 0;
    ccAirSweepBestRssi = 0;
    ccAirSweepQuietMs  = 0;
    memset(ccFailLedger, 0, sizeof(ccFailLedger));
    ccSkipStreak = 0;
    ccSkipFreq = 0;
    ccSkipMs = 0;
    ccSpotRssi = 0;
    ccPeakRssi = 0;
    ccStaleMatchStreak = 0;
    ccCapFreq = 0;
    ccCapStreak = 0;
    ccStaleFires = 0;
    ccPathDwellMs = 0;
    ccDefFreq = 0;
    ccDefRssi = 0;
    ccDefMs = 0;
    ccTuned = false;
    ccThrDirty = false;
    ccThrSaveMs = 0;
    ccMenuOpen = false;
    ccMenuSel = ccPreset;

    // Tone history: load the persisted ring and reset per-lock tone state.
    ccLogView = false;
    ccLogSel = 0;
    ccQualifyMs = 0;
    ccLogged = false;
    ccToneType = CC_LOG_TONE_NONE;
    ccToneCode = 0;
    // Give the CTCSS/DCS detector a settling window before the first poll of the
    // hold, otherwise the very first slice reads an un-settled detector and can
    // latch a bogus tone onto the hit that gets logged.
    ccTonePeekMs = CC_TONE_PEEK_MS;
    CC_LogLoad();

    // Start at full brightness and arm the two-stage auto-dim timer.
    ccDimLevel = 0;
    CC_ApplyDim();
    BACKLIGHT_Update();

    // The capture threshold is the Close Call minimum dBm (UP/DOWN adjusts it,
    // persisted in the CC params record, see SPECTRUM_GateRaw).
    CC_SquelchFromConfig();

    CC_OpenAudio(false);
    CC_ArmScan();

    uint32_t displayTimer = 0;
    // A key still held from the entry (PTT / MENU that opened Close Call)
    // must not fire as a fresh press (PTT = SKIP) on the first loop pass.
    KEY_Code_t lastKey = KEYBOARD_GetKey();
    uint16_t   holdCounter = 0;

    while (ccRunning) {
        KEY_Code_t Key = KEYBOARD_GetKey();

        if (Key == KEY_INVALID) {
            // Release: reset the edge detector so the next press is a new event.
            lastKey = KEY_INVALID;
            holdCounter = 0;
        } else if (Key != lastKey) {
            // New press. Fire once. UP/DOWN may auto-repeat after a hold delay.
            lastKey = Key;
            holdCounter = 0;
            if (!CC_HandleKey(Key, true, false)) break;
        } else {
            // Same key still held. Only UP/DOWN auto-repeat, and only after the
            // initial hold delay, then at a fixed interval - this prevents a
            // single tap from being seen as many rapid presses.
            if (Key == KEY_UP || Key == KEY_DOWN) {
                if (holdCounter < CC_KEY_REPEAT_DELAY) {
                    holdCounter++;
                } else {
                    holdCounter = CC_KEY_REPEAT_DELAY - CC_KEY_REPEAT_INTERVAL;
                    if (!CC_HandleKey(Key, true, true)) break;
                }
            }
        }

        if (ccCooldownMs >= 20) ccCooldownMs -= 20; else ccCooldownMs = 0;
        if (ccArmSettleMs >= 20) ccArmSettleMs -= 20; else ccArmSettleMs = 0;
        if (!ccLocked && ccPreset != CC_PRESET_AIR) {   // AIR scans by sweep, not counter
            ccNoResultMs += 20;
            if (ccNoResultMs >= CC_NO_RESULT_REARM_MS) {
                ccNoResultMs = 0;
                CC_RestartCounter();
            }
        } else {
            ccNoResultMs = 0;
        }
        // A SKIP expires when its quiet window runs out without being refreshed
        // by the carrier (re-captures / leakage refresh it). Before, the
        // window was counted down but never acted on: a skipped channel stayed
        // ignored for the whole session.
        if (ccSkipMs >= 20) {
            ccSkipMs -= 20;
        } else if (ccSkipMs != 0 || ccSkipFreq != 0) {
            ccSkipMs = 0;
            ccSkipFreq = 0;
            ccSkipStreak = 0;
        }
        if (ccDefMs >= 20) ccDefMs -= 20; else ccDefMs = 0;
        // Deferred threshold flash write: only once the user has stopped pressing.
        if (ccThrSaveMs >= 20) {
            ccThrSaveMs -= 20;
        } else {
            ccThrSaveMs = 0;
            CC_FlushThresholdSave();
        }
        // Band rotation guarantee for dual-span presets: left alone, every
        // restart path keeps the current LNA path, so one busy band can circle
        // forever while the other side never gets a pass. Force a path switch
        // when the last capture is this old (capture-safe: not while locked,
        // settled windows restart the dwell via CC_RestartCounter's arming).
        // Pure time on the current path: restarts (each rejected capture
        // re-arms the counter) no longer reset it, otherwise a path with a
        // constant rejected capture (FM broadcast on VHF) would never hand
        // over - or never get its turn.
        if (!ccLocked && CC_PresetSpansBoth(ccPreset)) {
            static bool lastPathUHF = false;
            if (ccFirstUHF != lastPathUHF) {
                lastPathUHF   = ccFirstUHF;
                ccPathDwellMs = 0;
            }
            ccPathDwellMs += 20;
            if (ccPathDwellMs >= (ccFirstUHF ? CC_PATH_DWELL_UHF_MS : CC_PATH_DWELL_VHF_MS)) {
                ccPathDwellMs = 0;
                ccFirstUHF = !ccFirstUHF;
                lastPathUHF = ccFirstUHF;
                CC_RestartCounter();
            }
        }
        for (unsigned li = 0; li < CC_FAIL_LEDGER_N; li++) {
            if (ccFailLedger[li].ms >= 20) {
                ccFailLedger[li].ms -= 20;
            } else if (ccFailLedger[li].ms != 0) {
                ccFailLedger[li].ms = 0;
                ccFailLedger[li].freq = 0;
                ccFailLedger[li].count = 0;
            }
        }

        // Live signal sample for the dBm row: the raw REG_67 reading of whatever
        // the radio is currently tuned to (counter freq while scanning, carrier
        // while holding).
        ccLiveRssi = BK4819_GetRSSI();

        // Age the displayed frequency. Any fresh counter hit or an active lock
        // resets it (see CC_ProcessResult); once it exceeds CC_SHOWN_TIMEOUT_MS
        // with no signal the shown MHz is blanked.
        if (ccAgeMs < 0xFFFFu) ccAgeMs += 20;

        // Backlight: any key activity (a new press or a key still held) wakes the
        // screen to full brightness and restarts the idle timer, so the display
        // never dims while the user is pressing buttons. Auto-dim only advances
        // during true idle, then two-stage: full -> half -> off.
        BACKLIGHT_Update();
        if (Key != KEY_INVALID) {
            if (ccDimLevel != 0) CC_ApplyDim();
            else ccDimMs = 0;
        } else {
            ccDimMs += 20;
            if (ccDimLevel == 0 && ccDimMs >= CC_DIM1_MS) {
                ccDimLevel = 1;
                CC_ApplyDim();
            } else if (ccDimLevel == 1 && ccDimMs >= CC_DIM2_MS) {
                ccDimLevel = 2;
                CC_ApplyDim();
            }
        }

        // While the band picker is open, pause capture/hold and just draw the list.
        if (ccLogView) {
            displayTimer += 20;
            if (displayTimer >= 150) {
                displayTimer = 0;
                CC_RenderLog();
            }
            SYSTEM_DelayMs(20);
            continue;
        }

        // While the band picker is open, pause capture/hold and just draw the list.
        if (ccMenuOpen) {
            displayTimer += 20;
            if (displayTimer >= 150) {
                displayTimer = 0;
                CC_RenderMenu();
            }
            SYSTEM_DelayMs(20);
            continue;
        }

        if (!ccLocked) {
            // Poll the hardware counter (chip gates a capture over 0.2/0.4 s).
            // On airband the counter is a strong-signal detector; when it stays
            // quiet, fall back to the RSSI sweep (CC_AirSweepTick).
            if (!CC_AirSweepTick()) {
                CC_ProcessResult();
            }
        } else {
            // Holding: stay on the signal through speech gaps. The carrier must be
            // sustainedly absent (CC_RELEASE_DWELL_MS below the threshold) before
            // we release, so normal talking (syllable pauses) never tears the lock
            // down. Logging never triggers a release/re-arm.
            uint16_t rssi = BK4819_GetRSSI();
#ifdef ENABLE_AM_FIX
            // Airband holds keep the AM audio servo alive below; the servo
            // regulates REG_67, so re-reference the reading to the max-gain
            // scale the scan path and the tracked airband floor use.
            if (CC_IsAirbandForFreq(ccFoundFreq)) rssi = CC_AirNormalizeRssi(rssi);
#endif
            ccRssi = rssi;
            ccLockMs += 20;


            // DMR/TDMA digital: mute, skip and (3rd time) block it.
            if (!CC_IsAirbandForFreq(ccFoundFreq) && ccDigN < CC_DIG_WINDOW) {
                if (ccDigPrev != 0) {
                    const uint16_t d = (rssi > ccDigPrev) ? rssi - ccDigPrev : ccDigPrev - rssi;
                    if (d >= CC_DIG_SWING) ccDigSwing++;
                }
                ccDigPrev = rssi;
                if (++ccDigN == CC_DIG_WINDOW && ccDigSwing >= CC_DIG_MIN) {
                    if (ccDigFreq == ccFoundFreq) ccDigStreak++;
                    else { ccDigFreq = ccFoundFreq; ccDigStreak = 1; }
                    GPIO_DisableAudioPath();
                    ccAudioOn = false;
                    if (ccDigStreak >= 3) {
                        CC_Block(ccFoundFreq);
                        ccHintMsg = "DIGITAL-BLOCK";
                        ccDigStreak = 0;
                    } else {
                        ccSkipFreq = ccFoundFreq;
                        ccSkipMs   = CC_CAP_FINAL_MS;
                        ccHintMsg  = "DIGITAL";
                    }
                    ccHintMs = 1000;
                    CC_Release();
                    ccLastHitCount = 0;
                    ccLastHitFreq = 0;
                    ccQualifyMs = 0;
                    ccGoneMs = 0;
                    ccLogged = false;
                    CC_ArmScan();
                    goto cc_after_hold;
                }
            }

#ifdef ENABLE_AM_FIX
            // The normal 10 ms AM servo never runs here (this loop blocks the
            // main timeslice), so drive it directly for an airband lock. One
            // pass of this loop is 20 ms = 2 servo ticks (its hold and gate
            // timers count 10 ms ticks; one call per pass ran them at half
            // speed, so the gain recovered twice as slowly after a fade).
            if (CC_IsAirbandForFreq(ccFoundFreq)) AM_Fix_ProcessTicks(ccFoundFreq, 2, true);
#endif

            // Poll the CTCSS/DCS detector (only meaningful while the carrier is
            // present); it needs a short settle before the first read.
            if (ccTonePeekMs > 0) {
                if (ccTonePeekMs >= 20) ccTonePeekMs -= 20; else ccTonePeekMs = 0;
            } else {
                CC_TonePoll();
            }

            // (The "flat carrier = no voice" auto-block that lived here was
            // removed: AM voice does not move the carrier level either, so it
            // blocked real aircraft.)

            // ---- Is someone transmitting? --------------------------------
            // Smoothed level (~80 ms) so single noise spikes neither hold the
            // lock nor drop it.
            const bool air = CC_IsAirbandForFreq(ccFoundFreq);
            ccRssiAvg = ccRssiAvg ? (uint16_t)((ccRssiAvg * 3u + rssi) / 4u) : rssi;

            // Close level: clearly above the tracked noise floor (half the
            // DynSQL offset, at least 2 dB). The old "gate - 6 dB" sat BELOW
            // the floor for D < 12, so plain noise counted as a carrier and
            // the lock could sit on hiss for minutes.
            const uint16_t nFloor  = air ? ccAirFloor : ccFmFloor;
            // close 3 dB below the open gate, but never closer than 2 dB to
            // the noise floor
            const uint16_t gateNow = CC_GateRssi(air);
            uint16_t closeLv = (gateNow > 6u) ? (uint16_t)(gateNow - 6u) : 0;
            if (nFloor && closeLv < (uint16_t)(nFloor + 4u)) closeLv = (uint16_t)(nFloor + 4u);
            if (!nFloor) closeLv = 0;
            bool present = (closeLv == 0) || (ccRssiAvg >= closeLv);
#ifdef ENABLE_AM_FIX
            // No airband floor learned yet (e.g. ALL preset before any probe):
            // let the AM gate decide instead of "always present".
            if (air && closeLv == 0)
                present = AM_fix_GateIsOpen();
#endif

            if (!air) {
                // FM: the chip's out-of-band noise meter is the real squelch
                // signal (a carrier quiets the discriminator). REG_65 =
                // ex-noise >10 kHz, dB/step; chip squelch defaults (REG_4F)
                // are 46/47 and the stock scanner treats >48 as static, so
                // open below 52, close above 60 (a little more permissive
                // than the chip default, for weak but readable stations).
                const uint8_t noise = (uint8_t)(BK4819_ReadRegister(BK4819_REG_65) & 0x7F);
                ccFmNoise = noise;
                if (noise < 52)       ccFmQuiet = true;
                else if (noise > 60)  ccFmQuiet = false;
                present = ccFmQuiet || (CC_GateRssi(false) && ccRssiAvg >= CC_GateRssi(false));
            }
            bool gone = !present;

            // stuck-on-noise tail (see CC_TAIL_*): treat as gone
            if (ccRssiAvg > ccTailMax) ccTailMax = ccRssiAvg;
            if (ccRssiAvg < ccTailMin) ccTailMin = ccRssiAvg;
            if (ccTailMax >= (uint16_t)(ccTailMin + CC_TAIL_SPREAD) &&
                ccRssiAvg <= (uint16_t)(ccTailMin + CC_TAIL_BAND)) {
                if (ccTailMs < 0xFFFFu - 20u) ccTailMs += 20;
            } else {
                ccTailMs = 0;
            }
            if (ccTailMs >= CC_TAIL_MS) {
                gone = true;
                present = false;
            }

            // Audible = carrier present AND (airband) the AM noise gate open,
            // (FM) the chip noise meter says "clean carrier". A strong but
            // noisy carrier (DMR/TETRA/encrypted data, dead carrier) passes
            // the RSSI gate yet is only hiss/buzz: keep it muted; the silent
            // release below then moves on after CC_SILENT_RELEASE_MS.
            bool audible = present && (air || ccFmQuiet) && CC_ToneOk();
#ifdef ENABLE_AM_FIX
            if (audible && air && !AM_fix_GateIsOpen())
                audible = false;
#endif
            // Soft squelch: speaker only while someone is actually on the air,
            // so the hang time below waits for the reply in silence instead of
            // playing hiss.
            if (audible != ccAudioOn) {
                ccAudioOn = audible;
                if (audible) GPIO_EnableAudioPath(); else GPIO_DisableAudioPath();
            }

            // "Silent" = a carrier IS there but stays inaudible (far airband
            // traffic below the AM gate). That case keeps the escalating skip
            // window; a carrier that simply ended uses the plain hang release.
            if (audible || gone) {
                ccSilentMs = 0;
            } else if (ccSilentMs < 0xFFFFu) {
                ccSilentMs += 20;
            }

            // 3 s without audio, whatever the mix of gone/silent: force the
            // matching release path below.
            if (audible) {
                ccMuteMs = 0;
            } else if (ccMuteMs < 0xFFFFu - 20u) {
                ccMuteMs += 20;
            }
            if (ccMuteMs >= CC_MUTE_RELEASE_MS && ccLockMs >= CC_MIN_LISTEN_MS) {
                if (gone) {
                    if (ccGoneMs < CC_RELEASE_DWELL_MS) ccGoneMs = CC_RELEASE_DWELL_MS;
                    if (ccWeakSlices < CC_UNLOCK_FADE)  ccWeakSlices = CC_UNLOCK_FADE;
                } else if (ccSilentMs < CC_SILENT_RELEASE_MS) {
                    ccSilentMs = CC_SILENT_RELEASE_MS;
                }
            }

            if (!gone) {
                ccWeakSlices = 0;
                ccGoneMs     = 0;           // any recovery cancels the dwell
                // Qualify: only log once the signal has been continuously present
                // for CC_LOG_TIME_MS, so brief blips are never stored.
                if (!ccLogged) {
                    ccQualifyMs += 20;
                    if (ccQualifyMs >= CC_LOG_TIME_MS) {
                        ccLogged = true;
                        CC_LogAdd(ccFoundFreq, ccRssi, ccToneType, ccToneCode);
                        ccHintMsg = "LOGGED";
                        ccHintMs  = 800;
                    }
                }
            } else {
                ccWeakSlices++;
                ccQualifyMs = 0;
                // Accumulate sustained-absence time; only release once the signal
                // has really gone (dwell), not on a momentary fade.
                ccGoneMs += 20;

                // KA52M scanner: a locked carrier is never re-measured or
                // re-tuned - the stock unit holds the exact measured word for
                // the whole lock, and a fading carrier simply runs out the
                // release dwell below.

                if (ccGoneMs >= CC_RELEASE_DWELL_MS &&
                    ccWeakSlices >= CC_UNLOCK_FADE &&
                    ccLockMs >= CC_MIN_LISTEN_MS) {
                    CC_Release();
                    ccLastHitCount = 0;
                    ccLastHitFreq = 0;
                    ccQualifyMs = 0;
                    ccGoneMs = 0;
                    ccLogged = false;
                    CC_ArmScan();
                    goto cc_after_hold;
                }
            }

            // Hard cap / silence release: resume scanning regardless, so it can
            // never sit locked on a dead frequency (too long) or an inaudible
            // carrier (no sound at all). Repeated caps of the SAME carrier
            // escalate the quiet window (1.5 s -> 5 s -> 15 s) and finally
            // auto-block it, so a persistent strong carrier cannot pin the
            // sweep in a re-lock loop that only SKIP could escape.
            if (ccLocked && ccLockMs >= CC_MAX_LISTEN_MS && ccSilentMs == 0) {
                // Audible but endless (stuck carrier / data beacon): move on
                // once, with the short quiet window; never auto-block a carrier
                // the user could actually hear.
                ccSkipFreq = ccFoundFreq;
                ccSkipMs   = CC_CAP_FINAL_MS;
                CC_Release();
                ccLastHitCount = 0;
                ccLastHitFreq = 0;
                ccQualifyMs = 0;
                ccGoneMs = 0;
                ccLogged = false;
                CC_ArmScan();
            } else if (ccLocked && ccSilentMs >= CC_SILENT_RELEASE_MS) {
                if (ccCapFreq == ccFoundFreq) {
                    ccCapStreak++;
                } else {
                    ccCapFreq = ccFoundFreq;
                    ccCapStreak = 1;
                }
                // Only auto-block a frequency that keeps locking on NOTHING; a
                // real (but squelch-muted, e.g. far airband) carrier just gets
                // the escalating quiet window.
                if (ccCapStreak >= CC_CAP_AUTOBLOCK && gone) {
                    CC_Block(ccFoundFreq);
                    ccHintMsg = "BLOCKED";
                    ccHintMs  = 1000;
                    ccCapFreq = 0;
                    ccCapStreak = 0;
                    ccSkipFreq = 0;
                    ccSkipMs = 0;
                } else {
                    // Escalating quiet window (1.5 s -> 5 s -> 15 s) so a carrier
                    // that repeatedly caps out cannot re-lock faster than the
                    // user can react, while a genuine re-key after it drops still
                    // opens once the window expires.
                    ccSkipFreq = ccFoundFreq;
                    ccSkipMs = (ccCapStreak == 1) ? CC_SKIP_QUIET_MS :
                               (ccCapStreak == 2) ? CC_CAP_ESCALATE_MS :
                                                    CC_CAP_FINAL_MS;
                }
                CC_Release();
                ccLastHitCount = 0;
                ccLastHitFreq = 0;
                ccQualifyMs = 0;
                ccGoneMs = 0;
                ccLogged = false;
                CC_ArmScan();
            }
        }
    cc_after_hold:
        ;

        // Battery: the normal 500 ms slice (APP_TimeSlice500ms) never runs
        // inside this loop, so measure here and redraw the status bar.
        {
            static uint8_t battTicks = 0;
            if (++battTicks >= 25) {             // 25 x 20 ms = 500 ms
                battTicks = 0;
                BOARD_ADC_GetBatteryInfo(&gBatteryVoltages[gBatteryVoltageIndex++], &gBatteryCurrent);
                if (gBatteryVoltageIndex > 3)
                    gBatteryVoltageIndex = 0;
                BATTERY_GetReadings(true);
                UI_DisplayStatus();
            }
        }

        // Re-render a few times a second, and immediately while a live overlay
        // (threshold nudge or SKIP/BLOCK feedback) is showing so it is visible.
        if (ccHintMs > 0 && !ccHintMsg) ccHintMs = 0;
        if (ccThrHintMs > 0 || ccHintMs > 0) {
            if (ccThrHintMs >= 20) ccThrHintMs -= 20; else ccThrHintMs = 0;
            if (ccHintMs >= 20) ccHintMs -= 20; else ccHintMs = 0;
            displayTimer = 0;
            CC_Render();
        } else {
            displayTimer += 20;
            if (displayTimer >= 150) {
                displayTimer = 0;
                CC_Render();
            }
        }

        SYSTEM_DelayMs(20);
    }

    BK4819_SetFrequencyScan(false);

    // A threshold nudged just before leaving would otherwise be lost, since the
    // write is normally deferred by CC_THRESH_SAVE_DELAY_MS.
    if (ccThrDirty) {
        ccThrDirty  = false;
        ccThrSaveMs = 0;
        CC_SaveConfig();
    }

    // Hits are NOT carried to the main screen (user request): put the user's
    // own VFO back exactly as it was (nothing of CC was written to flash), and
    // reload it so the receiver is rebuilt on the user's frequency.
    // (Scan-to-main: the capture is meant to stay on the main screen.)
    if (!ccHandedOff) {
        gEeprom.TX_VFO                 = savedVfoIdx;
        gEeprom.VfoInfo[savedVfoIdx]   = savedVfo;
        gEeprom.ScreenChannel          = savedScreenCh;
        gEeprom.MrChannel              = savedMrCh;
        gEeprom.FreqChannel            = savedFreqCh;
        if (ccTuned)
            gVfoConfigureMode = VFO_CONFIGURE_RELOAD;
    }

    // Mute and restore whatever screen the caller had. When a lock was active
    // the app's reconfigure pass (above) rebuilds the full normal RX path on
    // the same carrier.
    CC_OpenAudio(false);

    // Always hand a clean receiver back: CC left REG_7E/10..13 at fixed max
    // gain and its own squelch thresholds. Force the AGC to be rebuilt and
    // the full RX setup to run (also when nothing was locked).
    RADIO_InvalidateAGC();
    if (gVfoConfigureMode == VFO_CONFIGURE_NONE)
        gVfoConfigureMode = VFO_CONFIGURE;
    gFlagReconfigureVfos = true;

    gRequestDisplayScreen = previousScreen;
    gUpdateDisplay = true;
}
