/* Copyright 2025
 */

#include "variant.h"
#include "driver/bk4819-regs.h"
#include <string.h>



#ifdef ENABLE_FMRADIO
    #include "app/fm.h"
#endif

#ifdef ENABLE_AM_FIX
    #include "driver/am_fix.h"
#endif

#include "dcs.h"
#include "driver/bk4819.h"
#include "driver/py25q16.h"
#include "driver/gpio.h"
#include "driver/system.h"
#include "frequencies.h"
#include "functions.h"
#include "helper/battery.h"
#include "misc.h"
#include "radio.h"
#include "settings.h"
#include "ui/menu.h"

//#include "debugging.h"

VFO_Info_t    *gTxVfo;
VFO_Info_t    *gRxVfo;
VFO_Info_t    *gCurrentVfo;
DCS_CodeType_t gCurrentCodeType;
VfoState_t     VfoState[2];

const char gModulationStr[MODULATION_UKNOWN][4] = {
    [MODULATION_FM]="FM",
    [MODULATION_AM]="AM",
    [MODULATION_USB]="USB",

};

    static void AUDIO_ApplyFMProfile(uint8_t profile)
    {   //  | 0x54 || 0x55 |
        static const uint16_t fm_profiles[][2] = {
            {0x9009, 0x3200}, // 0: FLAT
            {0x9009, 0x33A9}, // 1: CLEAN
            {0x9009, 0x3600}, // 2: MID
            {0x8546, 0x3AF0}, // 3: BOOST
            {0x8566, 0x3D00}, // 4: MAX
            {0x9009, 0x3000}, // 5: SOFT (treble roll-off: hiss lives up top)
        };

        if (profile >= ARRAY_SIZE(fm_profiles))
            profile = 0;

        BK4819_WriteRegister(0x54, fm_profiles[profile][0]);
        BK4819_WriteRegister(0x55, fm_profiles[profile][1]);
    }

    static void AUDIO_ApplyAMProfile(uint8_t profile)
    {   //  | 0x2b || 0x2f || 0x54 || 0x55 |
        static const uint16_t am_profiles[][4] = {
            // SHARP (ALPHA test profile) - Narrow IF filter (REG54 bits[14:8]=0, bits[7:0]=9), low IF gain (REG55 bits[11:8]=1, ref=169)
                    // Selective and crisp, best adjacent channel rejection, may sound harsh on strong signals
            {0x0300, 0x9990, 0x9009, 0x31A9},

            // STOCK - Narrow IF filter (REG54 bits[14:8]=0, bits[7:0]=9), moderate IF gain (REG55 bits[11:8]=4, ref=180)
                    // Selective filter with balanced gain, punchy and detailed, good compromise between rejection and sensitivity
            {0x0500, 0x9990, 0x9009, 0x31A9},

            // OPEN - Wide IF filter, moderate-high IF gain (REG55 bits[11:8]=4)
                    // keep the sensitivity of the wide filter without the
                    // low-end boom/clipping of the old gain-8 seed
            {0x0600, 0x9990, 0x8846, 0x34C0},

            // DEEP - Same wide IF filter as OPEN with raised audio reference (REG55 ref=0xAF0):
                    // denser, rounder audio with more body on airband voices
            {0x0600, 0x9990, 0x8846, 0x3AF0}
        };

        if (profile >= ARRAY_SIZE(am_profiles))
            profile = 0;

        BK4819_WriteRegister(0x2b, am_profiles[profile][0]);
        BK4819_WriteRegister(0x2f, am_profiles[profile][1]);
        BK4819_WriteRegister(0x54, am_profiles[profile][2]);
        BK4819_WriteRegister(0x55, am_profiles[profile][3]);
    }

    static void AUDIO_ApplyUSBProfile(void)
    {
        BK4819_WriteRegister(0x54, 0x9009);
        BK4819_WriteRegister(0x55, 0x31A9);
    }

bool RADIO_CheckValidList(uint8_t scanList)
{
    if(scanList == MR_CHANNELS_LIST + 1)
        return true;

    for (uint16_t i = 0; IS_MR_CHANNEL(i); i++) {
        const ChannelAttributes_t* att = MR_GetChannelAttributes(i);
        if(att->scanlist == scanList && att->exclude == false)
        {
            return true;
        }
    }
    return false;
}

void RADIO_NextValidList(int8_t direction)
{
    uint8_t startList = gEeprom.SCAN_LIST_DEFAULT;
    uint8_t attempts = 0;
    const uint8_t MAX_VALUE = MR_CHANNELS_LIST + 1;  // 21 (1-20 lists + Monitor)
    
    do {
        if (direction > 0) {
            // Forward: 1 → 2 → ... → 25 → 1
            gEeprom.SCAN_LIST_DEFAULT = (gEeprom.SCAN_LIST_DEFAULT % MAX_VALUE) + 1;
        } else {
            // Backward: 25 → 24 → ... → 1 → 25
            gEeprom.SCAN_LIST_DEFAULT = ((gEeprom.SCAN_LIST_DEFAULT - 2 + MAX_VALUE) % MAX_VALUE) + 1;
        }
        attempts++;
        
        if (RADIO_CheckValidList(gEeprom.SCAN_LIST_DEFAULT))
            return;
            
    } while (gEeprom.SCAN_LIST_DEFAULT != startList && attempts < MAX_VALUE);
    
    // Safety fallback: switch to ALL mode
    if (!RADIO_CheckValidList(gEeprom.SCAN_LIST_DEFAULT)) {
        gEeprom.SCAN_LIST_DEFAULT = MAX_VALUE;  // ALL (25)
    }
}

bool RADIO_CheckValidChannel(uint16_t channel, bool checkScanList, uint8_t scanList)
{
    const ChannelAttributes_t* att = MR_GetChannelAttributes(channel);

    // return true if the channel appears valid
    if (!IS_MR_CHANNEL(channel))
        return false;
    if (checkScanList && att->exclude == true)
        return false;
    if (att->band > BAND7_470MHz)
        return false;
    if (!checkScanList || (scanList > MR_CHANNELS_LIST && att->scanlist != 0) || (scanList > 0 && att->scanlist == MR_CHANNELS_LIST + 1))
        return true;
    if ((scanList == 0) || (scanList != att->scanlist)) {
        return false;
    }
    
    // Exclude priority channels ONLY if SCAN_LIST_ENABLED is active
    // Otherwise, treat them as normal channels in the list
    if (gEeprom.SCAN_LIST_ENABLED)
    {
        const uint16_t PriorityCh1 = gEeprom.SCANLIST_PRIORITY_CH[0];
        const uint16_t PriorityCh2 = gEeprom.SCANLIST_PRIORITY_CH[1];
        if (PriorityCh1 == channel || PriorityCh2 == channel)
            return false;  // Excluded because it's a priority channel and they are enabled
    }
    
    return true;
}

