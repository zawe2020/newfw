/* Copyright 2023 Dual Tachyon
 * Licensed under the Apache License, Version 2.0
 */

#include <string.h>
#include "nav_invert.h"

#include "app/action.h"
#include "app/listscan.h"
#include "app/app.h"
#include "app/common.h"
#ifdef ENABLE_FMRADIO
    #include "app/fm.h"
#endif
#include "app/generic.h"
#include "app/main.h"

#ifdef ENABLE_SPECTRUM
#include "app/spectrum.h"
#endif

#ifdef ENABLE_CLOSE_CALL
#include "app/close_call.h"
#endif


#include "board.h"
#include "driver/bk4819.h"
#include "driver/keyboard.h"
#include "external/printf/printf.h"
#include "frequencies.h"
#include "misc.h"
#include "radio.h"
#include "settings.h"
#include "driver/py25q16.h"
#include "driver/st7565.h"
#include "driver/system.h"
#include "ui/helper.h"

// ── Save current VFO frequency to first free memory channel ──────────────────
static void SaveFreqToFreeChannel(void)
{
    if (!IS_FREQ_CHANNEL(gTxVfo->CHANNEL_SAVE))
        return;

    uint32_t f = gTxVfo->pRX->Frequency;
    if (f < 1000000)
        return;

    int freeCh = -1;
    int firstEmptyCh = -1;

    // One loop to find either a duplicate or the first empty channel
    for (uint16_t i = MR_CHANNEL_FIRST; i <= MR_CHANNEL_LAST; i++) {
        uint32_t chf = SETTINGS_FetchChannelFrequency(i);
        
        // If the frequency already exists, it is our priority target (overwrite it)
        if (chf == f) {
            freeCh = (int)i;
            break; 
        }
        
        // Remember the first empty channel found (if the frequency does not exist anywhere)
        if (firstEmptyCh == -1 && (chf == 0xFFFFFFFF || chf == 0)) {
            firstEmptyCh = (int)i;
        }
    }

    // If the frequency was not found, use the remembered first empty channel
    if (freeCh == -1) {
        freeCh = firstEmptyCh;
    }

    // Save and display the pop-up
    if (freeCh >= 0) {
        SETTINGS_SaveChannel((uint16_t)freeCh, gEeprom.TX_VFO, gTxVfo, 2);
        MR_InvalidateChannelAttributesCache();
        
        char chStr[16];
        sprintf(chStr, "SAVE CH:%d", freeCh + 1);
        UI_DisplayPopup(chStr);
        ST7565_BlitLine(2);
        ST7565_BlitLine(3);
        SYSTEM_DelayMs(800);
    } else {
        UI_DisplayPopup("MEM FULL");
        ST7565_BlitLine(2);
        ST7565_BlitLine(3);
        SYSTEM_DelayMs(600);
    }
    
    gRequestDisplayScreen = DISPLAY_MAIN;
    gUpdateDisplay = true;
}

#include "ui/inputbox.h"
#include "ui/ui.h"
#include <stdlib.h>

