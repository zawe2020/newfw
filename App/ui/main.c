/* Copyright 2023 Dual Tachyon
 * https://github.com/DualTachyon
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 *     Unless required by applicable law or agreed to in writing, software
 *     distributed under the License is distributed on an "AS IS" BASIS,
 *     WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *     See the License for the specific language governing permissions and
 *     limitations under the License.
 */

#include "app/scanhand.h"
#include <string.h>
#include <stdlib.h>  // abs()
#include "menu.h"
#include "bitmaps.h"
#include "board.h"
#include "dcs.h"
#include "driver/bk4819.h"
#ifdef ENABLE_AM_FIX
#include "driver/am_fix.h"
#endif
#include "driver/gpio.h"
#include "driver/st7565.h"
#include "external/printf/printf.h"
#include "functions.h"
#include "helper/battery.h"
#include "misc.h"
#include "app/spectrum.h"
#include "app/main.h"
#include "radio.h"
#include "settings.h"
#include "ui/helper.h"
#include "ui/inputbox.h"
#include "ui/main.h"
#include "ui/ui.h"


#ifdef ENABLE_FEAT_F4HWN
    #include "driver/system.h"
#endif

center_line_t center_line = CENTER_LINE_NONE;

// Global S-level for the status bar (0..13, updated in DisplayRSSIBar)
int8_t gSmeterLevel = 0;

#ifdef ENABLE_FEAT_F4HWN
    // static int8_t RxBlink;
    static int8_t RxBlinkLed = 0;
    static int8_t RxBlinkLedCounter;
#endif

static int8_t  RxLine = -1;             // text line carrying the blinking RX marker
static uint32_t RxOnVfofrequency = 0;   // frequency last received (drives the '>>' marker)

const char *VfoStateStr[] = {
       [VFO_STATE_NORMAL]="",
       [VFO_STATE_BUSY]="BUSY",
       [VFO_STATE_BAT_LOW]="BAT LOW",
       [VFO_STATE_TX_DISABLE]="TX DISABLE",
       [VFO_STATE_TIMEOUT]="TIMEOUT",
       [VFO_STATE_ALARM]="ALARM",
       [VFO_STATE_VOLTAGE_HIGH]="VOLT HIGH"
};

// ============================================================================
// DISPLAY HELPER FUNCTIONS
// ============================================================================

#if defined ENABLE_AUDIO_BAR || defined ENABLE_RSSI_BAR

/**
 * @brief Draw a horizontal level bar graph
 * @param xpos X coordinate of bar start
 * @param line Frame buffer line number
 * @param level Current level to display (0-bars)
 * @param bars Maximum bar count
 * 
 * Draws visual representation with filled bars for levels 0-(bars-4)
 * and hollow bars for levels (bars-4) to bars for fine detail
 */
static void DrawLevelBar(uint8_t xpos, uint8_t line, uint8_t level, uint8_t bars)
{
#ifndef ENABLE_FEAT_F4HWN
    const char hollowBar[] = {
        0b01111111,
        0b01000001,
        0b01000001,
        0b01111111
    };
#endif
    
    uint8_t *p_line = gFrameBuffer[line];
    level = MIN(level, bars);

    for(uint8_t i = 0; i < level; i++) {
#ifdef ENABLE_FEAT_F4HWN
        {   // flat solid squares for both MODERN and CLASSIC
            const char hollowBar[] = {
                0b00111110,
                0b00100010,
                0b00100010,
                0b00111110
            };
            const char simpleBar[] = {
                0b00111110,
                0b00111110,
                0b00111110,
                0b00111110
            };
            if(i < bars - 4) {
                memcpy(p_line + (xpos + i * 5), &simpleBar, ARRAY_SIZE(simpleBar));
            } else {
                memcpy(p_line + (xpos + i * 5), &hollowBar, ARRAY_SIZE(hollowBar));
            }
        }
#else
        if(i < bars - 4) {
            for(uint8_t j = 0; j < 4; j++)
                p_line[xpos + i * 5 + j] = (~(0x7F >> (i+1))) & 0x7F;
        }
        else {
            memcpy(p_line + (xpos + i * 5), &hollowBar, ARRAY_SIZE(hollowBar));
        }
#endif
    }
}
#endif

#ifdef ENABLE_AUDIO_BAR

