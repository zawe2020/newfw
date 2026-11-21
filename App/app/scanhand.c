#include <stddef.h>

#include "app/scanhand.h"
#include "app/spectrum.h"
#ifdef ENABLE_CLOSE_CALL
    #include "app/close_call.h"
#endif
#ifdef ENABLE_FMRADIO
    #include "app/fm.h"
#endif
#ifdef ENABLE_AM_FIX
    #include "driver/am_fix.h"
#endif
#include "driver/bk4819.h"
#include "frequencies.h"
#include "functions.h"
#include "misc.h"
#include "settings.h"
#include "ui/inputbox.h"
#include "ui/ui.h"

// Quiet time on the main screen before the scan resumes: room for a reply.
#define SCANHAND_RESUME_TICKS 6     // x 500 ms = 3 s

static uint8_t     hSource  = SCANHAND_SRC_NONE;   // armed auto-resume source
static uint8_t     hLabelSrc = SCANHAND_SRC_NONE;  // source of the shown label
static uint32_t    hFreq    = 0;
static const char *hName    = NULL;
static uint8_t     hQuiet   = 0;

static const char *SourceName(uint8_t src)
{
    switch (src) {
        case SCANHAND_SRC_CIV:     return "CIV LIST";
        case SCANHAND_SRC_MIL:     return "MIL LIST";
        case SCANHAND_SRC_CIVMIL:  return "CIV+MIL";
        case SCANHAND_SRC_AIRBAND: return "AIRBAND";
        case SCANHAND_SRC_MILAIR:  return "MIL AIR";
        case SCANHAND_SRC_CC:      return "CLOSE CALL";
        default:                   return NULL;
    }
}

void SCANHAND_Start(uint8_t source, uint32_t f, ModulationMode_t mod, const char *name)
{
    const uint8_t v   = gEeprom.TX_VFO;
    VFO_Info_t   *vfo = &gEeprom.VfoInfo[v];

    RADIO_InitInfo(vfo, FREQ_CHANNEL, f);
    vfo->Modulation = mod;

    // Filter: AM (airband / mil air) and the low-VHF tactical FM channels
    // wide; other FM captures (Close Call: PMR, business ...) narrow.
    // (Close Call hand-off exactly as V0.0.108.)
    vfo->CHANNEL_BANDWIDTH = (mod == MODULATION_AM || f < 10800000u)
                                 ? BANDWIDTH_WIDE : BANDWIDTH_NARROW;

    // Step: civil airband on the 8.33 kHz raster, military UHF AM on 25 kHz,
    // FM on 12.5 kHz.
    uint8_t step = STEP_12_5kHz;
    if (mod == MODULATION_AM)
        step = (f >= 10800000u && f <= 13700000u) ? STEP_8_33kHz : STEP_25kHz;
    vfo->STEP_SETTING  = step;
    vfo->StepFrequency = gStepFrequencyTable[step];

    // The main screen loads a VFO from its flash slot (as after typing a
    // frequency): save it there and show VFO mode.
    gEeprom.ScreenChannel = FREQ_CHANNEL;
    SETTINGS_SaveChannel(FREQ_CHANNEL, v, vfo, 2);
    SETTINGS_SaveVfoIndices();
    gVfoConfigureMode    = VFO_CONFIGURE_RELOAD;
    gFlagReconfigureVfos = true;
    gRequestDisplayScreen = DISPLAY_MAIN;

    hSource   = source;
    hLabelSrc = source;
    hFreq     = f;
    hName     = name;
    hQuiet    = 0;
}

void SCANHAND_UserKey(void)
{
    hSource = SCANHAND_SRC_NONE;    // keep the label, stop the auto-resume
}

const char *SCANHAND_Label(void)
{
    if (hLabelSrc == SCANHAND_SRC_NONE || gTxVfo == NULL || gTxVfo->pRX == NULL ||
        gTxVfo->pRX->Frequency != hFreq || !IS_FREQ_CHANNEL(gEeprom.ScreenChannel))
        return NULL;
    return hName ? hName : SourceName(hLabelSrc);
}

const char *SCANHAND_Source(void)
{
    return SCANHAND_Label() ? SourceName(hLabelSrc) : NULL;
}

void SCANHAND_Tick500ms(void)
{
    if (hSource == SCANHAND_SRC_NONE)
        return;

    // Only from a plain main screen: no menu, input, FM radio
    if (gScreenToDisplay != DISPLAY_MAIN || gInputBoxIndex != 0 ||
        INPUTBOX_FrequencyIsActive()
#ifdef ENABLE_FMRADIO
        || gFmRadioMode
#endif
       ) {
        hQuiet = 0;
        return;
    }

    // Someone is talking: stay. On AM the chip squelch can stay open on
    // the noise once the servo has the gain back up; the AM noise gate is
    // what decides whether there is a carrier.
    bool busy = FUNCTION_IsRx();
#ifdef ENABLE_AM_FIX
    if (busy && gRxVfo && gRxVfo->Modulation == MODULATION_AM &&
        gEeprom.SQUELCH_LEVEL != 0 && !AM_fix_GateIsOpen())
        busy = false;
#endif
    if (busy) {
        hQuiet = 0;
        return;
    }
    if (++hQuiet < SCANHAND_RESUME_TICKS)
        return;

    const uint8_t src = hSource;
    hSource = SCANHAND_SRC_NONE;    // the scan re-arms it on its next hand-off
    hQuiet  = 0;
    // The quiet main screen may have entered battery save: the BK4829 then
    // sits in its sleep state (REG_37 = 0x1D00, RX enable off). Nobody
    // pressed a key to wake it, and the scans take the chip as they find
    // it: they swept a half-asleep receiver (no graph, nothing heard).
    if (gCurrentFunction == FUNCTION_POWER_SAVE)
        FUNCTION_Select(FUNCTION_FOREGROUND);
    if (gRxIdleMode) {
        BK4819_Conditional_RX_TurnOn_and_GPIO6_Enable();
        gRxIdleMode = false;
    }
    if (src != SCANHAND_SRC_CC)
        SPECTRUM_KeepFloorsOnce();      // seconds later: the floors still hold
    switch (src) {
        case SCANHAND_SRC_CIV:     APP_RunCivListSpectrum();    break;
        case SCANHAND_SRC_MIL:     APP_RunMilListSpectrum();    break;
        case SCANHAND_SRC_CIVMIL:  APP_RunCivMilListSpectrum(); break;
        case SCANHAND_SRC_AIRBAND: APP_RunAirbandSpectrum();    break;
        case SCANHAND_SRC_MILAIR:  APP_RunMilSpectrum();        break;
#ifdef ENABLE_CLOSE_CALL
        case SCANHAND_SRC_CC:      APP_RunCloseCall();          break;
#endif
        default:                   break;
    }
    gRequestDisplayScreen = DISPLAY_MAIN;
    gUpdateDisplay = true;
}