// ── Delete current MR channel with M confirmation ───────────────────────────
static void DeleteChannelWithConfirm(void)
{
    if (!IS_MR_CHANNEL(gTxVfo->CHANNEL_SAVE))
        return;

    uint16_t ch = gTxVfo->CHANNEL_SAVE;

    // Inverted 2-line popup: line1=DEL CH:N, line2=[M]=YES
    char line1[14];
    sprintf(line1, "DEL CH:%d?", ch + 1);
    // Draw inverted popup on rows 2-3 (line1) and 4-5 ([M]=YES)
    // Row 2-3: channel name, inverted
    memset(gFrameBuffer[2], 0x00, LCD_WIDTH);
    memset(gFrameBuffer[3], 0x00, LCD_WIDTH);
    UI_PrintString(line1, 12, 116, 2, 8);
    for (uint8_t x = 0; x < LCD_WIDTH; x++) {
        gFrameBuffer[2][x] ^= 0xFF;
        gFrameBuffer[3][x] ^= 0xFF;
    }
    // Row 4-5: confirm hint, inverted
    memset(gFrameBuffer[4], 0x00, LCD_WIDTH);
    memset(gFrameBuffer[5], 0x00, LCD_WIDTH);
    UI_PrintString("[M]=YES", 12, 116, 4, 8);
    for (uint8_t x = 0; x < LCD_WIDTH; x++) {
        gFrameBuffer[4][x] ^= 0xFF;
        gFrameBuffer[5][x] ^= 0xFF;
    }
    ST7565_BlitLine(2);
    ST7565_BlitLine(3);
    ST7565_BlitLine(4);
    ST7565_BlitLine(5);

    // Wait for M (confirm) or any other key (cancel)
    // Poll for up to ~3 seconds
    bool confirmed = false;
    for (int t = 0; t < 300; t++) {
        SYSTEM_DelayMs(10);
        KEY_Code_t k = KEYBOARD_Poll();
        if (k == KEY_MENU) { confirmed = true; break; }
        if (k != KEY_INVALID) break; // any other key = cancel
    }

    if (confirmed) {
        SETTINGS_UpdateChannel(ch, NULL, false);
        MR_InvalidateChannelAttributesCache();
        gVfoConfigureMode = VFO_CONFIGURE_RELOAD;
        gFlagResetVfos    = true;
        UI_DisplayPopup("DELETED");
        ST7565_BlitLine(2);
        ST7565_BlitLine(3);
        SYSTEM_DelayMs(600);
    } 
    gRequestDisplayScreen = DISPLAY_MAIN;
    gUpdateDisplay = true;
}

// ── Scanlist toggle ──────────────────────────────────────────────────────────

static void toggle_chan_scanlist(void)
{
    if (!IS_MR_CHANNEL(gTxVfo->CHANNEL_SAVE)) {
        return;
    }

    ChannelAttributes_t *att = MR_GetChannelAttributes(gTxVfo->CHANNEL_SAVE);

    if (att->exclude == true) {
        att->exclude = false;
        MR_SaveChannelAttributesToFlash(gTxVfo->CHANNEL_SAVE, att);
    } else {
        uint8_t scanlist = gTxVfo->SCANLIST_PARTICIPATION;
        scanlist++;
        if (scanlist > MR_CHANNELS_LIST + 1)
            scanlist = 0;
        gTxVfo->SCANLIST_PARTICIPATION = scanlist;
        SETTINGS_UpdateChannel(gTxVfo->CHANNEL_SAVE, gTxVfo, true);
    }

    gVfoConfigureMode = VFO_CONFIGURE;
    gFlagResetVfos    = true;
}

// ── F-key functions ──────────────────────────────────────────────────────────

