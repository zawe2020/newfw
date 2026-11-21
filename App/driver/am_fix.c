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
    { 0x035F, -14 }, { 0x037E, -12 }, { 0x037F,  -9 }, { 0x038F,  -6 },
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
// clipping point. Cut at once when the peak is over the target; inside a
// 8 dB deadband under it hold; further down raise one table step (2-3 dB)
// per 80 ms (~30 dB/s), or jump when the level is 20 dB+ under (carrier gone).
#define AM_PEAK_N         8
#define AM_MARGIN_LO_DB   8
#define AM_RAISE_TICKS    8
#define AM_FAST_RAISE_DB  20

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
#define AM_GATE_DROP        20 // 10 dB under the carrier's own level ...
#define AM_GATE_DROP_TICKS   5 // ... for 50 ms: the carrier is gone, mute
#define AM_FLOOR_RISE         2 // floor may rise only 1 dB per 2 s window

// Absolute open level (dBm) per SQL step: SQL1 -119 ... SQL5 -107 ... SQL9 -95.
static int16_t AM_gate_abs_open(void)
{
    const int16_t dBm = (int16_t)(-122 + 3 * (int16_t)gEeprom.SQUELCH_LEVEL);
    return (int16_t)((dBm + 160) * 2);
}

static uint8_t  gain_table_index       = 0;
static uint8_t  gain_table_index_prev  = 0;
static uint16_t prev_rssi              = 0;
static uint16_t hold_counter           = 0;
static uint16_t pkBuf[AM_PEAK_N];       // gain-normalised RSSI, last 80 ms
static uint8_t  pkPos                  = 0;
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

void AM_fix_init(void)
{
    gain_table_index      = 0;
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

    AM_Fix_Process(gRxVfo->pRX->Frequency);
}

// Run the servo for an explicit frequency. Used by the Close Call screen, whose
// blocking loop never reaches APP_TimeSlice10ms and does not drive gRxVfo.
void AM_Fix_Process(uint32_t freq)
{
    AM_Fix_ProcessTicks(freq, 1, true);
}

void AM_Fix_ProcessTicks(uint32_t freq, uint8_t ticks, bool gate)
{
    if (!enabled) return;
    if (ticks == 0) ticks = 1;

    if (freq != lastFreq) {
        lastFreq = freq;
        AM_fix_reset();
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
    const int16_t diff_dB = (int16_t)(((int16_t)pk + currentGain * 2 - DESIRED_RSSI) / 2);

    int16_t desiredGain = 0x7FFF;              // no change
    if (diff_dB > 0) {
        desiredGain = (int16_t)(currentGain - diff_dB);          // cut at once
    } else if (diff_dB < -AM_MARGIN_LO_DB && hold_counter == 0) {
        if (diff_dB < -AM_FAST_RAISE_DB || gain_table_index < 2)
            desiredGain = (int16_t)(currentGain - diff_dB - AM_MARGIN_LO_DB / 2);
        else if (gain_table_index < GAIN_TABLE_SIZE - 1) {
            gain_table_index++;                                   // one step up
            hold_counter = AM_RAISE_TICKS;
        }
    }

    if (desiredGain != 0x7FFF) {
        if (desiredGain > 0)                   desiredGain = 0;
        if (desiredGain < AM_FIX_MIN_GAIN_DB)  desiredGain = AM_FIX_MIN_GAIN_DB;
        // closest entry (skipping the special rows 0-1, -7 / -93 dB)
        uint8_t best    = gain_table_index;
        int16_t bestErr = 0x7FFF;
        for (uint8_t i = 2; i < GAIN_TABLE_SIZE; i++) {
            int16_t err = gain_table[i].gain_dB - desiredGain;
            if (err < 0) err = -err;
            if (err < bestErr) {
                bestErr = err;
                best    = i;
            }
        }
        if (best != gain_table_index) {
            const bool raising = gain_table[best].gain_dB > currentGain;
            // a cut only goes down, a raise only up
            if (raising == (diff_dB < 0)) {
                gain_table_index = best;
                hold_counter     = raising ? AM_RAISE_TICKS : 30;   // 300 ms after a cut
            }
        }
    }

    gain_table_index_prev = gain_table_index;
    BK4819_WriteRegister(BK4819_REG_13, gain_table[gain_table_index].reg_val);

    if (gate)
        AM_fix_noise_gate(norm, ticks);
}