uint16_t RADIO_FindNextChannel(uint16_t Channel, int8_t Direction, bool bCheckScanList, uint8_t VFO)
{
    for (uint16_t i = 0; IS_MR_CHANNEL(i); i++, Channel += Direction) {
        if (Channel == 0xFFFF) {
            Channel = MR_CHANNEL_LAST;
        } else if (!IS_MR_CHANNEL(Channel)) {
            Channel = MR_CHANNEL_FIRST;
        }

        if (RADIO_CheckValidChannel(Channel, bCheckScanList, VFO)) {
            return Channel;
        }
    }

    return 0xFFFF;
}

void RADIO_InitInfo(VFO_Info_t *pInfo, const uint16_t ChannelSave, const uint32_t Frequency)
{
    memset(pInfo, 0, sizeof(*pInfo));

    pInfo->Band                     = FREQUENCY_GetBand(Frequency);
    pInfo->SCANLIST_PARTICIPATION   = 0;
    pInfo->STEP_SETTING             = STEP_12_5kHz;
    pInfo->StepFrequency            = gStepFrequencyTable[pInfo->STEP_SETTING];
    pInfo->CHANNEL_SAVE             = ChannelSave;
    pInfo->FrequencyReverse         = false;
    pInfo->OUTPUT_POWER             = OUTPUT_POWER_LOW;
    pInfo->freq_config_RX.Frequency = Frequency;
    pInfo->freq_config_TX.Frequency = Frequency;
    pInfo->pRX                      = &pInfo->freq_config_RX;
    pInfo->pTX                      = &pInfo->freq_config_TX;
    pInfo->Compander                = 0;  // off
    pInfo->Modulation = MODULATION_FM;
    RADIO_ConfigureSquelchAndOutputPower(pInfo);
}

void RADIO_ValidateAndSetCode(FREQ_Config_t *pFreq_Config, uint8_t tmp) {
    switch (pFreq_Config->CodeType) {
        default:
        case CODE_TYPE_OFF:
            pFreq_Config->CodeType = CODE_TYPE_OFF;
            tmp = 0;
            break;

        case CODE_TYPE_CONTINUOUS_TONE:
        case CODE_TYPE_DIGITAL:
        case CODE_TYPE_REVERSE_DIGITAL:
            if (tmp > ((pFreq_Config->CodeType == CODE_TYPE_CONTINUOUS_TONE ? ARRAY_SIZE(CTCSS_Options) : ARRAY_SIZE(DCS_Options)) - 1))
                tmp = 0;
            break;
    }
    pFreq_Config->Code = tmp;
    
          /////////////////////////DEBUG//////////////////////////
          //char str[64] = "";sprintf(str, "Code type %d Code %d\r\n",pFreq_Config->CodeType, tmp );LogUart(str);

}

void RADIO_ConfigureChannel(const unsigned int VFO, const unsigned int configure)
{
    VFO_Info_t *pVfo = &gEeprom.VfoInfo[VFO];
    uint16_t channel = gEeprom.ScreenChannel;

    if (IS_VALID_CHANNEL(channel)) {

        if (IS_MR_CHANNEL(channel)) {
            channel = RADIO_FindNextChannel(channel, RADIO_CHANNEL_UP, false, VFO);
            if (channel == 0xFFFF) {
                channel               = FREQ_CHANNEL;
                gEeprom.ScreenChannel = FREQ_CHANNEL;
            }
            else {
                gEeprom.ScreenChannel = channel;
                gEeprom.MrChannel     = channel;
            }
        }
    }
    else
        channel = FREQ_CHANNEL;

    ChannelAttributes_t* att = MR_GetChannelAttributes(channel);
    if (att->__val == 0xFFFF) { // invalid/unused channel
        if (IS_MR_CHANNEL(channel)) {
            gEeprom.ScreenChannel       = FREQ_CHANNEL;
        }

        RADIO_InitInfo(pVfo, channel, frequencyBandTable[0].lower);
        return;
    }

    uint8_t bParticipation;

    if (IS_MR_CHANNEL(channel)) {
        bParticipation = att->scanlist;
    }
    else {
        bParticipation = MR_CHANNELS_LIST + 1;
    }
    pVfo->SCANLIST_PARTICIPATION = bParticipation;
    pVfo->CHANNEL_SAVE            = channel;

    uint32_t base;
    if (IS_MR_CHANNEL(channel))
        base = ADRESS_CHANNELS + channel * 16;
    else
        base = 0x009000U + VFO * 16U;

    if (configure == VFO_CONFIGURE_RELOAD || IS_FREQ_CHANNEL(channel))
    {
        uint8_t tmp;
        uint8_t data[8];
        
        // ***************

        PY25Q16_ReadBuffer(base + 8, data, sizeof(data));

        tmp = data[3] & 0x0F;
        if (tmp > TX_OFFSET_FREQUENCY_DIRECTION_SUB)
            tmp = 0;
        pVfo->TX_OFFSET_FREQUENCY_DIRECTION = tmp;
        tmp = data[3] >> 4;
        if (tmp >= MODULATION_UKNOWN)
            tmp = MODULATION_FM;
        pVfo->Modulation = tmp;

        tmp = data[6];
        if (tmp >= STEP_N_ELEM)
            tmp = STEP_12_5kHz;
        pVfo->STEP_SETTING  = tmp;
        pVfo->StepFrequency = gStepFrequencyTable[tmp];
        
        pVfo->freq_config_RX.CodeType = (data[2] >> 0) & 0x0F;
        pVfo->freq_config_TX.CodeType = (data[2] >> 4) & 0x0F;

        RADIO_ValidateAndSetCode(&pVfo->freq_config_RX, data[0]);
        RADIO_ValidateAndSetCode(&pVfo->freq_config_TX, data[1]);

        if (data[4] == 0xFF)
        {
            pVfo->FrequencyReverse  = false;
            pVfo->CHANNEL_BANDWIDTH = BK4819_FILTER_BW_WIDE;
            pVfo->OUTPUT_POWER      = OUTPUT_POWER_LOW;
            pVfo->BUSY_CHANNEL_LOCK = false;
        }
        else
        {
            const uint8_t d4 = data[4];
            pVfo->FrequencyReverse  = !!((d4 >> 0) & 1u);
            pVfo->CHANNEL_BANDWIDTH = !!((d4 >> 1) & 1u);
            {
                uint8_t pwr = ((d4 >> 2) & 7u);
                // Guard: X=0 is only valid when stored by this firmware.
                // Old firmware had LOW=0 (no X slot), so EEPROM value 0 -> treat as LOW.
                // X (0) is now a valid stored value — do NOT strip it.
                // Only reject truly invalid values (>= LEN but not X).
                if (pwr >= OUTPUT_POWER_LEN)
                    pwr = OUTPUT_POWER_LOW;
                pVfo->OUTPUT_POWER = pwr;
            }
            pVfo->BUSY_CHANNEL_LOCK = !!((d4 >> 5) & 1u);
        }

        // ***************

        struct {
            uint32_t Frequency;
            uint32_t Offset;
        } __attribute__((packed)) info;
        PY25Q16_ReadBuffer(base, &info, sizeof(info));
        if(info.Frequency==0xFFFFFFFF)
            pVfo->freq_config_RX.Frequency = frequencyBandTable[0].lower;
        else
            pVfo->freq_config_RX.Frequency = info.Frequency;

        if (info.Offset >= _1GHz_in_KHz)
            info.Offset = _1GHz_in_KHz / 100;

        pVfo->TX_OFFSET_FREQUENCY = info.Offset;

        // ***************
    }

    uint32_t frequency = pVfo->freq_config_RX.Frequency;
    if (channel == FREQ_CHANNEL)
        frequency = FREQUENCY_RoundToStep(frequency, pVfo->StepFrequency);

    pVfo->freq_config_RX.Frequency = frequency;

    if (!IS_MR_CHANNEL(channel))
        pVfo->TX_OFFSET_FREQUENCY = FREQUENCY_RoundToStep(pVfo->TX_OFFSET_FREQUENCY, pVfo->StepFrequency);

    RADIO_ApplyOffset(pVfo);

    if (IS_MR_CHANNEL(channel))
    {   // 16 bytes allocated to the channel name but only 10 used, the rest are 0's
        SETTINGS_FetchChannelName(pVfo->Name, channel);
    }

    if (!pVfo->FrequencyReverse)
    {
        pVfo->pRX = &pVfo->freq_config_RX;
        pVfo->pTX = &pVfo->freq_config_TX;
    }
    else
    {
        pVfo->pRX = &pVfo->freq_config_TX;
        pVfo->pTX = &pVfo->freq_config_RX;
    }

    pVfo->Compander = att->compander;

    RADIO_ConfigureSquelchAndOutputPower(pVfo);
}

