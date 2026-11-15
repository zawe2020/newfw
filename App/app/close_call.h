#ifndef CLOSE_CALL_H
#define CLOSE_CALL_H

#include <stdint.h>
#include <stdbool.h>

void APP_RunCloseCall(void);

// Minimum-dBm capture thresholds (persisted in the Close Call flash record at
// 0x00A160): Close Call, spectrum band/air/PMR/range scans and the
// spectrum channel scan each keep their own value.
int16_t  SPECTRUM_GetMinDbm(bool channelScan);
void     SPECTRUM_AdjustMinDbm(bool channelScan, int8_t dir);
uint16_t SPECTRUM_GateRaw(int16_t minDbm, int16_t corr_dB, uint16_t floor);
void SPECTRUM_SaveParams(void);
void SPECTRUM_LoadParams(void);

#endif
