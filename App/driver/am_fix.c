#include "am_fix.h"
#include "bk4819.h"
#include "bk4819-regs.h"
#include "radio.h"
#include "functions.h"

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

// AM demodulator starts clipping above ~ -91 dBm (lowered slightly so weak
// airband carriers get more gain before the detector)
#define DESIRED_RSSI ((int16_t)((-91 + 160) * 2))

// Never attenuate the front end below this gain (guards against collapse).
#define AM_FIX_MIN_GAIN_DB (-40)

// Noise gate: mute the AF output when the smoothed RSSI falls back into the
// rolling noise floor for this many 10 ms ticks (kills the static hiss of far
// airband carriers). Margins in RSSI counts (0.5 dB per count).
#define AM_GATE_OPEN_MARGIN  20 // >10 dB above floor: open instantly
#define AM_GATE_CLOSE_MARGIN 12 // <6 dB above floor: start closing
#define AM_GATE_HOLD_TICKS   25 // 250 ms below floor before muting

static uint8_t  gain_table_index       = 0;
static uint8_t  gain_table_index_prev  = 0;
static uint16_t prev_rssi              = 0;
static uint16_t hold_counter           = 0;
static bool     enabled                = false;
static uint32_t lastFreq               = 0;

// Noise-gate state
static bool     gateClosed   = false;   // audio currently muted
static int16_t  gateTicks    = 0;       // hold accumulator
static uint16_t noiseFloor   = 0;       // completed rolling-window RSSI min
static uint16_t winMin       = 0xFFFF;  // current window min
static uint8_t  winCount     = 0;       // window countdown (10 ms ticks)
static uint16_t reg48Backup  = 0;       // REG_48 to restore on open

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

// Mute/unmute the RX audio path via REG_48 (restore preserves the volume set)
void AM_fix_mute_audio(bool mute)
{
    if (mute == gateClosed) return;
    gateClosed = mute;
    if (mute) {
        reg48Backup = BK4819_ReadRegister(BK4819_REG_48);
        BK4819_WriteRegister(BK4819_REG_48, 0x0000);
    } else {
        if (reg48Backup != 0) BK4819_WriteRegister(BK4819_REG_48, reg48Backup);
        else                  BK4819_SetRxAudioGain();
        reg48Backup = 0;
    }
}

// Rolling 2 s noise-floor tracking + RSSI-gated mute for weak AM audio
static void AM_fix_noise_gate(uint16_t rssiSmoothed)
{
    // Window min: track the quietest 10 ms RSSI seen; commit as floor every 2 s.
    if (rssiSmoothed < winMin) winMin = rssiSmoothed;
    if (--winCount == 0) {
        noiseFloor = (winMin == 0xFFFF) ? noiseFloor : winMin;
        winMin     = 0xFFFF;
        winCount   = 200;
    }
    if (noiseFloor == 0) return; // floor not yet measured

    if (gateClosed) {
        // Re-open as soon as carrier/noise rises clearly above the floor
        if ((int16_t)rssiSmoothed >= (int16_t)(noiseFloor + AM_GATE_OPEN_MARGIN)) {
            gateTicks = 0;
            AM_fix_mute_audio(false);
        }
    } else {
        if ((int16_t)rssiSmoothed >= (int16_t)(noiseFloor + AM_GATE_OPEN_MARGIN)) {
            gateTicks = 0; // strong carrier stays open
        } else if ((int16_t)rssiSmoothed < (int16_t)(noiseFloor + AM_GATE_CLOSE_MARGIN)) {
            if (++gateTicks >= AM_GATE_HOLD_TICKS) AM_fix_mute_audio(true);
        } else {
            // uncomfortable zone: decay hold slowly, do not close
            if (gateTicks > 0) gateTicks--;
            else AM_fix_mute_audio(false);
        }
    }
}

void AM_fix_enable(bool on)
{
    enabled = on;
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
    if (!enabled) return;

    if (freq != lastFreq) {
        lastFreq = freq;
        AM_fix_reset();
    }

    uint16_t new_rssi = BK4819_GetRSSI();
    uint16_t rssi = (prev_rssi > 0) ? (uint16_t)((prev_rssi + new_rssi) / 2) : new_rssi;
    prev_rssi = new_rssi;

    if (hold_counter > 0) hold_counter--;

    int16_t diff_dB = ((int16_t)rssi - DESIRED_RSSI) / 2;

    // Target front-end gain: steer toward the level that keeps the AM detector
    // just below clipping, bounded so the front end can never collapse.
    int16_t currentGain = gain_table[gain_table_index].gain_dB;
    int16_t desiredGain = currentGain - diff_dB;
    if (desiredGain > 0)                   desiredGain = 0;
    if (desiredGain < AM_FIX_MIN_GAIN_DB)  desiredGain = AM_FIX_MIN_GAIN_DB;

    // Hysteresis: asymmetric. Strong signal (front end clipping) attacks
    // immediately; raising gain reacts to small errors so fading stations
    // recover fast; lowering gain still needs a healthy overshoot.
    int16_t err_dB = diff_dB;
    if (err_dB < 0) err_dB = -err_dB;
    if (diff_dB > 0) {
        hold_counter = 0;
    } else if (err_dB < 2) {
        hold_counter = 10;
    }
    // else: keep existing hold (slow decay path) and wait for a strong error

    if (hold_counter == 0) {
        // Pick the entry (skipping the special rows 0-1, which include the
        // -93 dB value) whose gain is closest to the target.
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
            // Raising gain (weak signal): short 120 ms settle so weak carriers
            // recover quickly. Lowering gain: conservative 300 ms settle.
            const bool raising = gain_table[best].gain_dB > gain_table[gain_table_index].gain_dB;
            gain_table_index = best;
            hold_counter     = raising ? 7 : 20;
        }
    }

    gain_table_index_prev = gain_table_index;
    BK4819_WriteRegister(BK4819_REG_13, gain_table[gain_table_index].reg_val);

    AM_fix_noise_gate(rssi);
}
