#include "am_fix.h"
#include "bk4819.h"
#include "bk4819-regs.h"
#include "radio.h"
#include "functions.h"
#include "settings.h"
#include "misc.h"
#include <string.h>

// Software AM AGC ("am_fix"): the BK4819 is an FM chip and its built-in AGC
// misbehaves in AM, causing weak-signal AM (airband) to be lost and strong
// signals to clip. Here we disable the chip AGC (fixed gain) and adjust the
// RX gain-table[3] register (REG_13) in software so the RSSI stays just below
// the AM demodulator clipping point (~ -89 dBm). Ported from egzumer's am_fix.

typedef struct {
    uint16_t reg_val;
    int8_t   gain_dB;
} t_gain_table;

static const t_gain_table gain_table[] = {
    { 0x03BE,  -7 }, { 0x0000, -93 }, { 0x0008, -91 }, { 0x0010, -88 },
    { 0x0001, -87 }, { 0x0009, -85 }, { 0x0011, -82 }, { 0x0002, -81 },
    { 0x000A, -79 }, { 0x0012, -76 }, { 0x0003, -75 }, { 0x000B, -73 },
    { 0x0013, -70 }, { 0x0004, -69 }, { 0x000C, -67 }, { 0x000D, -64 },
    { 0x001C, -61 }, { 0x001D, -58 }, { 0x001E, -55 }, { 0x001F, -52 },
    { 0x003E, -50 }, { 0x003F, -47 }, { 0x005E, -45 }, { 0x005F, -42 },
    { 0x007E, -40 }, { 0x007F, -37 }, { 0x009F, -34 }, { 0x00BF, -32 },
    { 0x00DF, -30 }, { 0x00FF, -28 }, { 0x01DF, -26 }, { 0x01FF, -24 },
    { 0x02BF, -23 }, { 0x02DF, -21 }, { 0x02FF, -19 }, { 0x035E, -17 },
    { 0x035F, -14 }, { 0x037E, -12 }, { 0x037F,  -9 }, { 0x039F,  -6 },
    { 0x03BF,  -4 }, { 0x03DF,  -2 }, { 0x03FF,   0 },
};

#define GAIN_TABLE_SIZE ((uint8_t)(sizeof(gain_table) / sizeof(gain_table[0])))

// AM demodulator starts clipping above ~ -89 dBm (KA52 5.1.2 source value):
// an estimate that varies per radio (UV-K1 / UV-K5 V3) - menu AMTarg,
// -100 .. -70 dBm, default -89.
#define DESIRED_RSSI ((int16_t)(((int16_t)gSetting_am_target + 160) * 2))

// Servo on the PEAK over 80 ms (as the ebc81 airband build): on an AM carrier
// the RSSI follows the audio envelope. The servo used to steer on a 2-sample
// (20 ms) average, so it rode the speech itself - gain down on the loud
// syllables, back up in the quieter parts - pumping and distorting the
// voice ("dull, hard to understand"). The 80 ms peak spans the audio band:
// the loop sees carrier + modulation peaks, which is what must stay under the
// clipping point. Control law as the ebc81 airband build:
//  - over the target: cut - one table step, or for 10 dB+ a jump that lands
//    8 dB short of the full correction (spike immunity) - then hold 300 ms;
//  - inside the 8 dB deadband under the target: hold (re-armed 300 ms), so
//    the loop does not hunt;
//  - further down, once the hold has run out: raise one table step (2-3 dB)
//    every 40 / 80 / 160 ms (menu AMSpd FAST / MED / SLOW, ~60 / 30 / 15 dB/s);
//    our addition: 20 dB+ under the target (carrier gone) jumps back up, so
//    a weak reply after a strong call is not heard at a cut gain.
//  - a retune keeps the gain (a neighbour channel is usually at a similar
//    level) and holds 50 ms while the peak window refills.
#define AM_PEAK_N         8
#define AM_MARGIN_LO_DB   4
// AMTarg is the AVERAGE carrier level the old servo held (as V0.0.110 and
// earlier, the loudness users know). The 80 ms peak of a voice-modulated
// carrier sits ~5 dB over its average: the peak is held 5 dB over AMTarg.
// (V0.0.111/112 held the peak AT AMTarg with an 8 dB deadband under it, as
// ebc81: the average - the voice - came out 5 to 13 dB lower: soft voices.)
#define AM_PEAK_OVER_DB   5
#define AM_HOLD_TICKS     30
#define AM_SETTLE_TICKS   5
#define AM_FAST_JUMP_DB   10
#define AM_JUMP_GUARD_DB  8
#define AM_FAST_RAISE_DB  20
static const uint8_t decay_ticks[3] = {4, 8, 16};