void UI_DisplayAudioBar(void)
{
    if (!gSetting_mic_bar)
        return;
    if (gLowBattery && !gLowBatteryConfirmed)
        return;
    if (gCurrentFunction != FUNCTION_TRANSMIT || gScreenToDisplay != DISPLAY_MAIN
        )
        return;

#ifdef ENABLE_FEAT_F4HWN
    RxBlinkLed = 0;
    RxBlinkLedCounter = 0;
    BK4819_ToggleGpioOut(BK4819_GPIO6_PIN2_GREEN, false);
#endif
    UI_DisplayAudioScope();
}
#endif

// ============================================================================
// AUDIO SCOPE (living equalizer during TX)
// ============================================================================

#define SCOPE_SAMPLES        43
#define SCOPE_NOISE_GATE     50u
#define SCOPE_FLOOR_RISE     2u
#define SCOPE_FLOOR_DROP_SHR 3u
#define SCOPE_VOLUME_MIN     200u

void UI_DisplayAudioScope(void)
{
    static uint16_t g_scope_buf[SCOPE_SAMPLES];
    static uint8_t  g_scope_write  = 0;
    static uint16_t g_scope_floor  = SCOPE_VOLUME_MIN;
    static uint8_t  g_scope_ready  = 0;
    static bool     s_was_tx       = false;

    if (gCurrentFunction != FUNCTION_TRANSMIT) {
        s_was_tx = false;
        return;
    }

    if (!GPIO_IsPttPressed()
#ifdef ENABLE_FEAT_F4HWN
    && !gSetting_set_ptt_session
#endif
    )
        return;

    if (!s_was_tx) {
        for (uint8_t i = 0; i < SCOPE_SAMPLES; i++) g_scope_buf[i] = SCOPE_VOLUME_MIN;
        g_scope_write = 0u;
        g_scope_floor = SCOPE_VOLUME_MIN;
        g_scope_ready = 0;
        s_was_tx      = true;
    }

    if (g_scope_ready >= 7)
        g_scope_buf[g_scope_write] = BK4819_GetVoiceAmplitudeOut();
    else
        g_scope_ready++;

    if (g_scope_buf[g_scope_write] == 0)
        g_scope_buf[g_scope_write] = SCOPE_VOLUME_MIN;

    g_scope_write = (g_scope_write + 1u) % SCOPE_SAMPLES;

    if (gLowBattery && !gLowBatteryConfirmed)
        return;
    if (gScreenToDisplay != DISPLAY_MAIN
        )
        return;

    RxBlinkLed = 0;
    RxBlinkLedCounter = 0;
    BK4819_ToggleGpioOut(BK4819_GPIO6_PIN2_GREEN, false);
    const unsigned int line = 5;
    uint8_t *p_line = gFrameBuffer[line];
    memset(p_line, 0, LCD_WIDTH);

#ifdef ENABLE_FEAT_F4HWN
    // In main-only scope on line=5; clear ONLY one bottom pixel (bit 7)
    // of the lines above to avoid artifacts; clearing the entire line is unnecessary
    if (line > 0) {
        for (uint8_t x = 0; x < LCD_WIDTH; x++)
            gFrameBuffer[line - 1][x] &= ~0x80u;
        ST7565_BlitLine(line - 1);
    }
#endif

    uint16_t min_val = g_scope_buf[0];
    uint16_t max_val = g_scope_buf[0];
    for (uint8_t i = 1u; i < SCOPE_SAMPLES; i++) {
        if (g_scope_buf[i] < min_val) min_val = g_scope_buf[i];
        if (g_scope_buf[i] > max_val) max_val = g_scope_buf[i];
    }

    if (g_scope_floor > min_val)
        g_scope_floor -= ((g_scope_floor - min_val) >> SCOPE_FLOOR_DROP_SHR) + 1u;
    else
        g_scope_floor += SCOPE_FLOOR_RISE;

    const uint16_t range = (max_val > g_scope_floor) ? (max_val - g_scope_floor) : 0u;

    for (uint8_t i = 0u; i < SCOPE_SAMPLES; i++) {
        const uint8_t  idx = (g_scope_write + i) % SCOPE_SAMPLES;
        uint8_t        height = 0u;
        if (range >= SCOPE_NOISE_GATE) {
            const uint16_t v = (g_scope_buf[idx] > g_scope_floor) ? (g_scope_buf[idx] - g_scope_floor) : 0u;
            height = (uint8_t)((uint32_t)v * 7u / range);
        }
        const uint8_t mask = (height > 0u) ? (uint8_t)((0x7Fu << (7u - height)) & 0x7Fu) : 0x40u;
        uint8_t *p_col = &p_line[i * 3u];
        p_col[0] = mask;
        p_col[1] = mask;
    }

    ST7565_BlitLine(line);
}

