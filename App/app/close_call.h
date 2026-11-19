#ifndef CLOSE_CALL_H
#define CLOSE_CALL_H

#include <stdint.h>
#include <stdbool.h>

void APP_RunCloseCall(void);

// Minimum-dBm capture thresholds (persisted in the Close Call flash record at
// 0x00A160): Close Call, spectrum band/PMR/range scans, the spectrum channel
// scan and the airband (AIRBAND SCAN / any scan inside 108-137 MHz) each
// keep their own value.
enum {
    SPEC_CTX_BAND = 0,      // band / range / preset scans
    SPEC_CTX_CHANNELS,      // memory-channel scan (and MIL LIST)
    SPEC_CTX_AIR,           // civil airband 108-137 MHz
};
int16_t  SPECTRUM_GetMinDbm(uint8_t ctx);
void     SPECTRUM_AdjustMinDbm(uint8_t ctx, int8_t dir);
uint16_t SPECTRUM_GateRaw(int16_t minDbm, int16_t corr_dB, uint16_t floor);
void SPECTRUM_SaveParams(void);
void SPECTRUM_LoadParams(void);

#endif
