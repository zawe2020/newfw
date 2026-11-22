#ifndef APP_LISTSCAN_H
#define APP_LISTSCAN_H

#include <stdbool.h>
#include <stdint.h>

// Main-screen scanner for the aviation lists and ranges (Quick Menu): no
// spectrum screen. The main screen stays up with the scanned frequency, the
// list position, a progress bar and the channel name; a channel that passes
// the radio's own squelch (menu Sql, calibration thresholds per band) is
// tuned on the main screen at once and heard with its squelch, AM servo and
// filters. After the call (2 s quiet) the scan goes on.
enum
{
    LISTSCAN_SRC_NONE = 0,
    LISTSCAN_SRC_CIV,          // CIV LIST
    LISTSCAN_SRC_MIL,          // MIL LIST
    LISTSCAN_SRC_CIVMIL,       // CIV+MIL LIST
    LISTSCAN_SRC_SAT,          // SAT LIST (FM)
    LISTSCAN_SRC_AIRBAND,      // AIRBAND 118.000-136.975, 25 kHz + 8.33 centring
    LISTSCAN_SRC_MILAIR,       // MIL AIR 225.000-399.975, 25 kHz
    LISTSCAN_SRC_PMR,          // PMR446, 16 channels
    LISTSCAN_SRC_UHF,          // UHF 400-470 MHz, 25 kHz + 12.5 kHz centring
    LISTSCAN_SRC_SATCOM,       // SATCOM 243-270 MHz, 25 kHz, FM + AFC
    LISTSCAN_SRC_CHANNELS,     // the memory channels of the active scan list
    LISTSCAN_SRC_RANGE,        // +-1 MHz around the VFO, the VFO's step
    LISTSCAN_SRC_NL,           // NL LIST: Dutch airports, inbound, Dutch mil
};

void LISTSCAN_Start(uint8_t src);
void LISTSCAN_Stop(void);
bool LISTSCAN_Active(void);
bool LISTSCAN_Sweeping(void);
void LISTSCAN_Tick10ms(void);
// A key while scanning. True = consumed (EXIT stop, UP/DOWN skip, SIDE1 block).
bool LISTSCAN_Key(uint8_t key, bool pressed, bool held);

// Main screen, in the other VFO's place: list / position / SQL, the progress
// bar and the channel name.
void LISTSCAN_Draw(uint8_t line);

#endif