// The chip squelch thresholds of the radio's SQL setting for frequency f, from
// the calibration (VHF / UHF tables): which = 0 open RSSI, 1 close RSSI,
// 2 open noise, 3 close noise, 4 close glitch, 5 open glitch. RSSI in REG_67
// units (0.5 dB, dBm = v / 2 - 160) at the main screen's weak-signal gain.
// SQL 0 (off) answers as SQL 1: the scanners and Close Call need a level.
// Cached per band group and SQL level.
// AM squelch scale (airband, mil air): the calibration RSSI levels span only
// 8 dB from SQL 1 to SQL 9 (VHF 107..123 = -106.5..-98.5 dBm): SQL 3 and
// SQL 8 sounded the same. AM uses its own 4 dB steps, SQL 3 kept where it
// was: open -117 + 4 x SQL dBm (SQL1 -113, SQL3 -105, SQL5 -97, SQL8 -85,
// SQL9 -81), close 3 dB under it. Noise / glitch stay the calibration's.
uint8_t RADIO_AmSqlRssi(uint8_t level, bool close)
{
    if (level == 0) level = 1;
    if (level > 9)  level = 9;
    const int16_t dBm = (int16_t)(-117 + 4 * (int16_t)level) - (close ? 3 : 0);
    return (uint8_t)((dBm + 160) * 2);
}

uint8_t RADIO_SqlThreshold(uint32_t f, uint8_t which, bool am)
{
    if (am && which <= 1)
        return RADIO_AmSqlRssi(gEeprom.SQUELCH_LEVEL, which == 1);
    static uint8_t cache[2][6];
    static uint8_t cacheLvl[2] = {0xFF, 0xFF};
    const uint8_t uhf = FREQUENCY_GetBand(f) >= BAND4_174MHz;
    const uint8_t lvl = gEeprom.SQUELCH_LEVEL ? gEeprom.SQUELCH_LEVEL : 1;
    if (which > 5) which = 0;
    if (cacheLvl[uhf] != lvl) {
        const uint32_t base = (uhf ? 0x010000u : 0x010060u) + lvl;
        for (uint8_t i = 0; i < 6; i++)
            PY25Q16_ReadBuffer(base + i * 0x10u, &cache[uhf][i], 1);
        cacheLvl[uhf] = lvl;
    }
    return cache[uhf][which];
}