// Never attenuate the front end below this gain (guards against collapse).
#define AM_FIX_MIN_GAIN_DB (-40)

// Noise gate: mute the AF output unless the carrier is (a) clearly above the
// rolling noise floor AND (b) above an absolute level set by the SQL setting,
// so far-away aircraft (weak, hissy carriers) stay muted and only nearby
// traffic is heard. All levels are on the gain-normalised scale (RSSI as if
// the front end were at 0 dB), otherwise the servo pulling a strong carrier
// down to DESIRED_RSSI would look like "noise" to the gate.
// Margins in RSSI counts (0.5 dB per count).
#define AM_GATE_OPEN_MARGIN  20 // >10 dB above floor: open
#define AM_GATE_CLOSE_MARGIN 12 // <6 dB above floor: start closing
#define AM_GATE_ABS_HYST      8 // 4 dB hysteresis on the absolute level
#define AM_GATE_HOLD_TICKS   15 // 150 ms below threshold before muting
#define AM_GATE_DROP        24 // 12 dB under the carrier's own level ...
#define AM_GATE_DROP_TICKS  10 // ... for 100 ms: the carrier is gone, mute
                            // (10 dB / 50 ms muted deep fades mid-sentence)
#define AM_FLOOR_RISE         2 // floor may rise only 1 dB per 2 s window

// Absolute open level per SQL step: the AM squelch scale (radio.c,
// SQL1 -113 ... SQL3 -105 ... SQL9 -81 dBm), as the chip squelch.
static int16_t AM_gate_abs_open(void)
{
    return (int16_t)RADIO_AmSqlRssi(gEeprom.SQUELCH_LEVEL, false);
}

// AM audio leveller (menu AmBst): on AM the audio follows the carrier, so a
// far aircraft - the front end already at full gain - played 10-20 dB
// softer than a near one. While a carrier is heard, the AF gain is raised by
// the dB the carrier sits under the AMTarg level (the 80 ms peak minus the
// 5 dB voice peak), up to 16 dB, 1 dB per 50 ms; held through the silences.
#define AM_AF_BOOST_MAX 20
static uint8_t afBoost = 0, afTick = 0;

static uint8_t  gain_table_index       = 0;
static uint8_t  gain_table_index_prev  = 0;
static uint16_t prev_rssi              = 0;
static uint16_t hold_counter           = 0;
static uint16_t pkBuf[AM_PEAK_N];       // gain-normalised RSSI, last 80 ms
static uint8_t  pkPos                  = 0;
static uint8_t  decay_counter          = 0;
// Chip squelch referenced to the antenna (ebc81): the REG_78 RSSI
// comparator reads the level AFTER our gain, so every cut used to move the
// squelch reference (weak calls dropped out, chatter). Both thresholds are
// shifted by the gain taken away. Reference = full gain (0 dB), where the
// servo sits on weak signals: there SQL behaves exactly as before (ebc81
// refers to its stock -7 dB entry, which made our SQL 7 dB deafer).
static uint8_t  sqlBaseOpen = 0, sqlBaseClose = 0;
static bool     sqlBaseValid = false;
static int16_t  sqlShiftApplied = 0;
static bool     sqlOwner = false;       // set by AM_Fix_10ms for its one call
static bool     enabled                = false;
static uint32_t lastFreq               = 0;