static void processFKeyFunction(const KEY_Code_t Key, const bool beep)
{
    if (gScreenToDisplay == DISPLAY_MENU) {
        return;
    }
    switch (Key) {
        case KEY_0:
#ifdef ENABLE_FMRADIO
            ACTION_FM();
#endif
            break;

        case KEY_2:
            // F+2: switch between VFO A and B (F4HWN style)
            gVfoConfigureMode = VFO_CONFIGURE;
            COMMON_SwitchVFOs();
            break;

        case KEY_3:
        case KEY_5:
            break;

        case KEY_4:
            if (IS_MR_CHANNEL(gTxVfo->CHANNEL_SAVE)) {
                // F+4 in MR mode: delete with sync confirmation popup
                DeleteChannelWithConfirm();
            } else {
                // F+4 in VFO mode: save frequency to nearest free channel
                SaveFreqToFreeChannel();
            }
            break;
        case KEY_6:
            // F+6: range scan around the VFO (main screen, no spectrum)
            LISTSCAN_Start(LISTSCAN_SRC_RANGE);
            break;

        case KEY_7:
            // F+7: channel scan (memory channels of the active scan list).
            LISTSCAN_Start(LISTSCAN_SRC_CHANNELS);
            break;

        case KEY_8:
            // F+8: band scan (band entries stored in the channel memory).
            SPECTRUM_SetScanSource(2);
            APP_RunSpectrum();
            gRequestDisplayScreen = DISPLAY_MAIN;
            break;

        case KEY_9:
            // F+9: range scan around the VFO (main screen, no spectrum)
            LISTSCAN_Start(LISTSCAN_SRC_RANGE);
            break;
        case KEY_UP:
        case KEY_DOWN:
            break;

        case KEY_SIDE1: {
            uint8_t a = FREQUENCY_GetSortedIdxFromStepIdx(gTxVfo->STEP_SETTING);
            if (a < STEP_N_ELEM - 1)
                gTxVfo->STEP_SETTING = FREQUENCY_GetStepIdxFromSortedIdx(a + 1);
            if (IS_FREQ_CHANNEL(gTxVfo->CHANNEL_SAVE))
                gRequestSaveChannel = 1;
            gVfoConfigureMode = VFO_CONFIGURE;
            gWasFKeyPressed   = false;
            break;
        }

        case KEY_SIDE2: {
            uint8_t b = FREQUENCY_GetSortedIdxFromStepIdx(gTxVfo->STEP_SETTING);
            if (b > 0)
                gTxVfo->STEP_SETTING = FREQUENCY_GetStepIdxFromSortedIdx(b - 1);
            if (IS_FREQ_CHANNEL(gTxVfo->CHANNEL_SAVE))
                gRequestSaveChannel = 1;
            gVfoConfigureMode = VFO_CONFIGURE;
            gWasFKeyPressed   = false;
            break;
        }

        default:
            gUpdateStatus   = true;
            gWasFKeyPressed = false;
            break;
    }
}

// ── Channel move ─────────────────────────────────────────────────────────────

void channelMove(uint16_t Channel)
{
    if (!RADIO_CheckValidChannel(Channel, false, 0)) {
        return;
    }

    gEeprom.MrChannel     = (uint16_t)Channel;
    gEeprom.ScreenChannel = (uint16_t)Channel;
    gVfoConfigureMode           = VFO_CONFIGURE_RELOAD;

    RADIO_ConfigureChannel(gEeprom.TX_VFO, gVfoConfigureMode);
    SETTINGS_SaveVfoIndices();
}

void channelMoveSwitch(void)
{
    if (!IS_MR_CHANNEL(gTxVfo->CHANNEL_SAVE))
        return;

    uint16_t Channel = 0;
    for (uint8_t i = 0; i < gInputBoxIndex; i++)
        Channel = (Channel * 10) + gInputBox[i];

    if ((Channel == 0) && (gInputBoxIndex != 4))
        return;

    if (gInputBoxIndex == 4) {
        gInputBoxIndex     = 0;
        gKeyInputCountdown = 1;
    }

    channelMove(Channel - 1);
    SETTINGS_SaveVfoIndices();
}

// ── Digit keys ───────────────────────────────────────────────────────────────