void RADIO_ConfigureSquelchAndOutputPower(VFO_Info_t *pInfo)
{

    // *******************************
    // squelch

    FREQUENCY_Band_t Band = FREQUENCY_GetBand(pInfo->pRX->Frequency);
    // 0x1E60 : 0x1E00
    uint32_t Base = (Band < BAND4_174MHz) ? 0x010060 : 0x010000;

    if (gEeprom.SQUELCH_LEVEL == 0)
    {   // squelch == 0 (off)
        pInfo->SquelchOpenRSSIThresh    = 0;     // 0 ~ 255
        pInfo->SquelchOpenNoiseThresh   = 127;   // 127 ~ 0
        pInfo->SquelchCloseGlitchThresh = 255;   // 255 ~ 0

        pInfo->SquelchCloseRSSIThresh   = 0;     // 0 ~ 255
        pInfo->SquelchCloseNoiseThresh  = 127;   // 127 ~ 0
        pInfo->SquelchOpenGlitchThresh  = 255;   // 255 ~ 0
    }
    else
    {   // squelch >= 1
        Base += gEeprom.SQUELCH_LEVEL;           // my eeprom squelch-1
                                                                              // VHF   UHF
        uint8_t *sq_ptrs[6] = {
            &pInfo->SquelchOpenRSSIThresh,       //  50    10
            &pInfo->SquelchCloseRSSIThresh,      //  40     5
            &pInfo->SquelchOpenNoiseThresh,      //  65    90
            &pInfo->SquelchCloseNoiseThresh,     //  70   100
            &pInfo->SquelchCloseGlitchThresh,    //  90    90
            &pInfo->SquelchOpenGlitchThresh      // 100   100
        };

        for(uint8_t i = 0; i < 6; i++) {
            PY25Q16_ReadBuffer(Base + (i * 0x10), sq_ptrs[i], 1);
        }
        if (pInfo->Modulation == MODULATION_AM) {      // AM squelch scale
            pInfo->SquelchOpenRSSIThresh  = RADIO_AmSqlRssi(gEeprom.SQUELCH_LEVEL, false);
            pInfo->SquelchCloseRSSIThresh = RADIO_AmSqlRssi(gEeprom.SQUELCH_LEVEL, true);
        }

        uint16_t noise_open   = pInfo->SquelchOpenNoiseThresh;
        uint16_t noise_close  = pInfo->SquelchCloseNoiseThresh;

#if ENABLE_SQUELCH_MORE_SENSITIVE
        uint16_t rssi_open    = pInfo->SquelchOpenRSSIThresh;
        uint16_t rssi_close   = pInfo->SquelchCloseRSSIThresh;
        uint16_t glitch_open  = pInfo->SquelchOpenGlitchThresh;
        uint16_t glitch_close = pInfo->SquelchCloseGlitchThresh;
        // make squelch more sensitive
        // note that 'noise' and 'glitch' values are inverted compared to 'rssi' values
        rssi_open   = (rssi_open   * 1) / 2;
        noise_open  = (noise_open  * 2) / 1;
        glitch_open = (glitch_open * 2) / 1;

        // ensure the 'close' threshold is lower than the 'open' threshold
        if (rssi_close == rssi_open && rssi_close >= 2)
            rssi_close -= 2;
        if (noise_close == noise_open && noise_close  <= 125)
            noise_close += 2;
        if (glitch_close == glitch_open && glitch_close <= 253)
            glitch_close += 2;

        pInfo->SquelchOpenRSSIThresh    = MIN(rssi_open,    255);
        pInfo->SquelchCloseRSSIThresh   = MIN(rssi_close,   255);
        pInfo->SquelchOpenGlitchThresh  = MIN(glitch_open,  255);
        pInfo->SquelchCloseGlitchThresh = MIN(glitch_close, 255);
#endif

        pInfo->SquelchOpenNoiseThresh   = MIN(noise_open,   127);
        pInfo->SquelchCloseNoiseThresh  = MIN(noise_close,  127);
    }

    // *******************************
    // output power

    Band = FREQUENCY_GetBand(pInfo->pTX->Frequency);

    uint8_t Txp[3];
    
    PY25Q16_ReadBuffer(0x100D0 + (Band * 16) + (pInfo->OUTPUT_POWER * 3), Txp, 3);
    const uint8_t p1 = 4;
	const uint8_t p2 = 1;
	const uint8_t p3 = 70;	
    
    for (uint8_t p = 0; p < 3; p++){
        if (pInfo->OUTPUT_POWER == OUTPUT_POWER_LOW)    Txp[p] /= p1;
		if (pInfo->OUTPUT_POWER == OUTPUT_POWER_MID)    Txp[p] /= p2;
		if (pInfo->OUTPUT_POWER == OUTPUT_POWER_HIGH)   Txp[p] += p3;
    }


    pInfo->TXP_CalculatedSetting = FREQUENCY_CalculateOutputPower(
        Txp[0],
        Txp[1],
        Txp[2],
         frequencyBandTable[Band].lower,
        (frequencyBandTable[Band].lower + frequencyBandTable[Band].upper) / 2,
         frequencyBandTable[Band].upper,
        pInfo->pTX->Frequency);

    // *******************************
}

void RADIO_ApplyOffset(VFO_Info_t *pInfo)
{
    uint32_t Frequency = pInfo->freq_config_RX.Frequency;

    switch (pInfo->TX_OFFSET_FREQUENCY_DIRECTION)
    {
        case TX_OFFSET_FREQUENCY_DIRECTION_OFF:
            break;
        case TX_OFFSET_FREQUENCY_DIRECTION_ADD:
            Frequency += pInfo->TX_OFFSET_FREQUENCY;
            break;
        case TX_OFFSET_FREQUENCY_DIRECTION_SUB:
            Frequency -= pInfo->TX_OFFSET_FREQUENCY;
            break;
    }

    pInfo->freq_config_TX.Frequency = Frequency;
}

static void RADIO_SelectCurrentVfo(void)
{
    gCurrentVfo = gTxVfo;
}

void RADIO_SelectVfos(void)
{
    gEeprom.RX_VFO = gEeprom.TX_VFO;

    gTxVfo = &gEeprom.VfoInfo[gEeprom.TX_VFO];
    gRxVfo = &gEeprom.VfoInfo[gEeprom.RX_VFO];

    RADIO_SelectCurrentVfo();
}