// Noise-gate state
static bool     gateClosed   = false;   // audio currently muted
static int16_t  gateTicks    = 0;       // hold accumulator
static uint16_t noiseFloor   = 0;       // completed rolling-window RSSI min
static uint16_t winMin       = 0xFFFF;  // current window min
static uint8_t  winCount     = 0;       // window countdown (10 ms ticks)
static uint16_t carLvl       = 0;       // carrier level while open (IIR)
static uint8_t  dropTicks    = 0;       // time spent far under carLvl

// entry closest to the stock -7 dB (index 39, -6 dB): where the chip AGC
// would sit; a cold start from there converges either way within ~0.5 s
static uint8_t StartIndex(void)
{
    uint8_t best = 2;
    int16_t bestErr = 0x7FFF;
    for (uint8_t i = 2; i < GAIN_TABLE_SIZE; i++) {
        int16_t e = gain_table[i].gain_dB - gain_table[0].gain_dB;
        if (e < 0) e = -e;
        if (e < bestErr) { bestErr = e; best = i; }
    }
    return best;
}

static void ApplySquelchShift(bool owner)
{
    if (!sqlBaseValid || gCloseCallActive)   // Close Call has its own squelch
        return;
    const int16_t shift = (enabled && owner)
        ? (int16_t)(-gain_table[gain_table_index].gain_dB * 2) : 0;
    if (shift == sqlShiftApplied)
        return;
    sqlShiftApplied = shift;
    int16_t o = (int16_t)sqlBaseOpen  - shift;
    int16_t c = (int16_t)sqlBaseClose - shift;
    o = (o < 0) ? 0 : (o > 255) ? 255 : o;
    c = (c < 0) ? 0 : (c > 255) ? 255 : c;
    BK4819_WriteRegister(BK4819_REG_78, (uint16_t)(((uint16_t)o << 8) | (uint16_t)c));
}

void AM_fix_set_squelch_base(uint8_t open, uint8_t close)
{
    // RADIO_SetupRegisters just programmed these (un-shifted) thresholds
    sqlBaseOpen     = open;
    sqlBaseClose    = close;
    sqlBaseValid    = true;
    sqlShiftApplied = 0;
    ApplySquelchShift(true);
}

void AM_fix_init(void)
{
    gain_table_index      = StartIndex();
    gain_table_index_prev = 0;
    prev_rssi             = 0;
    hold_counter          = 0;
    lastFreq              = 0;
    gateClosed            = false;
    gateTicks             = 0;
    noiseFloor            = 0;
    winMin                = 0xFFFF;
    winCount              = 0;
}

void AM_fix_reset(void)
{
    prev_rssi             = 0;
    memset(pkBuf, 0, sizeof(pkBuf));
    pkPos                 = 0;
    hold_counter          = 0;
    gain_table_index      = (uint8_t)(GAIN_TABLE_SIZE - 1);
    gain_table_index_prev = gain_table_index;
}

// Push the current gain-table entry into REG_13 without touching servo state
// (used after InitAGC overwrites the register).
void AM_fix_apply_gain(void)
{
    BK4819_WriteRegister(BK4819_REG_13, gain_table[gain_table_index].reg_val);
}

// Mute/unmute the RX audio path (REG_48 AF level, via the driver's mute flag)
void AM_fix_mute_audio(bool mute)
{
    if (mute == gateClosed) return;
    gateClosed = mute;
    BK4819_SetRxAudioMute(mute);
}