// ============================================================================
// RSSI SIGNAL STRENGTH DISPLAY
// ============================================================================

/**
 * @brief Display RSSI bar
 * @param now Force immediate screen update
 */
static void DrawSmallPowerBars(uint8_t *p, uint8_t level)
{
    if (level > 6)
        level = 6;

    const uint8_t bar = 0b00111110;

    for (uint8_t i = 0; i <= level; i++)
        memset(p + 2 + i * 3, bar, 2);
}

void DisplayRSSIBar(const bool now)
{
    const unsigned int txt_width = 7 * 8;               // 8 text chars
    const unsigned int bar_x     = 2 + txt_width + 4;   // X coord of bar graph
    const unsigned int line      = 3;                   // dual-watch center line
    uint8_t           *p_line    = gFrameBuffer[line];
    char               str[16];
    uint8_t            oldLine[LCD_WIDTH];

    if (RxLine >= 0)
    {   // blink the RX marker on the receiving VFO row
        static bool clean = false;
        uint8_t *p_line0 = gFrameBuffer[RxLine + 0];

        clean = !clean;

        if (clean) {
            for (uint8_t i = 0; i < sizeof(BITMAP_VFO_Default); i++)
                p_line0[i] = (p_line0[i] & 0x80) | BITMAP_VFO_Default[i];
        } else {
            for (uint8_t i = 0; i < sizeof(BITMAP_VFO_Empty); i++)
                p_line0[i] = (p_line0[i] & 0x80) | BITMAP_VFO_Empty[i];
        }

        ST7565_DrawLine(0, RxLine + 1, p_line0, sizeof(BITMAP_VFO_Default));
    }

    if ((gEeprom.KEY_LOCK && gKeypadLocked > 0) || center_line != CENTER_LINE_RSSI)
        return;     // display is in use

    if (gCurrentFunction == FUNCTION_TRANSMIT ||
        gScreenToDisplay != DISPLAY_MAIN)
        return;     // display is in use

    if (now) {
        memcpy(oldLine, p_line, LCD_WIDTH);
        memset(p_line, 0, LCD_WIDTH);
    }

    int16_t rssi_dBm =
        BK4819_GetRSSI_dBm()
        + dBmCorrTable[gRxVfo->Band];
#ifdef ENABLE_AM_FIX
    // The AM servo attenuates the front end on strong carriers: add the
    // attenuation back, otherwise every strong aircraft reads ~-89 dBm.
    if (gRxVfo->Modulation == MODULATION_AM && AM_fix_isEnabled())
        rssi_dBm -= AM_fix_GetGain_dB();
#endif

    // IARU VHF/UHF S-meter: S9 = -93 dBm, 1 S-unit = 6 dB
    uint8_t s_level    = 0;
    uint8_t overS9dBm  = 0;
    uint8_t overS9Bars = 0;

    if (rssi_dBm >= -93)
        s_level = 9;
    else if (rssi_dBm < -141)
        s_level = 0;
    else
        s_level = (rssi_dBm + 147) / 6;

    if (s_level == 9) {
        // Compute over-S9 dB directly
        overS9dBm  = (uint8_t)MIN(rssi_dBm - (-93), 40);
        overS9Bars = overS9dBm / 10;
    }
    const int16_t display_rssi_dBm = (rssi_dBm > -53) ? -53 : rssi_dBm;

    gSmeterLevel = (int8_t)(s_level + overS9Bars);

    sprintf(str, "% 4d %s", display_rssi_dBm, "dBm");
    GUI_DisplaySmallest(str, 2, 25, false, true);

    if (overS9Bars == 0)
        sprintf(str, "S%d", s_level);
    else
        sprintf(str, "+%02d", overS9dBm);
    UI_PrintStringSmallNormal(str, LCD_WIDTH + 38, 0, line - 1);

    DrawLevelBar(bar_x, line, s_level + overS9Bars, 13);
    if (now && memcmp(oldLine, p_line, LCD_WIDTH) != 0)
        ST7565_BlitLine(line);
}

#ifdef ENABLE_AGC_SHOW_DATA
/**
 * @brief Debug display for AGC internal state
 * @param now Force immediate screen update
 * 
 * Shows AGC gain configuration for troubleshooting RX levels:
 * - AGC enable flag
 * - Gain index
 * - Calculated gain in dB
 * - Signal strength
 * - RSSI raw value
 */
