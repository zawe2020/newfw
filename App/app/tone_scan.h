#ifndef TONE_SCAN_H
#define TONE_SCAN_H

// Manual CTCSS/DCS scan: cycles the BK4819 detector through every tone/code
// while a carrier is present and reports the first match. Display-only:
// the VFO programming is restored on exit.
void APP_RunToneScan(void);

#endif