static void MAIN_Key_DIGITS(KEY_Code_t Key, bool bKeyPressed, bool bKeyHeld)
{
    if (bKeyHeld) {
        if (bKeyPressed) {
            if (gScreenToDisplay == DISPLAY_MAIN) {
                if (gInputBoxIndex > 0) {
                    gInputBoxIndex        = 0;
                    gRequestDisplayScreen = DISPLAY_MAIN;
                }
                if (INPUTBOX_FrequencyIsActive()) {
                    INPUTBOX_FrequencyBegin();
                    gRequestDisplayScreen = DISPLAY_MAIN;
                }

                HideFKeyIcon();
                

                
                if (Key == KEY_0) {
                    const uint8_t Vfo1 = 0;
                    if (IS_MR_CHANNEL(gTxVfo->CHANNEL_SAVE)) {
                        uint32_t mrFreq = gTxVfo->pRX->Frequency;
                        uint8_t  mrBand = gTxVfo->Band;
                        gEeprom.ScreenChannel = FREQ_CHANNEL;
                        SETTINGS_SaveVfoIndices();
                        RADIO_SelectVfos();            
                        gTxVfo->pRX->Frequency = mrFreq;
                        gTxVfo->pTX->Frequency = mrFreq;
                        gTxVfo->Band           = mrBand;
                        SETTINGS_SaveChannel(FREQ_CHANNEL, Vfo1, gTxVfo, 2); 
                        RADIO_ConfigureSquelchAndOutputPower(gTxVfo);
                        RADIO_SetupRegisters(true);
                        gVfoConfigureMode     = VFO_CONFIGURE_RELOAD;
                        gRequestDisplayScreen = DISPLAY_MAIN;
                    }
                return; 
                }

                if (Key == KEY_1) {
                    gEeprom.SQUELCH_LEVEL = (gEeprom.SQUELCH_LEVEL < 9) ? gEeprom.SQUELCH_LEVEL + 1 : 1;
                    gVfoConfigureMode     = VFO_CONFIGURE;
                    gUpdateStatus         = true;
                    gUpdateDisplay        = true;
                    gRequestDisplayScreen = DISPLAY_MAIN;
                    return;
                }
                if (Key == KEY_2) {
                    ACTION_Wn();
                    gRequestDisplayScreen = DISPLAY_MAIN;
                    return;
                }

                // Long 3: STEP
                if (Key == KEY_5) {
                    uint8_t a = FREQUENCY_GetSortedIdxFromStepIdx(gTxVfo->STEP_SETTING);
                    a = (a < STEP_N_ELEM - 1) ? (a + 1) : 0;
                    gTxVfo->STEP_SETTING  = FREQUENCY_GetStepIdxFromSortedIdx(a);
                    gTxVfo->StepFrequency = gStepFrequencyTable[gTxVfo->STEP_SETTING];
                    // Save and apply immediately
                    SETTINGS_SaveChannel(gTxVfo->CHANNEL_SAVE, gEeprom.TX_VFO, gTxVfo, 2);
                    gVfoConfigureMode     = VFO_CONFIGURE;
                    gUpdateStatus         = true;
                    gUpdateDisplay        = true;
                    gRequestDisplayScreen = DISPLAY_MAIN;
                    return;
                }

                // Long 4: power cycle L→M→H→U→L
                if (Key == KEY_4) {
                    ACTION_Power();
                    gRequestDisplayScreen = DISPLAY_MAIN;
                    return;
                }
                if (Key == KEY_3) {
                    ACTION_SwitchDemodul();
                    gRequestDisplayScreen = DISPLAY_MAIN;
                    return;
                }

                if (Key == KEY_6) {
                    gVfoConfigureMode = VFO_CONFIGURE;
                    COMMON_SwitchVFOMode();
                    gScheduleVfoSave = true;
                    SETTINGS_SaveVfoIndices();
                    return;
                }
                if (Key == KEY_7) {
                    if (IS_MR_CHANNEL(gTxVfo->CHANNEL_SAVE)) {
                        toggle_chan_scanlist();
                        gRequestDisplayScreen = DISPLAY_MAIN;
                    } 
                    gWasFKeyPressed = false;
                    return;
                }

                // Long 8: flashlight during RX
                if (Key == KEY_8) {
                    gEeprom.FlashlightOnRX = !gEeprom.FlashlightOnRX;
                    gRequestSaveSettings   = true;
                    gUpdateStatus          = true;
                    gRequestDisplayScreen  = DISPLAY_MAIN;
                    return;
                }

                // Long 9: backlight
                if (Key == KEY_9) {
                    if (gBackLight)
                        ACTION_BackLight();
                    else
                        ACTION_BackLightOnDemand();
                    strcpy(gScreenLightBanner, gBackLight ? "SCRN LGHT ON" : "SCRN LGHT OFF");
                    gScreenLightBannerTicks = 4;   // ~2 s on the 500 ms tick
                    gUpdateDisplay = true;
                    gUpdateStatus  = true;
                    return;
                }
            }
        }
        return;
    }

    if (bKeyPressed) {
        return;
    }

    if (gWasFKeyPressed) {
        // F+digit: route to processFKeyFunction
        gWasFKeyPressed = false;
        HideFKeyIcon();
        processFKeyFunction(Key, true);
        return;
    }

    if (!gWasFKeyPressed) {
        gRequestDisplayScreen = DISPLAY_MAIN;

        if (IS_MR_CHANNEL(gTxVfo->CHANNEL_SAVE)) {
            INPUTBOX_Append(Key);
            gKeyInputCountdown = key_input_timeout_500ms;
            channelMoveSwitch();
            gKeyInputCountdown = key_input_timeout_500ms / 4;
            return;
        }

        if (IS_FREQ_CHANNEL(gTxVfo->CHANNEL_SAVE)) {
            if (!INPUTBOX_FrequencyIsActive()) {
                gInputBoxIndex = 0;
                INPUTBOX_FrequencyBegin();
            }
            INPUTBOX_FrequencyUpdate(Key);
            gKeyInputCountdown = key_input_timeout_500ms / 3;
            return;
        }

        gRequestDisplayScreen = DISPLAY_MAIN;
        return;
    }

    // F + digit
    HideFKeyIcon();
    processFKeyFunction(Key, true);  // beep=true = F-key press (not long press)
}