void RADIO_SetupRegisters(bool switchToForeground)
{
    BK4819_FilterBandwidth_t Bandwidth = gRxVfo->CHANNEL_BANDWIDTH;

    #ifdef ENABLE_FEAT_F4HWN_NARROWER
        if(Bandwidth == BK4819_FILTER_BW_NARROW && gSetting_set_nfm == 1)
        {
            Bandwidth = BK4819_FILTER_BW_NARROWER;
        }
    #endif

    GPIO_DisableAudioPath();

    // Vendor quiet-setup (FUN_0800fe1c, 15 callers on tune/spectrum paths)
    // writes REG_21=0x06D8 in every RX bring-up. Undocumented in the BK4819
    // register list, but proven on the same silicon — keep it identical.
    BK4819_WriteRegister(BK4819_REG_21, 0x06D8);

    gEnableSpeaker = false;

    BK4819_ToggleGpioOut(BK4819_GPIO6_PIN2_GREEN, false);

    if (gRxVfo->Modulation == MODULATION_AM)
        BK4819_SetFilterBandwidth(RADIO_GetAMFilterBandwidth(gRxVfo), true);
    else
    {
        switch (Bandwidth)
        {
            default:
                Bandwidth = BK4819_FILTER_BW_WIDE;
                [[fallthrough]];
            case BK4819_FILTER_BW_WIDE:
            case BK4819_FILTER_BW_NARROW:
            case BK4819_FILTER_BW_NARROWER:
                BK4819_SetFilterBandwidth(Bandwidth, false);
                break;
        }
    }

    BK4819_ToggleGpioOut(BK4819_GPIO5_PIN1_RED, false);

    BK4819_SetupPowerAmplifier(0, 0);

    BK4819_ToggleGpioOut(BK4819_GPIO1_PIN29_PA_ENABLE, false);

    while (1)
    {
        const uint16_t Status = BK4819_ReadRegister(BK4819_REG_0C);
        if ((Status & 1u) == 0) // INTERRUPT REQUEST
            break;

        BK4819_WriteRegister(BK4819_REG_02, 0);
        SYSTEM_DelayMs(1);
    }
    BK4819_WriteRegister(BK4819_REG_3F, 0);

    // mic gain 0.5dB/step 0 to 63
    BK4819_WriteRegister(BK4819_REG_7D, 0xE940 | (gEeprom.MIC_SENSITIVITY_TUNING & 0x3f));

    uint32_t Frequency;
        Frequency = gRxVfo->pRX->Frequency;
    BK4819_SetFrequency(Frequency);
    RADIO_SetModulation(gRxVfo->Modulation);

    BK4819_SetupSquelch(
        gRxVfo->SquelchOpenRSSIThresh,    gRxVfo->SquelchCloseRSSIThresh,
        gRxVfo->SquelchOpenNoiseThresh,   gRxVfo->SquelchCloseNoiseThresh,
        gRxVfo->SquelchCloseGlitchThresh, gRxVfo->SquelchOpenGlitchThresh);
#ifdef ENABLE_AM_FIX
    // the AM servo shifts these by the gain it takes away (antenna-referenced
    // squelch): hand it the un-shifted thresholds
    AM_fix_set_squelch_base(gRxVfo->SquelchOpenRSSIThresh, gRxVfo->SquelchCloseRSSIThresh);
#endif

    BK4819_PickRXFilterPathBasedOnFrequency(Frequency);

    // what does this in do ?
    BK4819_ToggleGpioOut(BK4819_GPIO0_PIN28_RX_ENABLE, true);

    // AF RX Gain and DAC
    //BK4819_WriteRegister(BK4819_REG_48, 0xB3A8);  // 1011 00 111010 1000
    BK4819_WriteRegister(BK4819_REG_48,
        (11u << 12)                 |     // ??? .. 0 ~ 15, doesn't seem to make any difference
        ( 0u << 10)                 |     // AF Rx Gain-1
        (gEeprom.VOLUME_GAIN << 4) |     // AF Rx Gain-2
        (gEeprom.DAC_GAIN    << 0));     // AF DAC Gain (after Gain-1 and Gain-2)
    BK4819_ForgetRxAfBoost();
    BK4819_SetRxAudioGain();
    uint16_t InterruptMask = BK4819_REG_3F_SQUELCH_FOUND | BK4819_REG_3F_SQUELCH_LOST;

    {
        if (gRxVfo->Modulation == MODULATION_FM)
        {   // FM
            uint8_t CodeType = gRxVfo->pRX->CodeType;
            uint8_t Code     = gRxVfo->pRX->Code;

            switch (CodeType)
            {
                default:
                case CODE_TYPE_OFF:
                    BK4819_SetCTCSSFrequency(SQL_TONE);
                    BK4819_SetTailDetection(SQL_TONE); // Default 550 = QS's 55Hz tone method

                    InterruptMask |= BK4819_REG_3F_CxCSS_TAIL;
                    break;

                case CODE_TYPE_CONTINUOUS_TONE:
                    BK4819_SetCTCSSFrequency(CTCSS_Options[Code]);

                    //    BK4819_SetTailDetection(550);       // QS's 55Hz tone method
                    //#else
                    //  BK4819_SetTailDetection(CTCSS_Options[Code]);
                    //#endif

                    InterruptMask |= BK4819_REG_3F_CxCSS_TAIL
                                  |  BK4819_REG_3F_CTCSS_FOUND
                                  |  BK4819_REG_3F_CTCSS_LOST;
                    break;

                case CODE_TYPE_DIGITAL:
                case CODE_TYPE_REVERSE_DIGITAL:
                    BK4819_SetCDCSSCodeWord(DCS_GetGolayCodeWord(CodeType, Code));
                    InterruptMask |= BK4819_REG_3F_CxCSS_TAIL
                                  |  BK4819_REG_3F_CDCSS_FOUND
                                  |  BK4819_REG_3F_CDCSS_LOST;
                    break;
            }
            if (gEeprom.SCRAMBLING_TYPE > 0)
                BK4819_EnableScramble(gEeprom.SCRAMBLING_TYPE - 1);
            else
                BK4819_DisableScramble();
        }
    }

    // RX expander (AM always uses it: pulls the static floor down on far signals)
    RADIO_ApplyRxAudioFilters(gRxVfo->Modulation);
    //RADIO_SetupAGC(gRxVfo->Modulation == MODULATION_AM, false);
    RADIO_SetupAGC(gRxVfo->Modulation == MODULATION_AM, false);

    // enable/disable BK4819 selected interrupts
    BK4819_WriteRegister(BK4819_REG_3F, InterruptMask);

    FUNCTION_Init();

    if (switchToForeground)
        FUNCTION_Select(FUNCTION_FOREGROUND);
}

