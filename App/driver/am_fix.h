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
void AM_fix_apply_gain(void);
void AM_fix_mute_audio(bool mute);
bool AM_fix_GateIsOpen(void);
int8_t AM_fix_GetGain_dB(void);

#endif