// Rolling noise-floor tracking + RSSI-gated mute for weak/far AM audio.
// rssiNorm is gain-normalised (see AM_Fix_Process).
static void AM_fix_noise_gate(uint16_t rssiNorm, uint8_t ticks)
{
    // SQL 0 = squelch off: never mute (user wants to hear everything)
    if (gEeprom.SQUELCH_LEVEL == 0) {
        gateTicks = 0;
        AM_fix_mute_audio(false);
        return;
    }

    // Window min over 2 s. The floor drops instantly but may only creep up
    // slowly, so a long transmission (ATIS, long ATC call) can never become
    // the "floor" and get muted halfway through.
    if (rssiNorm < winMin) winMin = rssiNorm;
    if (winCount <= ticks) {
        if (winMin != 0xFFFF) {
            if (noiseFloor == 0 || winMin <= noiseFloor)
                noiseFloor = winMin;
            else
                noiseFloor = (uint16_t)(noiseFloor +
                    ((winMin - noiseFloor) > AM_FLOOR_RISE ? AM_FLOOR_RISE : (winMin - noiseFloor)));
        }
        winMin   = 0xFFFF;
        winCount = 200;
    } else {
        winCount = (uint8_t)(winCount - ticks);
    }

    const int16_t absOpen  = AM_gate_abs_open();
    const int16_t absClose = (int16_t)(absOpen - AM_GATE_ABS_HYST);
    int16_t openLvl  = absOpen;
    int16_t closeLvl = absClose;
    if (noiseFloor != 0) {
        if ((int16_t)(noiseFloor + AM_GATE_OPEN_MARGIN)  > openLvl)  openLvl  = (int16_t)(noiseFloor + AM_GATE_OPEN_MARGIN);
        if ((int16_t)(noiseFloor + AM_GATE_CLOSE_MARGIN) > closeLvl) closeLvl = (int16_t)(noiseFloor + AM_GATE_CLOSE_MARGIN);
    }

    const int16_t r = (int16_t)rssiNorm;
    if (gateClosed) {
        if (r >= openLvl) {
            gateTicks = 0;
            dropTicks = 0;
            carLvl    = rssiNorm;
            AM_fix_mute_audio(false);
        }
        return;
    }

    // Carrier gone: AM speech never takes the in-band power below the bare
    // carrier, so a reading 10 dB under the carrier's own level for 50 ms
    // means the aircraft stopped transmitting. Mute at once (FM closes on
    // its noise tail just as fast) instead of waiting for the floor-relative
    // close - which after a frequency change could take seconds, because the
    // fresh floor window had learned the carrier itself as "noise". The
    // reading that tripped it IS the noise: adopt it as the floor.
    if (carLvl != 0 && r + AM_GATE_DROP < (int16_t)carLvl) {
        if ((dropTicks = (uint8_t)(dropTicks + ticks)) >= AM_GATE_DROP_TICKS) {
            dropTicks  = 0;
            gateTicks  = 0;
            carLvl     = 0;
            if (noiseFloor == 0 || rssiNorm < noiseFloor)
                noiseFloor = rssiNorm;
            winMin = 0xFFFF;
            AM_fix_mute_audio(true);
        }
        return;
    }
    dropTicks = 0;

    if (r >= closeLvl) {
        gateTicks = 0;                  // carrier present: stay open
        carLvl = carLvl ? (uint16_t)((carLvl * 3u + rssiNorm) / 4u) : rssiNorm;
    } else if ((gateTicks = (int16_t)(gateTicks + ticks)) >= AM_GATE_HOLD_TICKS) {
        gateTicks = 0;
        carLvl    = 0;
        AM_fix_mute_audio(true);
    }
}

void AM_fix_enable(bool on)
{
    const bool wasEnabled = enabled;
    enabled = on;
    // Leaving AM, or entering it fresh: never carry a stale mute over. While
    // AM stays on (RADIO_SetModulation on every squelch open) the gate keeps
    // its state, otherwise each chip-squelch flutter on a far, weak carrier
    // would play a burst of hiss before the gate closes again.
    if (gateClosed && (!on || !wasEnabled)) {
        AM_fix_mute_audio(false);
        gateTicks = 0;
    }
    if (on) {
        // Disable the chip AGC in AM and force the software-servo gain table
        // entry so the first 10ms tick starts from a sane gain.
        BK4819_SetAGC(false);
        BK4819_WriteRegister(BK4819_REG_13, gain_table[gain_table_index].reg_val);
    } else {
        ApplySquelchShift(false);       // hand the squelch back un-shifted
        afBoost = 0;
        BK4819_SetRxAfBoost(0);         // FM: the user's volume only
    }
}

