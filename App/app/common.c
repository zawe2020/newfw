
#include "functions.h"
#include "misc.h"
#include "settings.h"
#include "ui/inputbox.h"
#include "ui/ui.h"

void COMMON_KeypadLockToggle() 
{

    if (gScreenToDisplay != DISPLAY_MENU &&
        gCurrentFunction != FUNCTION_TRANSMIT)
    {   // toggle the keyboad lock


        gEeprom.KEY_LOCK = !gEeprom.KEY_LOCK;

        gRequestSaveSettings = true;
    }
}

void COMMON_SwitchVFOs()
{
    gEeprom.TX_VFO ^= 1;

    // Dual VFO: the active VFO's channel lives in the shared
    // ScreenChannel/MrChannel pair; restore the new VFO's own channel.
    gEeprom.ScreenChannel = gEeprom.VfoInfo[gEeprom.TX_VFO].CHANNEL_SAVE;
    if (IS_MR_CHANNEL(gEeprom.ScreenChannel))
        gEeprom.MrChannel = gEeprom.ScreenChannel;
    SETTINGS_SaveVfoIndices();

    if (gInputBoxIndex > 0) {
        gInputBoxIndex = 0;
        gHasVfoBackup = false;
    }

    gRequestSaveSettings  = 1;
    gFlagReconfigureVfos  = true;

    gRequestDisplayScreen = DISPLAY_MAIN;
}

void COMMON_SwitchVFOMode()
{
        if (gInputBoxIndex > 0) {
            gInputBoxIndex = 0;
            gHasVfoBackup = false;
        }

        if (IS_MR_CHANNEL(gTxVfo->CHANNEL_SAVE))
        {   // swap to frequency mode
            gEeprom.ScreenChannel = FREQ_CHANNEL;
            gRequestSaveVFO            = true;
            gVfoConfigureMode          = VFO_CONFIGURE_RELOAD;
            return;
        }

        uint16_t Channel = RADIO_FindNextChannel(gEeprom.MrChannel, 1, false, gEeprom.TX_VFO);
        if (Channel != 0xFFFF)
        {   // swap to channel mode
            gEeprom.ScreenChannel = Channel;
            gRequestSaveVFO     = true;
            gVfoConfigureMode   = VFO_CONFIGURE_RELOAD;
            return;
        }
    
}