// ── EXIT key ─────────────────────────────────────────────────────────────────

static void MAIN_Key_EXIT(bool bKeyPressed, bool bKeyHeld)
{
    if (!bKeyHeld && bKeyPressed) {
        return;
    }

    if (bKeyHeld) {
        if (bKeyPressed) {
            gInputBoxIndex        = 0;
            INPUTBOX_FrequencyBegin();
            gRequestDisplayScreen = DISPLAY_MAIN;
        }
        return;
    }

    // released
    if (INPUTBOX_FrequencyIsActive()) {
        INPUTBOX_FrequencyUpdate(KEY_EXIT);
        gKeyInputCountdown = key_input_timeout_500ms;
        gRequestDisplayScreen = DISPLAY_MAIN;
        return;
    }
#ifdef ENABLE_FMRADIO
    if (!gFmRadioMode)
#endif
    {
            if (gInputBoxIndex == 0)
                return;
            gInputBox[--gInputBoxIndex] = 10;
            gKeyInputCountdown = key_input_timeout_500ms;

        gRequestDisplayScreen = DISPLAY_MAIN;
        return;
    }

#ifdef ENABLE_FMRADIO
    ACTION_FM();
#endif
}

// ── F+MENU quick menu ────────────────────────────────────────────────────────

// Screen-light banner: shown for ~2 s after the backlight toggle. Set where
// the toggle happens, counted down in APP_TimeSlice500ms, painted by
// UI_DisplayMain.
char    gScreenLightBanner[16] = "";
uint8_t gScreenLightBannerTicks = 0;

#define QUICK_MENU_ITEMS   18
#define QUICK_MENU_VISIBLE 6

