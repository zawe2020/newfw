#ifndef APP_SCANHAND_H
#define APP_SCANHAND_H

#include <stdbool.h>
#include <stdint.h>

#include "radio.h"

// Scan-to-main handoff: a scan that finds a signal puts it on the main
// screen (VFO tuned, AM/FM, filter, step), the main screen's receiver plays
// it, and after a quiet spell the same scan resumes. Menu ScnMain ON/OFF.
enum
{
    SCANHAND_SRC_NONE = 0,
    SCANHAND_SRC_CIV,          // CIV LIST
    SCANHAND_SRC_MIL,          // MIL LIST
    SCANHAND_SRC_CIVMIL,       // CIV+MIL LIST
    SCANHAND_SRC_AIRBAND,      // AIRBAND SCAN
    SCANHAND_SRC_MILAIR,       // MIL AIR SCAN
    SCANHAND_SRC_CC,           // Close Call
};

// Tune the current VFO to f with the given demodulation (filter and step
// follow from f / mod), remember where it came from and the channel name
// (may be NULL), and arm the auto-resume. The caller then leaves its screen.
void SCANHAND_Start(uint8_t source, uint32_t f, ModulationMode_t mod, const char *name);

// 500 ms tick on the main screen: resumes the scan after the quiet time.
void SCANHAND_Tick500ms(void);

// A key was pressed: the user takes over, no more auto-resume.
void SCANHAND_UserKey(void);

// Name (or source label) to show on the main screen while the VFO is still
// on the handed-off frequency, else NULL.
const char *SCANHAND_Label(void);
const char *SCANHAND_Source(void);

#endif