void RADIO_SetTxParameters(void)
{
    BK4819_FilterBandwidth_t Bandwidth = gCurrentVfo->CHANNEL_BANDWIDTH;

    #ifdef ENABLE_FEAT_F4HWN_NARROWER
        if(Bandwidth == BK4819_FILTER_BW_NARROW && gSetting_set_nfm == 1)
        {
            Bandwidth = BK4819_FILTER_BW_NARROWER;
        }
    #endif

    GPIO_DisableAudioPath();

    gEnableSpeaker = false;

    BK4819_ToggleGpioOut(BK4819_GPIO0_PIN28_RX_ENABLE, false);

    switch (Bandwidth)
    {
        default:
            Bandwidth = BK4819_FILTER_BW_WIDE;
            [[fallthrough]];
        case BK4819_FILTER_BW_WIDE:
        case BK4819_FILTER_BW_NARROW:
        case BK4819_FILTER_BW_NARROWER:
            BK4819_SetFilterBandwidth(Bandwidth, false);
            break;
    }

    BK4819_SetFrequency(gCurrentVfo->pTX->Frequency);

    // TX compressor
    BK4819_SetCompander((gRxVfo->Modulation == MODULATION_FM && (gRxVfo->Compander == 1 || gRxVfo->Compander >= 3)) ? gRxVfo->Compander : 0);

    BK4819_PrepareTransmit();

    SYSTEM_DelayMs(10);

    BK4819_PickRXFilterPathBasedOnFrequency(gCurrentVfo->pTX->Frequency);

    BK4819_ToggleGpioOut(BK4819_GPIO1_PIN29_PA_ENABLE, true);

    SYSTEM_DelayMs(5);

    BK4819_SetupPowerAmplifier(gCurrentVfo->TXP_CalculatedSetting, gCurrentVfo->pTX->Frequency);

    SYSTEM_DelayMs(10);

    switch (gCurrentVfo->pTX->CodeType)
    {
        default:
        case CODE_TYPE_OFF:
            BK4819_ExitSubAu();
            break;

        case CODE_TYPE_CONTINUOUS_TONE:
            BK4819_SetCTCSSFrequency(CTCSS_Options[gCurrentVfo->pTX->Code]);
            break;

        case CODE_TYPE_DIGITAL:
        case CODE_TYPE_REVERSE_DIGITAL:
            BK4819_SetCDCSSCodeWord(DCS_GetGolayCodeWord(gCurrentVfo->pTX->CodeType, gCurrentVfo->pTX->Code));
            break;
    }
}

// RX audio chain: channel compander plus the user's noise reduction (menu
// RxNR). Applied at the end of every RADIO_SetModulation(), which runs on each
// squelch open (it used to overwrite REG_28 and drop the channel compander).
//
// Register facts (App/Datasheets/BK4829 Registers Table.pdf):
//   REG_2B<10> disable AF Rx HPF 300 Hz, <9> disable AF Rx LPF 3 kHz,
//         <8> disable AF Rx de-emphasis
//   REG_28<8> Rx AF Noise Gate enable, <7:0> noise gate level,
//         <11:9> Rx DC filter; REG_2A<13:8> gate attack/release
// NOTE: on the BK4829 REG_28 is NOT the BK4819 expander. AM has always run
// the gate at level 0x38 (written by BK4819_SetCompander(2)).
//
// The MCU cannot process audio (analog path chip DAC -> speaker), so NR is
// the chip's own AF filters + its noise gate:
//   LOW  : HPF 300 Hz + LPF 3 kHz (voice band only)
//   MID  : LOW + de-emphasis (treble roll-off) + noise gate 0x38
//          (the level AM already uses; FM had no gate)
//   HIGH : MID with a firmer gate 0x48 (level semantics are not documented
//          beyond "level"; verified direction on air recommended)
#define NR_GATE_MID   0x38u
#define NR_GATE_HIGH  0x48u
void RADIO_ApplyRxAudioFilters(ModulationMode_t modulation)
{
    if (modulation == MODULATION_USB)
        return;

    if (gRxVfo != NULL) {
        const unsigned int comp =
            (modulation == MODULATION_FM && gRxVfo->Compander >= 2) ? gRxVfo->Compander :
            (modulation == MODULATION_AM && gSetting_am_exp) ? 2 : 0;   // menu AmNR
        BK4819_SetCompander(comp);
    }

    const uint8_t nr = gSetting_rx_nr;
    if (nr == 0 || modulation == MODULATION_AM)
        goto am_nr;                     // AM: menu AmNR below

    uint16_t r2b = BK4819_ReadRegister(0x2B);
    r2b &= (uint16_t)~((1u << 10) | (1u << 9));      // HPF 300 Hz + LPF 3 kHz ON
    if (nr >= 2)
        r2b &= (uint16_t)~(1u << 8);                 // de-emphasis ON
    BK4819_WriteRegister(0x2B, r2b);

    if (nr >= 2) {
        const uint16_t level = (nr >= 3) ? NR_GATE_HIGH : NR_GATE_MID;
        const uint16_t r28 = BK4819_ReadRegister(BK4819_REG_28);
        BK4819_WriteRegister(BK4819_REG_28, (uint16_t)((r28 & ~0x01FFu) | (1u << 8) | level));
    }

am_nr:
    // AM noise reduction (menu AmNR) - airband speech is ~300-2700 Hz, the
    // hiss of a far carrier is mostly above it, rumble below it. The RX
    // expander pushes everything under its noise point down: the hiss
    // between (and under) the words, not the voice.
    //   LOW  : expander 1:2, noise point 56 (the stock compander)
    //   MID  : expander 1:3, noise point 64, 300 Hz high-pass + 3 kHz
    //          low-pass                                         [default]
    //   HIGH : expander 1:4, noise point 72, both filters + de-emphasis
    //          (treble cut: least hiss, somewhat duller voice)
    if (modulation == MODULATION_AM && gSetting_am_exp) {
        static const uint8_t np[4] = {56, 56, 64, 72};
        const uint8_t lvl = gSetting_am_exp;            // 1..3
        BK4819_WriteRegister(BK4819_REG_28,
            (uint16_t)(((uint16_t)lvl << 14) | (86u << 7) | np[lvl & 3u]));
        if (lvl >= 2) {
            uint16_t r2b = BK4819_ReadRegister(0x2B);
            r2b &= (uint16_t)~((1u << 10) | (1u << 9));   // HPF 300 Hz + LPF 3 kHz ON
            if (lvl >= 3)
                r2b &= (uint16_t)~(1u << 8);              // de-emphasis ON
            BK4819_WriteRegister(0x2B, r2b);
        }
    }
}