// Returns true when the user picked ADVANCED: the caller then opens the real
// settings menu (returning the choice keeps that request from being
// overwritten by the release path that invoked the modal).
static bool MAIN_QuickMenu(void)
{
    static const char *const labels[QUICK_MENU_ITEMS] = {
        "AIRBAND SCAN",
        "CIV LIST",
        "MIL AIR SCAN",
        "MIL LIST",
        "CIV+MIL LIST",
        "NL LIST",
        "PMR446 SCAN",
        "UHF SCAN",
        "CHANNEL SCAN",
        "BAND SCAN",
        "RANGE SCAN",
        "SATCOM SCAN",
        "SAT LIST",
        "CLOSE CALL",
        "A/B SWITCH",
        "FM RADIO",
        "LIGHT: NORMAL",
        "ADVANCED",
    };

    uint8_t sel = 0;
    bool done = false;
    bool cancelled = false;

    // Wait until the keys that opened the menu are released.
    while (KEYBOARD_GetKey() != KEY_INVALID) {
    }

    while (!done) {
        char line[24];
        UI_DisplayClear();
        UI_PrintStringSmallBold("QUICK MENU", 0, 0, 0);

        uint8_t first = 0;
        if (sel >= QUICK_MENU_VISIBLE)
            first = (uint8_t)(sel - (QUICK_MENU_VISIBLE - 1));

        for (uint8_t row = 0; row < QUICK_MENU_VISIBLE; row++) {
            const uint8_t p = (uint8_t)(first + row);
            if (p >= QUICK_MENU_ITEMS)
                break;

            const char *label = labels[p];
            if (p == QUICK_MENU_ITEMS - 2)   // live backlight state
                label = gBackLight ? "LIGHT: CONT ON" : "LIGHT: NORMAL";

            snprintf(line, sizeof(line), "%c%s", (p == sel) ? '>' : ' ', label);
            if (p == sel)
                UI_PrintStringSmallBold(line, 0, 0, (uint8_t)(row + 1));
            else
                UI_PrintStringSmallNormal(line, 0, 0, (uint8_t)(row + 1));
        }
        ST7565_BlitFullScreen();

        // Wait for a fresh key press, handle it, then wait for its release so
        // a single tap is a single event.
        KEY_Code_t key;
        do {
            key = KEYBOARD_GetKey();
        } while (key == KEY_INVALID);

        switch (key) {
            case KEY_UP:
                sel = (sel == 0) ? (uint8_t)(QUICK_MENU_ITEMS - 1)
                                 : (uint8_t)(sel - 1);
                break;
            case KEY_DOWN:
                sel = (uint8_t)((sel + 1) % QUICK_MENU_ITEMS);
                break;
            case KEY_MENU:
            case KEY_PTT:
                done = true;
                break;
            case KEY_EXIT:
                done = true;
                cancelled = true;
                break;
            default:
                break;
        }

        while (KEYBOARD_GetKey() != KEY_INVALID) {
        }
    }

    if (cancelled) {
        gUpdateStatus = true;
        return false;
    }

    switch (sel) {
        // the aviation scans run on the main screen (app/listscan.c)
        case 0:
            LISTSCAN_Start(LISTSCAN_SRC_AIRBAND);
            break;
        case 1:
            LISTSCAN_Start(LISTSCAN_SRC_CIV);
            break;
        case 2:
            LISTSCAN_Start(LISTSCAN_SRC_MILAIR);
            break;
        case 3:
            LISTSCAN_Start(LISTSCAN_SRC_MIL);
            break;
        case 4:
            LISTSCAN_Start(LISTSCAN_SRC_CIVMIL);
            break;
        case 5:
            LISTSCAN_Start(LISTSCAN_SRC_NL);
            break;
        case 6:
            LISTSCAN_Start(LISTSCAN_SRC_PMR);
            break;
        case 7:
            LISTSCAN_Start(LISTSCAN_SRC_UHF);
            break;
        default:
            break;
    }
    if (sel >= 8)
        sel = (uint8_t)(sel - 8);
    else
        goto quick_done;

    switch (sel) {
        case 0:
            // CHANNEL SCAN: the memory channels of the active list (main screen)
            LISTSCAN_Start(LISTSCAN_SRC_CHANNELS);
            break;
        case 1:
            // BAND SCAN: sweep the stored band entries.
            SPECTRUM_SetScanSource(2);
            APP_RunSpectrum();
            break;
        case 2:
            // RANGE SCAN: +-1 MHz around the VFO frequency (main screen)
            LISTSCAN_Start(LISTSCAN_SRC_RANGE);
            break;
        case 3:
            LISTSCAN_Start(LISTSCAN_SRC_SATCOM);
            break;
        case 4:
            LISTSCAN_Start(LISTSCAN_SRC_SAT);
            break;
        case 5:
#ifdef ENABLE_CLOSE_CALL
            APP_RunCloseCall();
#endif
            break;
        case 6:
            gVfoConfigureMode = VFO_CONFIGURE;
            COMMON_SwitchVFOs();
            break;
        case 7:
#ifdef ENABLE_FMRADIO
            ACTION_FM();
#endif
            break;
        case 8:
            if (gBackLight)
                ACTION_BackLight();
            else
                ACTION_BackLightOnDemand();
            strcpy(gScreenLightBanner, gBackLight ? "SCRN LGHT ON" : "SCRN LGHT OFF");
            gScreenLightBannerTicks = 4;   // ~2 s on the 500 ms tick
            break;
        default:
            // ADVANCED: the real settings menu (what MENU used to open).
            // Do not set the display request here: the release path that
            // invoked this modal sets it from our return value.
            gFlagRefreshSetting = true;
            gUpdateStatus       = true;
            return true;
    }

quick_done:
    gUpdateStatus = true;
    return false;
}