void UI_MAIN_PrintAGC(bool now)
{
    char buf[20];
    memset(gFrameBuffer[3], 0, 128);
    union {
        struct {
            uint16_t _ : 5;
            uint16_t agcSigStrength : 7;
            int16_t gainIdx : 3;
            uint16_t agcEnab : 1;
        };
        uint16_t __raw;
    } reg7e;
    reg7e.__raw = BK4819_ReadRegister(0x7E);
    uint8_t gainAddr = reg7e.gainIdx < 0 ? 0x14 : 0x10 + reg7e.gainIdx;
    union {
        struct {
            uint16_t pga:3;
            uint16_t mixer:2;
            uint16_t lna:3;
            uint16_t lnaS:2;
        };
        uint16_t __raw;
    } agcGainReg;
    agcGainReg.__raw = BK4819_ReadRegister(gainAddr);
    int8_t lnaShortTab[] = {-28, -24, -19, 0};
    int8_t lnaTab[] = {-24, -19, -14, -9, -6, -4, -2, 0};
    int8_t mixerTab[] = {-8, -6, -3, 0};
    int8_t pgaTab[] = {-33, -27, -21, -15, -9, -6, -3, 0};
    int16_t agcGain = lnaShortTab[agcGainReg.lnaS] + lnaTab[agcGainReg.lna] + mixerTab[agcGainReg.mixer] + pgaTab[agcGainReg.pga];

    sprintf(buf, "%d%2d %2d %2d %3d", reg7e.agcEnab, reg7e.gainIdx, -agcGain, reg7e.agcSigStrength, BK4819_GetRSSI());
    UI_PrintStringSmallNormal(buf, 2, 0, 3);
    if(now)
        ST7565_BlitLine(3);
}
#endif

// ============================================================================
// DISPLAY UPDATE TIMESLICE
// ============================================================================

/**
 * @brief 500ms timeslice updates for main display
 * 
 * Called periodically to update display elements that change
 * at slower rates than the main loop (RSSI bar, audio bar, LEDs)
 * 
 * Handles:
 * - RSSI bar updates (every 500ms)
 * - Audio level bar updates
 * - RX LED blinking/indication
 * - End-of-transmission (EOT) visual/audio feedback
 */
void UI_MAIN_TimeSlice500ms(void)
{
    // Only update if main display is active
    if(gScreenToDisplay==DISPLAY_MAIN) {

#ifdef ENABLE_AGC_SHOW_DATA
        // Debug: show AGC data on center line
        UI_MAIN_PrintAGC(true);
        return;
#endif

        // Update RSSI bar during reception
        if(FUNCTION_IsRx()) {
            DisplayRSSIBar(true);
        }
#ifdef ENABLE_FEAT_F4HWN // Blink Green Led for white...
        else if(gSetting_set_eot > 0 && RxBlinkLed == 2)
        {
            if(RxBlinkLedCounter <= 8)
            {
                if(RxBlinkLedCounter % 2 == 0)
                {
                    if(gSetting_set_eot > 1 )
                    {
                        BK4819_ToggleGpioOut(BK4819_GPIO6_PIN2_GREEN, false);
                    }
                }
                else
                {
                    if(gSetting_set_eot > 1 )
                    {
                        BK4819_ToggleGpioOut(BK4819_GPIO6_PIN2_GREEN, true);
                    }
                }
                RxBlinkLedCounter += 1;
            }
            else
            {
                RxBlinkLed = 0;
            }
        }
#endif
    }
}

// ============================================================================
// MAIN DISPLAY RENDERING
// ============================================================================

static void DrawVfoFrequency(uint32_t frequency, unsigned int line)
{
    char text[13];
    sprintf(text, "%03u.%05u", (unsigned)(frequency / 100000), (unsigned)(frequency % 100000));
    UI_PrintString(text, 32, 0, line, 8);
}

