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

#include <stdint.h>
#include <string.h>
#include <stdio.h>     // NULL
#include "board.h"
#include "misc.h"
#include "radio.h"
#include "settings.h"
#include "version.h"

#ifdef ENABLE_FEAT_F4HWN
    #ifdef ENABLE_FMRADIO
        #include "app/action.h"
        #include "ui/ui.h"
    #endif
    #ifdef ENABLE_SPECTRUM
        #include "app/spectrum.h"
    #endif
#endif

#include "app/app.h"


#include "driver/backlight.h"
#include "driver/bk4819.h"
#include "driver/gpio.h"
#include "driver/system.h"
#include "driver/systick.h"
#include "driver/py25q16.h"
#ifdef ENABLE_UART
    #include "driver/uart.h"
#endif

#ifdef ENABLE_USB
    #include "py32f071_ll_bus.h"
    #include "driver/vcp.h"
#endif

#include "helper/battery.h"
#include "helper/boot.h"

#include "ui/lock.h"
#include "ui/welcome.h"
#include "ui/menu.h"
#include "ui/helper.h"
#include "driver/st7565.h"

#include "external/printf/printf.h"

void _putchar(__attribute__((unused)) char c)
{

#ifdef ENABLE_UART
    UART_Send((uint8_t *)&c, 1);
#endif

}

void Main(void)
{
    SYSTICK_Init();
    BOARD_Init();

    // Read the button IMMEDIATELY at startup, before lengthy initialization
    boot_counter_10ms = 150;

#ifdef ENABLE_UART
    UART_Init();
    UART_Send(UART_Version, strlen(UART_Version));
#endif
    BK4819_Init();
    BOARD_ADC_GetBatteryInfo(&gBatteryCurrentVoltage, &gBatteryCurrent);
    SETTINGS_InitEEPROM();
    SETTINGS_LoadCalibration();
    // Dual VFO: configure the active VFO from its persisted channel, then
    // bring the inactive VFO up in frequency mode from its own EEPROM slot
    // (A = 0x9000, B = 0x9010) so both display rows/registers are valid.
    RADIO_ConfigureChannel(gEeprom.TX_VFO, VFO_CONFIGURE_RELOAD);
    {
        const unsigned int otherVfo = gEeprom.TX_VFO ^ 1U;
        const uint16_t     scBackup = gEeprom.ScreenChannel;

        gEeprom.ScreenChannel = FREQ_CHANNEL;
        RADIO_ConfigureChannel(otherVfo, VFO_CONFIGURE_RELOAD);
        gEeprom.ScreenChannel = scBackup;

        if (gEeprom.VfoInfo[otherVfo].freq_config_RX.Frequency == frequencyBandTable[0].lower) {
            // Blank slot (first boot after this change): seed a sane default.
            RADIO_InitInfo(&gEeprom.VfoInfo[otherVfo], FREQ_CHANNEL, 44609775);
            SETTINGS_SaveChannel(FREQ_CHANNEL, otherVfo, &gEeprom.VfoInfo[otherVfo], 2);
        }
    }
    RADIO_SelectVfos();
    RADIO_SetupRegisters(true);
    for (unsigned int i = 0; i < ARRAY_SIZE(gBatteryVoltages); i++)
        BOARD_ADC_GetBatteryInfo(&gBatteryVoltages[i], &gBatteryCurrent);
    BATTERY_GetReadings(false);
    BOOT_Mode_t  BootMode = BOOT_GetMode();

    // Erase modes: process immediately, before any settings initialization
    if (BootMode == BOOT_MODE_ERASE_NO_CALIB || BootMode == BOOT_MODE_ERASE)
    {
        BOOT_ProcessMode(BootMode);
        // If we returned (cancelled), continue normal boot
        BootMode = BOOT_MODE_NORMAL;
    }
    // count the number of menu items
    gMenuListCount = 0;
    while (MenuList[gMenuListCount].name[0] != '\0') {
        //if(!gF_LOCK && MenuList[gMenuListCount].menu_id == FIRST_HIDDEN_MENU_ITEM) break;

        gMenuListCount++;
    }
    // wait for user to release all butts before moving on
    if (GPIO_IsPttPressed() ||
         KEYBOARD_Poll() != KEY_INVALID ||
         BootMode != BOOT_MODE_NORMAL)
    {   // keys are pressed
        UI_DisplayReleaseKeys();
        BACKLIGHT_TurnOn();

        // 500ms
        for (int i = 0; i < 50;)
        {
            i = (!GPIO_IsPttPressed() && KEYBOARD_Poll() == KEY_INVALID) ? i + 1 : 0;
            SYSTEM_DelayMs(10);
        }
        gKeyReading0 = KEY_INVALID;
        gKeyReading1 = KEY_INVALID;
        gDebounceCounter = 0;
    }
    #ifdef ENABLE_USB
    VCP_Init(); // USB always active
    #endif

    if (!gChargingWithTypeC && gBatteryDisplayLevel == 0)
    {
        FUNCTION_Select(FUNCTION_POWER_SAVE);

        if (gEeprom.BACKLIGHT_TIME < 61) // backlight is not set to be always on
            BACKLIGHT_TurnOff();    // turn the backlight OFF
        else
            BACKLIGHT_TurnOn();     // turn the backlight ON

        gReducedService = true;
    }
    else
    {
        UI_DisplayWelcome();

        BACKLIGHT_TurnOn();
        if (gEeprom.POWER_ON_DISPLAY_MODE != POWER_ON_DISPLAY_MODE_NONE)
        {   // 2.55 second boot-up screen
            while (boot_counter_10ms > 0)
            {
                if (KEYBOARD_Poll() != KEY_INVALID)
                {   // halt boot beeps
                    boot_counter_10ms = 0;
                    break;
                }
            }
            RADIO_SetupRegisters(true);
        }


        BOOT_ProcessMode(BootMode);

        // GPIO_ClearBit(&GPIOA->DATA, GPIOA_PIN_VOICE_0);

        gUpdateStatus = true;


    }

    #ifdef ENABLE_FEAT_F4HWN_RESUME_STATE
        // Always boot to the main screen: never resume the spectrum scan or
        // the FM radio after a power off/on, even if the radio was scanning
        // when it was switched off.
        gEeprom.CURRENT_STATE = 0;
    #endif
	while (true) {
        if (gNextTimeslice) {
            APP_Update();
            APP_TimeSlice10ms();
            if (gNextTimeslice_500ms) {APP_TimeSlice500ms();}
        }
    }
}
