/* quickmenu.c — lean Quick Menu for the rewrite.
 * Scope: Quick menu + entry points only (CLOSE CALL + LIGHT + EXIT).
 * Display/keys are vendor-stubbed (L1); structure mirrors Sonic's
 * MAIN_QuickMenu item/dispatch shape so entry wiring is a drop-in.
 */
#include "port_abi.h"
#include "../vendor_shim.h"

void APP_RunCloseCall(void);

typedef enum {
    QM_CLOSE_CALL = 0,
    QM_LIGHT,
    QM_EXIT,
    QM_N_ITEMS,
} qm_item_t;

static const char *const qm_labels[QM_N_ITEMS] = {
    "CLOSE CALL",
    "LIGHT",
    "EXIT",
};

static uint8_t qm_cursor = 0;
static bool qm_light_on = false;

static void qm_render(void)
{
    char line[24];
    uint8_t i;
    UI_DisplayClear();
    UI_PrintStringSmallBold("QUICK MENU", 0, 0, 0);
    for (i = 0; i < QM_N_ITEMS; i++) {
        snprintf_(line, sizeof(line), "%c %s", i == qm_cursor ? '>' : ' ',
            qm_labels[i]);
        UI_PrintStringSmallNormal(line, 0, 0, (uint8_t)(i + 1));
    }
    ST7565_BlitFullScreen();
}

void APP_RunQuickMenu(void)
{
    bool done = false;
    unsigned hold = 0;
    KEY_Code_t last = KEY_INVALID;
    qm_render();
    while (!done) {
        PORT_FeedWatchdog();
        KEY_Code_t k = KEYBOARD_GetKey();
        bool pressed = (k != KEY_INVALID && k != last);
        bool held = (k != KEY_INVALID && k == last && ++hold > 15);
        last = k;
        if (k == KEY_INVALID) hold = 0;
        if (pressed || held) {
            hold = 0;
            switch (k) {
            case KEY_UP:
                qm_cursor = (uint8_t)((qm_cursor + QM_N_ITEMS - 1) % QM_N_ITEMS);
                qm_render();
                break;
            case KEY_DOWN:
                qm_cursor = (uint8_t)((qm_cursor + 1) % QM_N_ITEMS);
                qm_render();
                break;
            case KEY_MENU:
                if (qm_cursor == QM_CLOSE_CALL) {
                    APP_RunCloseCall();
                    qm_render();
                } else if (qm_cursor == QM_LIGHT) {
                    qm_light_on = !qm_light_on;
                    BACKLIGHT_SetBrightness(qm_light_on ? gEeprom.BACKLIGHT_MAX
                        : gEeprom.BACKLIGHT_MIN);
                    BACKLIGHT_Update();
                    qm_render();
                } else {
                    done = true;
                }
                break;
            case KEY_EXIT:
            case KEY_PTT:
                done = true;
                break;
            default:
                break;
            }
        }
        SYSTEM_DelayMs(20);
    }
}