void UI_DisplayMainListScan(const UI_MainListScan_t *scan)
{
    const unsigned int active = gEeprom.TX_VFO == 0 ? 0 : 4;
    const unsigned int panel = active == 0 ? 4 : 0;
    char text[22];

    UI_DisplayClear();
    if (gLowBattery && !gLowBatteryConfirmed) {
        UI_DisplayPopup("LOW BATTERY");
        ST7565_BlitFullScreen();
        return;
    }

    memcpy(gFrameBuffer[active], BITMAP_VFO_Default, sizeof(BITMAP_VFO_Default));
    if (scan->frequency)
        DrawVfoFrequency(scan->frequency, active);
    if (scan->receiving)
        GUI_DisplaySmallest("RX", 10, active == 0 ? 1 : 33, false, true);
    GUI_DisplaySmallest(scan->settings, 3, active * 8 + 17, false, true);

    if (scan->lastChannel != NULL) {
        snprintf(text, sizeof(text), scan->receiving ? "%.18s" : "LAST %.13s", scan->lastChannel);
        UI_PrintStringSmallBold(text, 0, 127, 3);
    }

    UI_PrintStringSmallBold(scan->list, 2, 0, panel);
    snprintf(text, sizeof(text), "7 %s", scan->speed);
    UI_PrintStringSmallBoldRight(text, 126, panel);
    if (scan->total) {
        snprintf(text, sizeof(text), "%u/%u", (unsigned)(scan->processed - scan->skipped),
                 (unsigned)scan->total);
    } else {
        strcpy(text, "EMPTY LIST 0/0");
    }
    UI_PrintStringSmallNormal(text, 2, 0, panel + 1);
    if (scan->skipped) {
        snprintf(text, sizeof(text), "%u SKIP", (unsigned)scan->skipped);
        GUI_DisplaySmallest(text, 128, (panel + 1) * 8 + 1, false, true);
    }

    uint8_t *bar = &gFrameBuffer[panel + 2][2];
    const unsigned int width = LCD_WIDTH - 4;
    const unsigned int fill = scan->total ? (uint32_t)(width - 2) * scan->processed / scan->total : 0;
    bar[0] = bar[width - 1] = 0x3e;
    for (unsigned int x = 1; x < width - 1; x++)
        bar[x] = x <= fill ? 0x3e : 0x22;

    ST7565_BlitFullScreen();
}

/**
 * @brief Render main frequency/channel display
 * 
 * This is the primary display showing:
 * - VFO A and VFO B with frequencies/channels
 * - TX/RX status and modulation
 * - Signal strength indicators
 * - TX power and offset information
 * - Scan list assignments
 * - Battery status
 * 
 * Layout (2 VFO mode):
 *  Line 0-1: VFO A frequency/channel + status
 *  Line 2-3: Center line (RSSI, audio, etc.)
 *  Line 4-5: VFO B frequency/channel + status
 *  Line 6-7: Status bar (battery, lock, etc.)
 * 
 * Layout (Main Only mode):
 *  Line 0-3: Active VFO with large frequency display
 *  Line 4-5: Center information (RSSI, audio, etc.)
 *  Line 6: Status/VFO indicator
 */
