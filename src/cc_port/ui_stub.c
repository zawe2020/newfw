/* ui_stub.c — display / keys / audio-path shims.
 *
 * TODO-FROM-DUMP (limitation L1): vendor display semantics (FUN_08015224
 * takes screen IDs, not text) and key-scan values (keymap lives in the
 * missing tail region) are unknown from the image alone. These shims hold
 * the ABI so the port links; they must be finished from a full flash dump.
 * Nothing here touches the BK chip or flash, so nothing here can brick RF.
 */
#include "port_abi.h"
#include "../vendor_shim.h"

/* ---- display: recorded calls, no vendor screen driven yet ---- */
#define UI_RING 8
static const char *ui_last_text[UI_RING];
static unsigned ui_last_line[UI_RING];
static unsigned ui_ring_head = 0;

static void ui_note(const char *s, unsigned line)
{
    ui_last_text[ui_ring_head % UI_RING] = s;
    ui_last_line[ui_ring_head % UI_RING] = line;
    ui_ring_head++;
}

void UI_PrintStringSmallNormal(const char *s, uint8_t a, uint8_t b, uint8_t line)
{ (void)a; (void)b; ui_note(s, line); }

void UI_PrintStringSmallBold(const char *s, uint8_t a, uint8_t b, uint8_t line)
{ (void)a; (void)b; ui_note(s, line); }

void UI_DisplayFrequency(const char *s, uint8_t x, uint8_t y, bool center)
{ (void)x; (void)y; (void)center; ui_note(s, 0x80); }

void UI_DisplayClear(void)
{
    unsigned i;
    for (i = 0; i < UI_RING; i++) ui_last_text[i] = 0;
}

void ST7565_BlitFullScreen(void)
{
    /* TODO-FROM-DUMP: push recorded text through vendor screen driver. */
}

void BACKLIGHT_SetBrightness(uint8_t b) { (void)b; }
void BACKLIGHT_Update(void) {}

/* ---- audio path: safe no-ops (RX-only; speaker control stays vendor's) -- */
void GPIO_EnableAudioPath(void) {}
void GPIO_DisableAudioPath(void) {}

/* ---- keys: vendor scanner, identity map (WRONG until dump; L1) ---- */
KEY_Code_t KEYBOARD_GetKey(void)
{
    uint32_t raw = VENDOR_KEYSCAN();
    /* TODO-FROM-DUMP: translate vendor key codes via tail keymap.
     * Identity map below is structural only. */
    if (raw == 0x13u) return KEY_INVALID;   /* vendor idle code (main loop) */
    if (raw < KEY_INVALID) return (KEY_Code_t)raw;
    return KEY_INVALID;
}
