#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#include "driver/py25q16.h"
#include "misc.h"
#include "radio.h"
#include "settings.h"
#include "frequencies.h"
#include "app/spectrum.h"
#include "app/channel_seed.h"

// ============================================================
// Airband channel seed
//
// Written ONLY when the channel area is empty (fresh device, or a radio whose
// channels were already erased by an older firmware's RESET ALL). The seed is
// a compact, editable starting set:
//   list 1  GEN AV    - general aviation / unicom / FSS / glider / heli
//   list 2  CIVIL AIR - civil ATC (US tower/ground/ATIS/center samples + intl)
//   list 3  MIL AIR   - military air working freqs (VHF; 243.0 guard included,
//                       the RX chain covers 174-350 MHz in AM)
//   list 4  ALL       - every seeded channel duplicated under one list
//
// Channel records follow SETTINGS_SaveChannel()'s 16-byte layout; attributes
// are 2-byte ChannelAttributes_t with the scanlist byte filled in.
// ============================================================

#define SEED_FREQ(_mhz_x10)  (_mhz_x10)   // document: values are in 10 Hz units

// --- list 1: general aviation ---
static const uint32_t seedGenAv[] = {
    12150000,  // GUARD (emergency)
    12200000,  // FSS RCO
    12210000,  // FSS ASEL
    12220000,  // FSS
    12230000,  // FSS
    12250000,  // FSS RCO
    12255000,  // FSS RCO
    12260000,  // GCO
    12265000,  // FSS/RCO
    12270000,  // CTAF
    12272500,  // UNICOM
    12275000,  // air-to-air
    12280000,  // CTAF/UNICOM
    12285000,  // UNICOM
    12290000,  // MULTICOM
    12292500,  // UNICOM
    12295000,  // UNICOM (E)
    12297500,  // UNICOM
    12302500,  // heli UNICOM
    12305000,  // UNICOM
    12310000,  // heli
    12330000,  // glider
    12350000,  // glider/touring
    12345000,  // air-to-air GA
};
#define SEED_GEN_AV_N (sizeof(seedGenAv) / sizeof(seedGenAv[0]))

// --- list 2: civil air ---
static const uint32_t seedCivil[] = {
    11805000,  // TWR
    11815000,  // TWR
    11830000,  // TWR
    11845000,  // TWR
    11850000,  // LHR TWR
    11875000,  // TWR
    11880000,  // APP
    11900000,  // ATIS
    11910000,  // TWR
    11922500,  // AMS TWR
    11935000,  // APP
    11990000,  // APP
    12035000,  // APP
    12065000,  // ATIS
    12090000,  // TWR
    12110000,  // TWR
    12130000,  // APP
    12150000,  // GUARD
    12165000,  // GND
    12170000,  // GND
    12190000,  // GND
    12370000,  // CLR
    12390000,  // ATIS
    12430000,  // DEP
    12465000,  // APP
    12500000,  // APP
    12520000,  // CTR
    12540000,  // APP
    12565000,  // CTR
    12600000,  // CTR
    12670000,  // CTR
    12725000,  // CTR
    12785000,  // CTR
    12825000,  // CTR
    12875000,  // CTR
    12925000,  // CTR
    13030000,  // CTR
    13180000,  // CTR
    13225000,  // CTR
    13275000,  // CTR
    13325000,  // CTR
    13525000,  // CTR
};
#define SEED_CIVIL_N (sizeof(seedCivil) / sizeof(seedCivil[0]))

// --- list 3: military air (VHF working freqs; 243.0 = UHF guard) ---
static const uint32_t seedMil[] = {
    12087500,  // mil working
    12108500,  // mil working
    12485000,  // mil working
    12525000,  // mil working
    12815000,  // mil working
    12842500,  // air refueling
    12882500,  // air refueling
    13215000,  // mil working
    13417500,  // mil working
    13612500,  // mil working
    24300000,  // UHF guard (RX covers 174-350 in AM)
};
#define SEED_MIL_N (sizeof(seedMil) / sizeof(seedMil[0]))

// Scan list numbers (1-based, stored in the attribute byte).
#define SL_GEN    1
#define SL_CIVIL  2
#define SL_MIL    3
#define SL_ALL    4

// Channel allocation (0-based MR indices). Gaps are left so the user can
// edit without colliding.
#define CH_BASE_GEN    0
#define CH_BASE_CIVIL  30
#define CH_BASE_MIL    80
#define CH_BASE_ALL    100

#define SEED_LIST_NAMES { "GEN AV", "CIVIL AIR", "MIL AIR", "ALL" }

