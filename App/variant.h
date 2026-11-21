#ifndef VARIANT_H
#define VARIANT_H

// Radio variant (CMake preset): one source, two images with the same
// functions. The calibration is NOT in the firmware: every radio keeps its
// own (flash 0x010000) and the firmware reads it. Per variant: the name on
// the boot / menu screens, the file name and the defaults after a reset.
// Both currently start from the settings that sounded best on the
// UV-K5 V3 in the field tests (AmMode K5, Sql 3, AmNR MID, AmBst ON,
// AMTarg -89); tune a variant's values here.
#ifdef RADIO_K5V3
    #define RADIO_NAME          "UV-K5V3 RADIO"
    #define VAR_AM_MODE         1       // 0 K1, 1 K5, 2 K5+
    #define VAR_SQL             3
    #define VAR_AMNR            2       // 0 OFF, 1 LOW, 2 MID, 3 HIGH
    #define VAR_AM_TARGET       (-89)
    #define VAR_AOD_LEVEL       7       // always-on display: level 7 = 41 %
    #define VAR_AM_AF_BASE      6       // AM audio lift (dB) over the volume
#else
    #define RADIO_NAME          "UV-K1 RADIO"
    #define VAR_AM_MODE         1
    #define VAR_SQL             3
    #define VAR_AMNR            2
    #define VAR_AM_TARGET       (-89)
    #define VAR_AOD_LEVEL       7
    #define VAR_AM_AF_BASE      6
#endif

#endif