// ── MENU key ─────────────────────────────────────────────────────────────────

static void MAIN_Key_MENU(bool bKeyPressed, bool bKeyHeld)
{
    if (bKeyHeld) {
        if (bKeyPressed) {
            gWasFKeyPressed = false;
            if (gScreenToDisplay == DISPLAY_MAIN) {
                if (gInputBoxIndex > 0) {
                    gInputBoxIndex        = 0;
                    gRequestDisplayScreen = DISPLAY_MAIN;
                }
                if (INPUTBOX_FrequencyIsActive()) {
                    INPUTBOX_FrequencyBegin();
                    gRequestDisplayScreen = DISPLAY_MAIN;
                }
                gUpdateStatus = true;
                ACTION_Handle(KEY_MENU, bKeyPressed, bKeyHeld);
            }
        }
        return;
    }

    if (!bKeyPressed) {
        if (INPUTBOX_FrequencyIsActive()) {
            const uint32_t frequency = INPUTBOX_FrequencyValue();
            if (frequency <= frequencyBandTable[BAND_N_ELEM - 1].upper) {
                const FREQUENCY_Band_t band = FREQUENCY_GetBand(frequency);
                if (gTxVfo->Band != band) {
                    gTxVfo->Band = band;
                    gEeprom.ScreenChannel = FREQ_CHANNEL;
                    SETTINGS_SaveVfoIndices();
                    RADIO_ConfigureChannel(gEeprom.TX_VFO, VFO_CONFIGURE_RELOAD);
                }
                // Airband defaults (ebc81): a 108-137 MHz frequency gets AM and
                // the 8.33 kHz grid - before the rounding, so a typed ICAO
                // channel designator (118.005 / .010 / .015) lands on its carrier.
                if (frequency >= 10800000u && frequency <= 13700000u) {
                    gTxVfo->Modulation = MODULATION_AM;
                    gTxVfo->CHANNEL_BANDWIDTH = RADIO_BestBandwidth(frequency, MODULATION_AM);
                    if (gTxVfo->STEP_SETTING != STEP_8_33kHz) {
                        gTxVfo->STEP_SETTING  = STEP_8_33kHz;
                        gTxVfo->StepFrequency = gStepFrequencyTable[STEP_8_33kHz];
                    }
                }
                gTxVfo->freq_config_RX.Frequency =
                    FREQUENCY_RoundToStep(frequency, gTxVfo->StepFrequency);
                gRequestSaveChannel = 1;
            }
            INPUTBOX_FrequencyBegin();
            gInputBoxIndex = 0;
            gRequestDisplayScreen = DISPLAY_MAIN;
            return;
        }
        gKeyInputCountdown = 1;
        channelMoveSwitch();
        const bool bFlag = !gInputBoxIndex;
        gInputBoxIndex   = 0;

        if (bFlag) {
            // Open the quick menu on the short-press release (the settings
            // menu is reachable from its ADVANCED entry).
            gWasFKeyPressed = false;
            const bool advanced = MAIN_QuickMenu();
            gRequestDisplayScreen = advanced ? DISPLAY_MENU : DISPLAY_MAIN;
        } else {
            gRequestDisplayScreen = DISPLAY_MAIN;
        }
    }
}