static void SeedWriteChannel(uint16_t ch, uint32_t freq, uint8_t scanlist)
{
    uint8_t rec[16];
    memset(rec, 0, sizeof(rec));

    rec[0] = (uint8_t)(freq);
    rec[1] = (uint8_t)(freq >> 8);
    rec[2] = (uint8_t)(freq >> 16);
    rec[3] = (uint8_t)(freq >> 24);
    rec[11] = (MODULATION_AM << 4);          // airband seed is AM
    // rec[12]: busy lock 0, low power, wide-ish bandwidth bit left 0
    rec[14] = 0;                             // default step

    PY25Q16_WriteBuffer(ADRESS_CHANNELS + ((uint32_t)ch * 16), rec, 16, false);

    ChannelAttributes_t att = {
        .band      = BAND2_108MHz,           // airband
        .compander = 0,
        .unused_1  = 0,
        .unused_2  = 0,
        .exclude   = 0,
        .scanlist  = scanlist,
    };
    PY25Q16_WriteBuffer(ADRESS_CHANNELS_ATTRIBUTES + ((uint32_t)ch * 2),
                        &att.__val, 2, false);
}

static void SeedWriteName(uint16_t ch, const char *name)
{
    uint8_t buf[16] = {0};
    for (uint8_t i = 0; i < 10 && name[i]; i++) buf[i] = (uint8_t)name[i];
    PY25Q16_WriteBuffer(ADRESS_CHANNELS_NAMES + ((uint32_t)ch * 16), buf, 16, false);
}

static bool SeedAreaIsEmpty(void)
{
    // Consider the area empty when none of the first records carry a
    // frequency: a partially-used radio is never touched.
    for (uint16_t ch = 0; ch < 16; ch++) {
        uint32_t f = 0xFFFFFFFFu;
        PY25Q16_ReadBuffer(ADRESS_CHANNELS + ((uint32_t)ch * 16), &f, sizeof(f));
        if (f != 0xFFFFFFFFu && f != 0) return false;
    }
    return true;
}

void CHANNEL_SEED_Run(void)
{
    if (!SeedAreaIsEmpty()) return;

    static const char listNames[4][10] = SEED_LIST_NAMES;

    // List names live in the shared bank (CHIRP/uart use the same location).
    PY25Q16_WriteBuffer(0x008900, listNames, sizeof(listNames), false);

    // Keep a RAM copy alive too (menu/F+7 read it before any reboot).
    memcpy(gListName, listNames, sizeof(listNames));

    const uint16_t nGA = SEED_GEN_AV_N;
    const uint16_t nCV = SEED_CIVIL_N;
    const uint16_t nML = SEED_MIL_N;
    uint16_t ch = CH_BASE_ALL;

    // --- GEN AV ---
    for (uint16_t i = 0; i < nGA; i++) {
        SeedWriteChannel(CH_BASE_GEN + i, seedGenAv[i], SL_GEN);
    }
    // --- CIVIL AIR ---
    for (uint16_t i = 0; i < nCV; i++) {
        SeedWriteChannel(CH_BASE_CIVIL + i, seedCivil[i], SL_CIVIL);
    }
    // --- MIL AIR ---
    for (uint16_t i = 0; i < nML; i++) {
        SeedWriteChannel(CH_BASE_MIL + i, seedMil[i], SL_MIL);
    }
    // --- ALL: duplicates of everything under one list ---
    for (uint16_t i = 0; i < nGA; i++, ch++) {
        SeedWriteChannel(ch, seedGenAv[i], SL_ALL);
        SeedWriteName(ch, "GA");
    }
    for (uint16_t i = 0; i < nCV; i++, ch++) {
        SeedWriteChannel(ch, seedCivil[i], SL_ALL);
        SeedWriteName(ch, "CIV");
    }
    for (uint16_t i = 0; i < nML; i++, ch++) {
        SeedWriteChannel(ch, seedMil[i], SL_ALL);
        SeedWriteName(ch, "MIL");
    }

    // Names for the primary list entries.
    for (uint16_t i = 0; i < nGA; i++) SeedWriteName(CH_BASE_GEN + i, "GA");
    for (uint16_t i = 0; i < nCV; i++) SeedWriteName(CH_BASE_CIVIL + i, "CIV");
    for (uint16_t i = 0; i < nML; i++) SeedWriteName(CH_BASE_MIL + i, "MIL");

    // Scan-list enable lives in the old spectrum engine; the replacement
    // engine has no scan lists (the per-channel attributes are still seeded).
}