bool AM_fix_isEnabled(void)
{
    return enabled;
}

bool AM_fix_GateIsOpen(void)
{
    return !gateClosed;
}

// Current servo gain (dB) for callers that need to re-reference an RSSI
// reading taken while the servo owned the front-end gain (Close Call airband).
int8_t AM_fix_GetGain_dB(void)
{
    return gain_table[gain_table_index].gain_dB;
}

void AM_Fix_10ms(void)
{
    if (!enabled) return;
    if (gCurrentFunction != FUNCTION_FOREGROUND && !FUNCTION_IsRx()) return;
    if (gRxVfo == 0 || gRxVfo->pRX == 0) return;
    if (gRxVfo->Modulation != MODULATION_AM) return;
    if (gListScanSweeping) return;      // the list scanner owns the gain

    sqlOwner = true;
    AM_Fix_Process(gRxVfo->pRX->Frequency);
}

// Run the servo for an explicit frequency. Used by the Close Call screen, whose
// blocking loop never reaches APP_TimeSlice10ms and does not drive gRxVfo.
void AM_Fix_Process(uint32_t freq)
{
    AM_Fix_ProcessTicks(freq, 1, true);
}

// ---- Close Call: the servo and noise gate exactly as V0.0.101 ----------
// (the Close Call screen worked best that way; the main screen and the list
// scanner use the newer law above). Servo on the 2-sample average to the
// AMTarg level, jump to the closest entry, holds 7 / 20 / 10 ticks; gate:
// absolute level -122 + 3 x SQL dBm, 300 ms hold, no carrier-drop mute.
static uint16_t legacyPrev = 0;

static void LegacyGate(uint16_t rssiNorm, uint8_t ticks)
{
    if (gEeprom.SQUELCH_LEVEL == 0) {
        gateTicks = 0;
        AM_fix_mute_audio(false);
        return;
    }
    if (rssiNorm < winMin) winMin = rssiNorm;
    if (winCount <= ticks) {
        if (winMin != 0xFFFF) {
            if (noiseFloor == 0 || winMin <= noiseFloor)
                noiseFloor = winMin;
            else
                noiseFloor = (uint16_t)(noiseFloor +
                    ((winMin - noiseFloor) > AM_FLOOR_RISE ? AM_FLOOR_RISE : (winMin - noiseFloor)));
        }
        winMin   = 0xFFFF;
        winCount = 200;
    } else {
        winCount = (uint8_t)(winCount - ticks);
    }
    const int16_t absOpen  = (int16_t)(((int16_t)(-122 + 3 * (int16_t)gEeprom.SQUELCH_LEVEL) + 160) * 2);
    const int16_t absClose = (int16_t)(absOpen - AM_GATE_ABS_HYST);
    int16_t openLvl  = absOpen;
    int16_t closeLvl = absClose;
    if (noiseFloor != 0) {
        if ((int16_t)(noiseFloor + AM_GATE_OPEN_MARGIN)  > openLvl)  openLvl  = (int16_t)(noiseFloor + AM_GATE_OPEN_MARGIN);
        if ((int16_t)(noiseFloor + AM_GATE_CLOSE_MARGIN) > closeLvl) closeLvl = (int16_t)(noiseFloor + AM_GATE_CLOSE_MARGIN);
    }
    const int16_t r = (int16_t)rssiNorm;
    if (gateClosed) {
        if (r >= openLvl) {
            gateTicks = 0;
            AM_fix_mute_audio(false);
        }
    } else if (r >= closeLvl) {
        gateTicks = 0;
    } else if ((gateTicks = (int16_t)(gateTicks + ticks)) >= 30) {   // 300 ms
        gateTicks = 0;
        AM_fix_mute_audio(true);
    }
}

