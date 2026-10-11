/* Manual CTCSS/DCS tone scan.
 *
 * Programs the BK4819 sub-tone detector through every CTCSS tone (50) and
 * every DCS code (104 normal + 104 inverted) while an FM carrier is present
 * and reports the first detector match. Display-only: the previous RX
 * programming is restored via RADIO_SetupRegisters() on exit/abort.
 */

#include <string.h>

#include "app/tone_scan.h"
#include "dcs.h"
#include "driver/bk4819.h"
#include "driver/keyboard.h"
#include "driver/st7565.h"
#include "driver/system.h"
#include "external/printf/printf.h"
#include "misc.h"
#include "radio.h"
#include "ui/helper.h"

#define TONE_SCAN_CTCSS_MS   120
#define TONE_SCAN_DCS_MS     60

static bool ToneScanAborted(void)
{
    return KEYBOARD_GetKey() == KEY_EXIT;
}

static void ToneScanShow(const char *title, const char *result, const char *progress)
{
    char line[24];
    UI_DisplayClear();
    UI_PrintStringSmallBold(title, 0, 0, 0);
    if (result && result[0]) {
        snprintf(line, sizeof(line), ">%s", result);
        UI_PrintStringSmallBold(line, 0, 0, 3);
    }
    if (progress && progress[0])
        UI_PrintStringSmallNormal(progress, 0, 0, 5);
    UI_PrintStringSmallNormal("EXIT: BACK", 0, 0, 6);
    ST7565_BlitFullScreen();
}

// One detector trial: clear the interrupt flags, wait, re-read.
static bool ToneScanTrial(uint16_t foundBit, uint8_t waitMs)
{
    BK4819_WriteRegister(BK4819_REG_02, 0);
    SYSTEM_DelayMs(waitMs);
    return (BK4819_ReadRegister(BK4819_REG_02) & foundBit) != 0;
}

void APP_RunToneScan(void)
{
    char text[20];
    char prog[20];

    // Wait until the keys that opened the scan are released.
    while (KEYBOARD_GetKey() != KEY_INVALID) {
    }

    if (gRxVfo->Modulation != MODULATION_FM || !g_SquelchLost) {
        ToneScanShow("TONE SCAN", "NO CARRIER", "NEEDS FM RX");
        while (KEYBOARD_GetKey() == KEY_INVALID) {
        }
        while (KEYBOARD_GetKey() != KEY_INVALID) {
        }
        return;
    }

    // --- CTCSS: 50 tones ---
    for (uint8_t i = 0; i < 50; i++) {
        if (ToneScanAborted())
            goto restore;
        snprintf(prog, sizeof(prog), "CT %u/50", (unsigned)(i + 1));
        ToneScanShow("TONE SCAN", "", prog);
        BK4819_SetCTCSSFrequency(CTCSS_Options[i]);
        if (ToneScanTrial((1u << 7), TONE_SCAN_CTCSS_MS)) {
            // Confirm before reporting (avoids falsing on voice energy).
            if (ToneScanTrial((1u << 7), TONE_SCAN_CTCSS_MS)) {
                snprintf(text, sizeof(text), "CT %u.%u",
                         CTCSS_Options[i] / 10, CTCSS_Options[i] % 10);
                ToneScanShow("TONE SCAN", text, "CTCSS FOUND");
                while (KEYBOARD_GetKey() == KEY_INVALID) {
                }
                while (KEYBOARD_GetKey() != KEY_INVALID) {
                }
                goto restore;
            }
        }
    }

    // --- DCS: normal then inverted, 104 codes each ---
    for (uint8_t pass = 0; pass < 2; pass++) {
        const DCS_CodeType_t type = (pass == 0) ? CODE_TYPE_DIGITAL : CODE_TYPE_REVERSE_DIGITAL;
        for (uint8_t i = 0; i < 104; i++) {
            if (ToneScanAborted())
                goto restore;
            snprintf(prog, sizeof(prog), "DCS %s %u/104", (pass == 0) ? "N" : "I", (unsigned)(i + 1));
            ToneScanShow("TONE SCAN", "", prog);
            BK4819_SetCDCSSCodeWord(DCS_GetGolayCodeWord(type, i));
            if (ToneScanTrial((1u << 9), TONE_SCAN_DCS_MS)) {
                if (ToneScanTrial((1u << 9), TONE_SCAN_DCS_MS)) {
                    snprintf(text, sizeof(text), "DCS %03o%c", DCS_Options[i], (pass == 0) ? 'N' : 'I');
                    ToneScanShow("TONE SCAN", text, "DCS FOUND");
                    while (KEYBOARD_GetKey() == KEY_INVALID) {
                    }
                    while (KEYBOARD_GetKey() != KEY_INVALID) {
                    }
                    goto restore;
                }
            }
        }
    }

    ToneScanShow("TONE SCAN", "NO TONE", "DONE");
    while (KEYBOARD_GetKey() == KEY_INVALID) {
    }
    while (KEYBOARD_GetKey() != KEY_INVALID) {
    }

restore:
    // Restore the previous RX programming (tones, masks, gains).
    RADIO_SetupRegisters(true);
}
