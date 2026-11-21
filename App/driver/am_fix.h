#ifndef AM_FIX_H
#define AM_FIX_H

#include <stdbool.h>
#include <stdint.h>

void AM_fix_init(void);
void AM_fix_reset(void);
void AM_fix_enable(bool on);
bool AM_fix_isEnabled(void);
void AM_Fix_10ms(void);
void AM_Fix_Process(uint32_t freq);
// Same servo for callers that run it at another rate or without the noise
// gate: ticks10ms = time since the previous call in 10 ms ticks (the hold /
// window timers count in those), gate = run the RSSI noise gate (mute).
void AM_Fix_ProcessTicks(uint32_t freq, uint8_t ticks10ms, bool gate);
void AM_fix_apply_gain(void);
void AM_fix_mute_audio(bool mute);
bool AM_fix_GateIsOpen(void);
int8_t AM_fix_GetGain_dB(void);
// RADIO_SetupRegisters: the RSSI squelch thresholds just programmed (REG_78)
void AM_fix_set_squelch_base(uint8_t open, uint8_t close);

#endif
