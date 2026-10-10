#ifndef CLOSE_CALL_H
#define CLOSE_CALL_H

#include <stdint.h>
#include <stdbool.h>

void APP_RunCloseCall(void);

// Shared KA52M DynSQL model (persisted in the Close Call flash record at
// 0x00A160): the spectrum engine uses the same D value so both capture
// gates behave identically.
uint16_t SPECTRUM_GetDynSql(void);
uint16_t SPECTRUM_DynSqlDelta(void);
void SPECTRUM_AdjustDynSql(int8_t dir);
// Channel scan remembers its own D value (kept separate from the band/range
// scan and Close Call shared value in SPECTRUM_GetDynSql).
uint16_t SPECTRUM_GetDynSqlCh(void);
uint16_t SPECTRUM_DynSqlDeltaCh(void);
void SPECTRUM_AdjustDynSqlCh(int8_t dir);
void SPECTRUM_SaveParams(void);
void SPECTRUM_LoadParams(void);

#endif