void UI_DisplayMain(void)
{
    char String[22];

    center_line = CENTER_LINE_NONE;

    // clear the screen
    UI_DisplayClear();

    if (gLowBattery && !gLowBatteryConfirmed) {
        UI_DisplayPopup("LOW BATTERY");
        ST7565_BlitFullScreen();
        return;
    }

    UI_DisplayUnlockKeyboard(3);

    unsigned int activeTxVFO = gRxVfoIsActive ? gEeprom.RX_VFO : gEeprom.TX_VFO;

    for (unsigned int vfo_num = 0; vfo_num < 2; vfo_num++)
    {
        const VFO_Info_t *displayVfo    = &gEeprom.VfoInfo[vfo_num];
        const uint16_t    displayChannel = (vfo_num == gEeprom.TX_VFO)
            ? gEeprom.ScreenChannel : displayVfo->CHANNEL_SAVE;

        const unsigned int line      = (vfo_num == 0) ? 0 : 4;
        const bool         isMainVFO = (vfo_num == gEeprom.TX_VFO);

        // Scan-to-main: the other VFO's place shows where the signal came
        // from and its name (while the VFO is still on that frequency).
        if (!isMainVFO && SCANHAND_Label() != NULL)
        {
            const char *src  = SCANHAND_Source();
            const char *name = SCANHAND_Label();
            char part[20];
            if (src != NULL && src != name)
                UI_PrintStringSmallNormal(src, 0, 0, line);
            // name in bold over up to two rows, broken at a space
            size_t len = strlen(name), cut = len;
            if (len > 18) {
                cut = 18;
                while (cut > 8 && name[cut] != ' ') cut--;
                if (name[cut] != ' ') cut = 18;
            }
            snprintf(part, sizeof(part), "%.*s", (int)cut, name);
            UI_PrintStringSmallBold(part, 0, 0, line + 1);
            if (cut < len) {
                const char *rest = name + cut + (name[cut] == ' ' ? 1 : 0);
                snprintf(part, sizeof(part), "%.18s", rest);
                UI_PrintStringSmallBold(part, 0, 0, line + 2);
            }
            continue;
        }
        uint8_t           *p_line0   = gFrameBuffer[line + 0];
        uint8_t           *p_line1   = gFrameBuffer[line + 1];
        enum Vfo_txtr_mode mode       = VFO_MODE_NONE;

        if (activeTxVFO != vfo_num)
        {   // highlight the selected/used VFO with a marker
            if (isMainVFO)
                memcpy(p_line0 + 0, BITMAP_VFO_Default, sizeof(BITMAP_VFO_Default));
        }
        else
        {   // highlight the selected/used VFO with a marker
            if (isMainVFO)
                memcpy(p_line0 + 0, BITMAP_VFO_Default, sizeof(BITMAP_VFO_Default));
            else
                memcpy(p_line0 + 0, BITMAP_VFO_NotDefault, sizeof(BITMAP_VFO_NotDefault));
        }

        uint32_t frequency = displayVfo->pRX->Frequency;

        if (gCurrentFunction == FUNCTION_TRANSMIT)
        {   // transmitting
            if (activeTxVFO == vfo_num)
            {   // show the TX symbol
                mode = VFO_MODE_TX;
                GUI_DisplaySmallest("TX", 10, line == 0 ? 1 : 33, false, true);
            }
        }
        else
        {   // receiving .. show the RX symbol
            mode = VFO_MODE_RX;
            if (FUNCTION_IsRx()) {
                if (gEeprom.RX_VFO == vfo_num && VfoState[vfo_num] == VFO_STATE_NORMAL) {
                    RxBlinkLed = 1;
                    RxBlinkLedCounter = 0;
                    RxLine = line;
                    RxOnVfofrequency = frequency;
                    if (gRxVfo->Modulation == MODULATION_AM)
                        strcpy(String, "AIR");
                    else if (gRxVfo->Modulation == MODULATION_USB)
                        strcpy(String, "USB");
                    else
                        strcpy(String, "RX");
                    GUI_DisplaySmallest(String, 10, RxLine == 0 ? 1 : 33, false, true);
                }
                else {
                    if (RxBlinkLed == 1)
                        RxBlinkLed = 2;
                }
            }
            else {
                if (RxOnVfofrequency == frequency)
                    GUI_DisplaySmallest(">>", 8, RxLine == 0 ? 1 : 33, false, true);
                if (RxBlinkLed == 1)
                    RxBlinkLed = 2;
            }
        }

        if (IS_MR_CHANNEL(displayChannel))
        {   // channel mode .. show the channel number
            const unsigned int x = 1;
            const bool inputting = gInputBoxIndex != 0 && gEeprom.TX_VFO == vfo_num;
            if (!inputting)
                sprintf(String, "%04u", displayChannel + 1);
            else
                sprintf(String, "%.4s", INPUTBOX_GetAscii());  // show the input text
            UI_PrintStringSmallNormalInverse(String, x, 0, line + 1);
        }
        else if (IS_FREQ_CHANNEL(displayChannel))
        {   // frequency mode .. show the frequency band number
            const unsigned int x = 2;
            const uint8_t f = 1 + displayVfo->Band;
            sprintf(String, "F%u", f);
            UI_PrintStringSmallNormalInverse(String, x, 0, line + 1);
        }

        // ----------------------------------------

        enum VfoState_t state = VfoState[vfo_num];

        if (state != VFO_STATE_NORMAL)
        {
            if (state < ARRAY_SIZE(VfoStateStr))
                UI_PrintString(VfoStateStr[state], 35, 0, line, 8);
        }
        else if (gEeprom.TX_VFO == vfo_num && IS_FREQ_CHANNEL(displayChannel) &&
                 INPUTBOX_FrequencyIsActive())
        {   // user entering a frequency: echo the live inputbox
            UI_PrintString(INPUTBOX_FrequencyGetString(), 32, 0, line, 8);
            continue;
        }
        else
        {
            if (gCurrentFunction == FUNCTION_TRANSMIT)
            {   // transmitting
                if (activeTxVFO == vfo_num)
                    frequency = displayVfo->pTX->Frequency;
            }

            if (IS_MR_CHANNEL(displayChannel))
            {   // it's a channel
                const ChannelAttributes_t *att = MR_GetChannelAttributes(displayChannel);

                const char *displayStr;
                uint8_t xStart = 113; // 3-char name aligned left

                if (att->exclude == false)
                {   // show the scan list assignment symbols
                    uint8_t countList = att->scanlist;
                    if (countList > MR_CHANNELS_LIST + 1)
                        countList = 0;

                    if (countList == MR_CHANNELS_LIST + 1)
                        displayStr = "ALL";
                    else if (countList == 0)
                        displayStr = "OFF";
                    else
                    {   // List 1 to MR_CHANNELS_LIST
                        const char *name = gListName[countList - 1];
                        if (IsEmptyName(name, sizeof(gListName[0]))) {
                            sprintf(String, "%02d", countList);
                            xStart = 117;  // 2-digit number aligned right
                        }
                        else {
                            sprintf(String, "%.3s", name);
                        }
                        displayStr = String;
                    }
                }
                else
                {
                    displayStr = "EX";
                    xStart = 117;
                }

                GUI_DisplaySmallestInverse(displayStr, xStart + 2, line, false, true, 127);

                // compander symbol
                if (att->compander)
                    memcpy(p_line0 + 120 + LCD_WIDTH, BITMAP_compand, sizeof(BITMAP_compand));

                switch (gEeprom.CHANNEL_DISPLAY_MODE)
                {
                    case MDF_FREQUENCY: // show the channel frequency
                        DrawVfoFrequency(frequency, line);
                        break;

                    case MDF_CHANNEL:   // show the channel number
                        sprintf(String, "CH-%04u", displayChannel + 1);
                        UI_PrintString(String, 36, 0, line, 8);
                        break;

                    case MDF_NAME:      // show the channel name
                    case MDF_NAME_FREQ: // show the channel name and frequency
                        SETTINGS_FetchChannelName(String, displayChannel);
                        if (String[0] == 0)
                        {   // no channel name, show the channel number instead
                            sprintf(String, "CH-%04u", displayChannel + 1);
                        }

                        if (gEeprom.CHANNEL_DISPLAY_MODE == MDF_NAME) {
                            String[10] = 0;
                            UI_PrintString(String, 33, 0, line, 8);
                        }
                        else {
                            if (activeTxVFO == vfo_num)
                                UI_PrintStringSmallBold(String, 32 + 4, 0, line);
                            else
                                UI_PrintStringSmallNormal(String, 32 + 4, 0, line);
                            // show the channel frequency below the channel name
                            sprintf(String, "%03u.%05u", frequency / 100000, frequency % 100000);
                            UI_PrintStringSmallNormal(String, 32 + 4, 0, line + 1);
                        }
                        break;
                }
            }
            else
            {   // frequency mode
                DrawVfoFrequency(frequency, line);

                // show the channel symbols
                const ChannelAttributes_t *att = MR_GetChannelAttributes(displayChannel);
                if (att != NULL && att->compander)
                    memcpy(p_line0 + 120 + LCD_WIDTH, BITMAP_compand, sizeof(BITMAP_compand));
            }
        }

        // ----------------------------------------

        {   // show the TX/RX level
            int8_t Level = -1;

            if (mode == VFO_MODE_TX)
            {   // TX power level
                switch (gRxVfo->OUTPUT_POWER)
                {
                    case OUTPUT_POWER_MID:  Level = 4; break;
                    case OUTPUT_POWER_HIGH: Level = 6; break;
                    default:                Level = 2; break;
                }
            }
            else
            if (mode == VFO_MODE_RX)
            {   // RX signal level
                #ifndef ENABLE_RSSI_BAR
                    // bar graph
                    if (gVFO_RSSI_bar_level[vfo_num] > 0)
                        Level = gVFO_RSSI_bar_level[vfo_num];
                #endif
            }
            if (Level >= 0)
                DrawSmallPowerBars(p_line1 + LCD_WIDTH, Level);
        }

        // ----------------------------------------

        String[0] = '\0';
        const VFO_Info_t *vfoInfo = displayVfo;

        // show the modulation symbol
        const char *s = "";
        const char *t = "";
        const ModulationMode_t mod = vfoInfo->Modulation;
        switch (mod) {
            case MODULATION_FM: {
                const FREQ_Config_t *pConfig = (mode == VFO_MODE_TX) ? vfoInfo->pTX : vfoInfo->pRX;
                const unsigned int code_type = pConfig->CodeType;
                const char *code_list[] = {"", "CT", "DC", "DC"};
                if (code_type < ARRAY_SIZE(code_list))
                    s = code_list[code_type];
                if (gCurrentFunction != FUNCTION_TRANSMIT || activeTxVFO != vfo_num)
                    t = gModulationStr[mod];
                break;
            }
            default:
                t = gModulationStr[mod];
                break;
        }

        {
            const FREQ_Config_t *pConfig = (mode == VFO_MODE_TX) ? vfoInfo->pTX : vfoInfo->pRX;
            int8_t shift = 0;

            switch ((int)pConfig->CodeType)
            {
                case 1:
                    sprintf(String, "%u.%u", CTCSS_Options[pConfig->Code] / 10, CTCSS_Options[pConfig->Code] % 10);
                    break;
                case 2:
                case 3:
                    sprintf(String, ((int)pConfig->CodeType == 2) ? "%03oN" : "%03oI", DCS_Options[pConfig->Code]);
                    break;
                default:
                    sprintf(String, "%d.%02uK", vfoInfo->StepFrequency / 100, vfoInfo->StepFrequency % 100);
                    shift = -10;
            }

            if ((s != NULL) && (s[0] != '\0'))
                GUI_DisplaySmallest(s, 58, line == 0 ? 17 : 49, false, true);
            if ((t != NULL) && (t[0] != '\0'))
                GUI_DisplaySmallest(t, 3, line == 0 ? 17 : 49, false, true);
            GUI_DisplaySmallest(String, 68 + shift, line == 0 ? 17 : 49, false, true);
        }

        if (state == VFO_STATE_NORMAL)
        {   // show the TX power
            const char pwr_long[][5] = {"LOW", "MID", "HIGH"};
            GUI_DisplaySmallest(pwr_long[vfoInfo->OUTPUT_POWER], 24, line == 0 ? 17 : 49, false, true);
        }

        if (vfoInfo->freq_config_RX.Frequency != vfoInfo->freq_config_TX.Frequency)
        {   // show the TX offset symbol
            const char dir_list[][2] = {"", "+", "-"};
            const int i = vfoInfo->TX_OFFSET_FREQUENCY_DIRECTION % 3;
            UI_PrintStringSmallNormal(dir_list[i], LCD_WIDTH + 41, 0, line + 1);
        }

        // show the TX/RX reverse symbol
        if (vfoInfo->FrequencyReverse)
            GUI_DisplaySmallest("R", 51, line == 0 ? 17 : 49, false, true);

        {   // show the channel bandwidth
            uint8_t bwIdx = (vfoInfo->CHANNEL_BANDWIDTH <= 1) ? vfoInfo->CHANNEL_BANDWIDTH : 0;
            #ifdef ENABLE_FEAT_F4HWN_NARROWER
                if (bwIdx == 1 && gSetting_set_nfm == 1)
                    bwIdx = 2;
            #endif
            const char *bandWidthNames[] = {"WIDE", "NAR", "NAR+"};
            GUI_DisplaySmallest(bandWidthNames[bwIdx], 91, line == 0 ? 17 : 49, false, true);
        }

        if (isMainVFO) {
            if (gMonitor)
                strcpy(String, "MONI");
            else
                sprintf(String, "SQL%d", gEeprom.SQUELCH_LEVEL);
            GUI_DisplaySmallest(String, 110, line == 0 ? 17 : 49, false, true);
        }
    }

    if (center_line == CENTER_LINE_NONE)
    {   // we're free to use the middle line
        const bool rx = FUNCTION_IsRx();
        if (gSetting_mic_bar && gCurrentFunction == FUNCTION_TRANSMIT) {
            center_line = CENTER_LINE_AUDIO_BAR;
            UI_DisplayAudioBar();
        }
        else if (rx) {
            center_line = CENTER_LINE_RSSI;
            DisplayRSSIBar(false);
        }
    }

    // Bottom status: TX/RX indicator, VFO state, PTT/scrambler tag.
    {
        const bool transmitting = (gCurrentFunction == FUNCTION_TRANSMIT);
        const bool receiving = FUNCTION_IsRx();
        if (transmitting)
            GUI_DisplaySmallestDark("TX", 2, 56, false, false);
        else if (receiving)
            GUI_DisplaySmallestDark("RX", 2, 56, false, false);
    }

    {
        enum VfoState_t state = VfoState[gEeprom.TX_VFO];
        if (state != VFO_STATE_NORMAL) {
            const char *msg = (state < ARRAY_SIZE(VfoStateStr)) ? VfoStateStr[state] : "";
            const uint8_t w = (uint8_t)(strlen(msg) * 8);
            UI_PrintString(msg, (LCD_WIDTH - w) / 2, LCD_WIDTH, 7, 8);
        }
    }

    if (gSetting_set_ptt_session) {
        UI_PrintStringSmallBoldRight("T", 127, 7);
    } else if (gEeprom.SCRAMBLING_TYPE) {
        sprintf(String, "SCR%d", gEeprom.SCRAMBLING_TYPE);
        UI_PrintStringSmallBoldRight(String, 127, 7);
    }

    if (gScreenLightBannerTicks > 0 && gScreenLightBanner[0])
        UI_DisplayPopup(gScreenLightBanner);

    ST7565_BlitFullScreen();
    return;
}