void RADIO_SetModulation(ModulationMode_t modulation)
{

    BK4819_AF_Type_t mod;
    switch(modulation) {
        default:
        case MODULATION_FM:
            mod = BK4819_AF_FM;
            break;
        case MODULATION_AM:
            // UV-K1: AF output "FM" + the AM demodulator enable REG_31<0>.
            // Some UV-K5 V3 boards stay completely silent that way (not even
            // noise): they need the classic BK4819 AF output "AM" (menu
            // AmMode: K5 = AF AM only, K5+ = AF AM and REG_31<0>).
            mod = gSetting_am_mode ? BK4819_AF_AM : BK4819_AF_FM;
            break;
        case MODULATION_USB:
            mod = BK4819_AF_BASEBAND2;
            break;

    }

    BK4819_SetAF(mod);

    // 
    // What follows is a direct copy of the AM enable/disable code from
    // the original UV-K1 firmware. It is not clear why these specific register
    // values are used for AM all of a sudden instead of the AF setting like on
    // the BK4819, nor what exactly they do.
    // So for now we just keep it as is to maintain compatibility.
    //

    switch (modulation)
    {
        case MODULATION_AM:
        {
            uint16_t uVar1 = BK4819_ReadRegister(0x31);
            if (gSetting_am_mode == 1)
                BK4819_WriteRegister(0x31, uVar1 & 0xfffe); // K5: AF AM path only
            else
                BK4819_WriteRegister(0x31, uVar1 | 1); // AM Demodulation Enable
            BK4819_WriteRegister(0x42, 0x6f5c);
            BK4819_WriteRegister(0x2a, 0x7434);
            BK4819_WriteRegister(0x4A, (reg_4A_cache & ~127U) | 60); // KA52M AM set
            BK4819_WriteRegister(0x2B, gSetting_rx_hpf ? 0x0000 : 0x0400); // FAGCI: HP filter (KA52M RxHPF toggle), LP on, de-emph on
            BK4819_WriteRegister(0x2F, 0x9990); // FAGCI: AM filter
            AUDIO_ApplyAMProfile(gSetting_set_audio_am);
            // The profile rewrites REG_2B: re-apply the user's RX HPF choice
            // (bit 10 = 300 Hz high-pass OFF), which it used to wipe out.
            BK4819_WriteRegister(0x2B, (BK4819_ReadRegister(0x2B) & ~0x0400u) |
                                       (gSetting_rx_hpf ? 0x0000u : 0x0400u));
            BK4819_SetFilterBandwidth(RADIO_GetAMFilterBandwidth(gRxVfo), true);
            break;
        }

        case MODULATION_USB:
        {
            uint16_t uVar1 = BK4819_ReadRegister(0x31);
            BK4819_WriteRegister(0x31, uVar1 & 0xfffe); // AM Demodulation Disable
            BK4819_WriteRegister(0x42, 0x6b5a);
            BK4819_WriteRegister(0x2a, 0x7400);
            BK4819_WriteRegister(0x2b, 0x0000);
            BK4819_WriteRegister(0x2f, 0x9890);
            BK4819_WriteRegister(0x28, 0x0B40); // FAGCI: noise gate USB
            BK4819_WriteRegister(0x2C, 0x1822); // FAGCI: emph USB
            AUDIO_ApplyUSBProfile();
            break;
        }

        case MODULATION_FM:
        default:
        {
            uint16_t uVar1 = BK4819_ReadRegister(0x31);
            BK4819_WriteRegister(0x31, uVar1 & 0xfffe); // AM Demodulation Disable
            BK4819_WriteRegister(0x28, 1536);   // 0x0600 — noise gate FM
            BK4819_WriteRegister(0x2C, 26210);  // 0x6662 — de-emph / tx gain FM
            BK4819_WriteRegister(0x4A, (reg_4A_cache & ~127U) | 40); // AF volume
            BK4819_WriteRegister(0x42, 0x6b5a);
            BK4819_WriteRegister(0x2a, 0x7400);
            BK4819_WriteRegister(0x2b, 0x0000);
            BK4819_WriteRegister(0x2f, 0x9890);
            AUDIO_ApplyFMProfile(gSetting_set_audio_fm);
            break;
        }
    }
    
    BK4819_SetRegValue(afDacGainRegSpec, 0xF);
    BK4819_WriteRegister(BK4819_REG_3D, modulation == MODULATION_AM ? 0 : 0x2AAB);
    // AM: shorter squelch open delay, so the first syllable of a short ATC
    // call is not cut off (as the ebc81 airband build); FM keeps the stock 5.
    // (close delay: AM 2 as the ebc81 build; FM keeps our 3)
    // (Close Call: 5 / 3 as V0.0.101)
    const bool amFast = modulation == MODULATION_AM && !gCloseCallActive;
    BK4819_SetSquelchDelays(amFast ? 2 : 5, amFast ? 2 : 3);
    // AFC: USB on (as before); FM on when the FmAFC menu says so (KA-52M V8
    // enables FM AFC with range 2: off-frequency handhelds are pulled in and
    // sound cleaner); AM off; the SATCOM scan forces it on (Doppler).
    {
        const bool afcOn = (modulation == MODULATION_USB) || gSetting_satcom_afc ||
                           (modulation == MODULATION_FM && gSetting_fm_afc);
        BK4819_SetRegValue(afcDisableRegSpec, !afcOn);
        if (modulation == MODULATION_FM && gSetting_fm_afc)
            BK4819_WriteRegister(BK4819_REG_73,
                (BK4819_ReadRegister(BK4819_REG_73) & ~(0b111u << 11)) | (2u << 11));
    }

    RADIO_ApplyRxAudioFilters(modulation);
    // AM plays a few dB under FM at the same volume: a fixed lift on AM
    // (the leveller AmBst adds to it for far carriers); FM: the volume only.
    BK4819_SetRxAfBase(modulation == MODULATION_AM ? VAR_AM_AF_BASE : 0);

#ifdef ENABLE_AM_FIX
    AM_fix_enable(modulation == MODULATION_AM);
    if (modulation != MODULATION_AM)
        AM_fix_reset();
#endif

    RADIO_SetupAGC(modulation == MODULATION_AM, false);
}

// Cache of the last AGC setup. Close Call (counter max gain) and the
// spectrum write REG_7E / REG_10..13 directly, behind this cache's back:
// they must call RADIO_InvalidateAGC() on exit, or the main screen keeps a
// fixed max gain with no AGC (squelch stuck open on the found frequency).
static uint8_t lastSettings = 0xFF;

void RADIO_InvalidateAGC(void)
{
    lastSettings = 0xFF;
}