static void LegacyProcess(uint32_t freq, uint8_t ticks, bool gate)
{
    if (freq != lastFreq) {
        lastFreq = freq;
        AM_fix_reset();
        legacyPrev = 0;
        noiseFloor = 0;
        winMin     = 0xFFFF;
        winCount   = 200;
        gateTicks  = 0;
    }
    const uint16_t new_rssi = BK4819_GetRSSI();
    const uint16_t rssi = legacyPrev ? (uint16_t)((legacyPrev + new_rssi) / 2) : new_rssi;
    legacyPrev = new_rssi;

    hold_counter = (hold_counter > ticks) ? (uint16_t)(hold_counter - ticks) : 0;
    const int16_t diff_dB = (int16_t)(((int16_t)rssi - DESIRED_RSSI) / 2);
    const int16_t currentGain = gain_table[gain_table_index].gain_dB;
    int16_t desiredGain = (int16_t)(currentGain - diff_dB);
    if (desiredGain > 0)                   desiredGain = 0;
    if (desiredGain < AM_FIX_MIN_GAIN_DB)  desiredGain = AM_FIX_MIN_GAIN_DB;
    int16_t err_dB = diff_dB < 0 ? (int16_t)-diff_dB : diff_dB;
    if (diff_dB > 0)
        hold_counter = 0;
    else if (err_dB < 2)
        hold_counter = 10;
    if (hold_counter == 0) {
        uint8_t best = gain_table_index;
        int16_t bestErr = 0x7FFF;
        for (uint8_t i = 2; i < GAIN_TABLE_SIZE; i++) {
            int16_t e = gain_table[i].gain_dB - desiredGain;
            if (e < 0) e = -e;
            if (e < bestErr) { bestErr = e; best = i; }
        }
        if (best != gain_table_index) {
            const bool raising = gain_table[best].gain_dB > currentGain;
            gain_table_index = best;
            hold_counter     = raising ? 7 : 20;
        }
    }
    gain_table_index_prev = gain_table_index;
    BK4819_WriteRegister(BK4819_REG_13, gain_table[gain_table_index].reg_val);

    int32_t norm = (int32_t)rssi - (int32_t)currentGain * 2;
    if (norm < 0)   norm = 0;
    if (norm > 511) norm = 511;
    if (gate)
        LegacyGate((uint16_t)norm, ticks);
}

