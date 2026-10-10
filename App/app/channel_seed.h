#ifndef CHANNEL_SEED_H
#define CHANNEL_SEED_H

#include <stdbool.h>

// Writes the built-in airband channel seed when the channel area is empty
// (fresh device or after a full reset on older firmware). Called from
// SETTINGS_FactoryReset(true). Lists seeded:
//   1 GEN AV   - general aviation
//   2 CIVIL AIR- civil ATC
//   3 MIL AIR  - military air (VHF only; UHF mil band is out of reach)
//   4 ALL      - every seeded channel
void CHANNEL_SEED_Run(void);

#endif