void RADIO_SetupAGC(bool listeningAM, bool disable)
{
    uint8_t newSettings = (listeningAM << 1) | disable;
    if (lastSettings == newSettings)
        return;
    lastSettings = newSettings;
#ifdef ENABLE_AM_FIX
    if (listeningAM) {
        // AM fix owns the gain chain: keep the chip AGC off, seed the table,
        // hand REG_13 back to the servo (InitAGC overwrote it).
        BK4819_SetAGC(false);
        BK4819_InitAGC(true);
        AM_fix_apply_gain();
        return;
    }
#endif
    BK4819_SetAGC(!disable);
    BK4819_InitAGC(listeningAM);
}

uint8_t RADIO_GetAMFilterBandwidth(const VFO_Info_t *pVfo)
{
    // AM has its own filter choice (menu AM BW, as the ebc81 airband build):
    // the per-channel WIDE/NARROW bit is an FM notion and cannot reach
    // 6.25 kHz. 25k (default): far, wide carriers are not clipped;
    // 12.5k / 6.25k: dense 8.33 kHz areas or a splattering neighbour (narrower
    // filter = duller audio).
    // AUTO (default): the channel's own bandwidth, which the scanners, Close
    // Call and a typed airband frequency set per band (RADIO_BestBandwidth).
    if (gSetting_am_bw == 0)
        return (pVfo->CHANNEL_BANDWIDTH == BANDWIDTH_NARROW) ? BK4819_FILTER_BW_NARROW
                                                             : BK4819_FILTER_BW_WIDE;
    return gSetting_am_bw == 3 ? BK4819_FILTER_BW_NARROWER :
           gSetting_am_bw == 2 ? BK4819_FILTER_BW_NARROW   : BK4819_FILTER_BW_WIDE;
}

// The RX filter that suits a found frequency (list scanner, Close Call,
// scan-to-main, a typed airband frequency):
//   AM civil airband 108-137 (8.33 kHz grid) 12.5k: less hiss and less
//      splatter from the neighbours; other AM (mil UHF, 25 kHz grid) 25k;
//   FM low-VHF tactical (< 108), marine 156-163, UHF SATCOM 243-270
//      (25 kHz channels, Doppler) 25k; PMR446, ham, business 12.5k.
uint8_t RADIO_BestBandwidth(uint32_t f, ModulationMode_t mod)
{
    if (mod == MODULATION_AM)
        return (f >= 10800000u && f <= 13700000u) ? BANDWIDTH_NARROW : BANDWIDTH_WIDE;
    if (f < 10800000u ||
        (f >= 15600000u && f <= 16300000u) ||
        (f >= 24300000u && f <= 27000000u))
        return BANDWIDTH_WIDE;
    return BANDWIDTH_NARROW;
}

void RADIO_SetVfoState(VfoState_t State)
{
    if (State == VFO_STATE_NORMAL) {
        VfoState[0] = VFO_STATE_NORMAL;
        VfoState[1] = VFO_STATE_NORMAL;
    } else if (State == VFO_STATE_VOLTAGE_HIGH) {
        VfoState[0] = VFO_STATE_VOLTAGE_HIGH;
        VfoState[1] = VFO_STATE_TX_DISABLE;
    } else {
        const unsigned int vfo = gEeprom.TX_VFO;
        VfoState[vfo] = State;
    }

    gVFOStateResumeCountdown_500ms = (State == VFO_STATE_NORMAL) ? 0 : vfo_state_resume_countdown_500ms;
    gUpdateDisplay = true;
}

void RADIO_PrepareTX(void)
{
#ifdef ENABLE_RX_ONLY
    RADIO_SetupRegisters(true);
    return;
#endif
    VfoState_t State = VFO_STATE_NORMAL;  // default to OK to TX

    RADIO_SelectCurrentVfo();

    if(TX_freq_check(gCurrentVfo->pTX->Frequency) != 0
    ){
        // TX frequency not allowed
        State = VFO_STATE_TX_DISABLE;
        gVfoConfigureMode = VFO_CONFIGURE;
    } else if (SerialConfigInProgress()) {
        // TX is disabled or config upload/download in progress
        State = VFO_STATE_TX_DISABLE;
    } else if (gCurrentVfo->BUSY_CHANNEL_LOCK && gCurrentFunction == FUNCTION_RECEIVE) {
        // busy RX'ing a station
        State = VFO_STATE_BUSY;
    } else if (gBatteryDisplayLevel == 0) {
        // charge your battery !git co
        State = VFO_STATE_BAT_LOW;
    } else if (gBatteryDisplayLevel > 6) {
        // over voltage .. this is being a pain
        State = VFO_STATE_VOLTAGE_HIGH;
    }
    else if (gCurrentVfo->Modulation != MODULATION_FM) {
        // not allowed to TX if in AM mode
        State = VFO_STATE_TX_DISABLE;
    }

    if (State != VFO_STATE_NORMAL) {
        // TX not allowed
        RADIO_SetVfoState(State);
        return;
    }

    // TX is allowed

    FUNCTION_Select(FUNCTION_TRANSMIT);

    gTxTimerCountdown_500ms = 0;            // no timeout

    {
        gTxTimerCountdown_500ms = ((gEeprom.TX_TIMEOUT_TIMER + 1) * 5) * 2;

#ifdef ENABLE_FEAT_F4HWN 
        gTxTimerCountdownAlert_500ms = gTxTimerCountdown_500ms;
#endif
    }

    gTxTimeoutReached    = false;

#ifdef ENABLE_FEAT_F4HWN 
    gTxTimeoutReachedAlert = false;
#endif
    
    gFlagEndTransmission = false;
    gRTTECountdown_10ms  = 0;

}

void RADIO_SendCssTail(void)
{
    switch (gCurrentVfo->pTX->CodeType) {
        case CODE_TYPE_DIGITAL:
        case CODE_TYPE_REVERSE_DIGITAL:
            BK4819_PlayCDCSSTail();
            break;
        default:
            BK4819_PlayCTCSSTail();
            break;
    }
SYSTEM_DelayMs(200);
}

void RADIO_SendEndOfTransmission(void)
{
    BK4819_PlayRoger(gEeprom.ROGER);
    // send the CTCSS/DCS tail tone - allows the receivers to mute the usual FM squelch tail/crash
    RADIO_SendCssTail();
    RADIO_SetupRegisters(false);
}

void RADIO_PrepareCssTX(void)
{
    RADIO_PrepareTX();

    SYSTEM_DelayMs(200);
    RADIO_SendCssTail();
    RADIO_SetupRegisters(true);
}