void AM_Fix_ProcessTicks(uint32_t freq, uint8_t ticks, bool gate)
{
    if (!enabled) return;
    if (ticks == 0) ticks = 1;
    // only the main screen's servo moves the main screen's squelch
    const bool owner = sqlOwner;
    sqlOwner = false;
    if (gCloseCallActive) {             // Close Call: as V0.0.101
        LegacyProcess(freq, ticks, gate);
        return;
    }

    if (freq != lastFreq) {
        lastFreq = freq;
        // retune: keep the gain, drop the old peak history, settle 50 ms
        prev_rssi     = 0;
        memset(pkBuf, 0, sizeof(pkBuf));
        pkPos         = 0;
        decay_counter = 0;
        hold_counter  = AM_SETTLE_TICKS;
        // new channel: its noise floor is unknown, relearn it
        noiseFloor = 0;
        winMin     = 0xFFFF;
        winCount   = 200;
        gateTicks  = 0;
        carLvl     = 0;
        dropTicks  = 0;
    }

    // Every reading is referred back to 0 dB front-end gain (1 dB = 2
    // counts) with the gain it was read at: averages and the peak window
    // stay valid across gain changes (no double cut).
    const int16_t currentGain = gain_table[gain_table_index].gain_dB;
    int32_t n = (int32_t)BK4819_GetRSSI() - (int32_t)currentGain * 2;
    if (n < 0)   n = 0;
    if (n > 511) n = 511;
    const uint16_t nNew = (uint16_t)n;
    const uint16_t norm = (prev_rssi > 0) ? (uint16_t)((prev_rssi + nNew) / 2) : nNew;
    prev_rssi = nNew;

    pkBuf[pkPos] = nNew;
    pkPos = (uint8_t)((pkPos + 1u) % AM_PEAK_N);
    uint16_t pk = 0;
    for (uint8_t k = 0; k < AM_PEAK_N; k++)
        if (pkBuf[k] > pk) pk = pkBuf[k];

    hold_counter = (hold_counter > ticks) ? (uint16_t)(hold_counter - ticks) : 0;

    // peak as read at the current gain, against the target
    const int16_t diff_dB = (int16_t)(((int16_t)pk + currentGain * 2 - DESIRED_RSSI) / 2) - AM_PEAK_OVER_DB;

    uint8_t idx = gain_table_index;
    if (idx < 2)
        idx = StartIndex();                 // never walk from the special rows

    if (diff_dB > 0) {
        // too strong: cut at once
        if (diff_dB >= AM_FAST_JUMP_DB) {
            const int16_t want = (int16_t)(gain_table[idx].gain_dB - diff_dB + AM_JUMP_GUARD_DB);
            while (idx > 2 && gain_table[idx].gain_dB > want)
                idx--;
        } else if (idx > 2) {
            idx--;
        }
        while (idx < GAIN_TABLE_SIZE - 1 && gain_table[idx].gain_dB < AM_FIX_MIN_GAIN_DB)
            idx++;                          // never below the guard
        decay_counter = 0;
        hold_counter  = AM_HOLD_TICKS;
    } else if (diff_dB >= -AM_MARGIN_LO_DB) {
        // deadband: leave the gain exactly where it is
        hold_counter  = AM_HOLD_TICKS;
        decay_counter = 0;
    } else if (hold_counter == 0) {
        if (diff_dB < -AM_FAST_RAISE_DB) {
            // carrier gone / far too weak: straight back to where it belongs
            const int16_t want = (int16_t)(gain_table[idx].gain_dB - diff_dB - AM_MARGIN_LO_DB / 2);
            while (idx < GAIN_TABLE_SIZE - 1 && gain_table[idx + 1].gain_dB <= want)
                idx++;
            decay_counter = 0;
        } else {
            uint8_t spd = gSetting_am_speed;
            if (spd > 2) spd = 1;
            if (++decay_counter >= decay_ticks[spd]) {
                decay_counter = 0;
                if (idx < GAIN_TABLE_SIZE - 1)
                    idx++;
            }
        }
    }
    const bool changed = idx != gain_table_index;
    gain_table_index = idx;

    gain_table_index_prev = gain_table_index;
    BK4819_WriteRegister(BK4819_REG_13, gain_table[gain_table_index].reg_val);
    if (changed && owner)
        ApplySquelchShift(true);

    if (owner && gSetting_am_boost) {
        if (!gateClosed && gEeprom.SQUELCH_LEVEL != 0 && ++afTick >= 5) {
            afTick = 0;
            int16_t def = (int16_t)((DESIRED_RSSI - ((int16_t)pk + gain_table[gain_table_index].gain_dB * 2)) / 2)
                          + AM_PEAK_OVER_DB;
            if (def < 0) def = 0;
            if (def > AM_AF_BOOST_MAX) def = AM_AF_BOOST_MAX;
            if (afBoost < def) afBoost++;
            else if (afBoost > def) afBoost--;
            BK4819_SetRxAfBoost(afBoost);
        }
    } else if (owner && afBoost) {
        afBoost = 0;
        BK4819_SetRxAfBoost(0);
    }

    if (gate)
        AM_fix_noise_gate(norm, ticks);
}