// ── UP/DOWN keys ─────────────────────────────────────────────────────────────

static void MAIN_Key_UP_DOWN(bool bKeyPressed, bool bKeyHeld, int8_t Direction)
{
    if (!gEeprom.SET_NAV)
        Direction = -Direction;

#ifdef ENABLE_FEAT_F4HWN
    if (gWasFKeyPressed) {
        processFKeyFunction(Direction == 1 ? KEY_UP : KEY_DOWN, true);
        return;
    }
#endif

    uint16_t Channel = gEeprom.ScreenChannel;

    if (bKeyHeld || !bKeyPressed) {
        if (gInputBoxIndex > 0)
            return;
        if (!bKeyPressed) {
            if (!bKeyHeld || IS_FREQ_CHANNEL(Channel))
                return;
            return;
        }
    } else {
        if (gInputBoxIndex > 0) {
            return;
        }
    }
        {
            if (IS_FREQ_CHANNEL(Channel)) {
                const uint32_t frequency = APP_SetFrequencyByStep(gTxVfo, Direction);
                if (RX_freq_check(frequency) < 0) {
                    return;
                }
                gTxVfo->freq_config_RX.Frequency = frequency;
                BK4819_SetFrequency(frequency);
                BK4819_RX_TurnOn();
                gRequestSaveChannel = 1;
                return;
            }

            uint16_t Next = RADIO_FindNextChannel(Channel + Direction, Direction, false, 0);
            if (Next == 0xFFFF)
                return;
            if (Channel == Next)
                return;
            gEeprom.MrChannel    = Next;
            gEeprom.ScreenChannel = Next;
        }
        gRequestSaveVFO   = true;
        gVfoConfigureMode = VFO_CONFIGURE_RELOAD;
        return;
    
    gPttWasReleased        = true;
}

// ── Main dispatcher ──────────────────────────────────────────────────────────

void MAIN_ProcessKeys(KEY_Code_t Key, bool bKeyPressed, bool bKeyHeld)
{
#ifdef ENABLE_FMRADIO
    if (gFmRadioMode && Key != KEY_PTT && Key != KEY_EXIT) {
        if (!bKeyHeld && bKeyPressed)
        return;
    }
#endif

    switch (Key) {
#ifdef ENABLE_FEAT_F4HWN
        case KEY_SIDE1:
        case KEY_SIDE2:
#endif
        case KEY_0 ... KEY_9:
            MAIN_Key_DIGITS(Key, bKeyPressed, bKeyHeld);
            break;
        case KEY_MENU:
            MAIN_Key_MENU(bKeyPressed, bKeyHeld);
            break;
        case KEY_UP:
        case KEY_DOWN:
            MAIN_Key_UP_DOWN(bKeyPressed, bKeyHeld, NAV_DIR(Key == KEY_UP ? 1 : -1));
            break;
        case KEY_EXIT:
            MAIN_Key_EXIT(bKeyPressed, bKeyHeld);
            break;
        case KEY_STAR:
            if (IS_FREQ_CHANNEL(gTxVfo->CHANNEL_SAVE) &&
                INPUTBOX_FrequencyIsActive() && !bKeyPressed && !bKeyHeld)
                INPUTBOX_FrequencyUpdate(KEY_STAR);
            break;
        case KEY_F:
            GENERIC_Key_F(bKeyPressed, bKeyHeld);
            break;
        case KEY_PTT:
            GENERIC_Key_PTT(bKeyPressed);
            break;
        default:
            break;
    }
}
