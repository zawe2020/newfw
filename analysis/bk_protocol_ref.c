void BK4819_SetAGC(bool enable)
{
    uint16_t regVal = reg_7E_cache; 
    if(!(regVal & (1 << 15)) == enable)
        return;

    BK4819_WriteRegister(BK4819_REG_7E, (regVal & ~(1 << 15) & ~(0b111 << 12))
        | (!enable << 15)   // 0  AGC fix mode
        | (3u << 12)       // 3  AGC fix index
    );
}

void BK4819_InitAGC(ModulationMode_t modulation)
{
    // Evened FM gain ladder (was 17/23/17 dB: index 2 sat at -17 dB, so a
    // mid-level carrier kept flapping between indexes). Now 17/20/20 dB:
    // idx0 -57, idx1 -40, idx2 -20 (0x035D), idx3 0 dB max sensitivity.
    BK4819_WriteRegister(BK4819_REG_10, 0x0318);
    BK4819_WriteRegister(BK4819_REG_11, 0x033A);
    BK4819_WriteRegister(BK4819_REG_12, 0x035D);
    BK4819_WriteRegister(BK4819_REG_13, 0x03FF);
    if (modulation == MODULATION_AM)
    {
        BK4819_WriteRegister(BK4819_REG_14, 0x0000);
        BK4819_WriteRegister(BK4819_REG_49, (0 << 14) | (50 << 7) | (32 << 0));
    }
    else
    {
        BK4819_WriteRegister(BK4819_REG_14, 0x0019);
        // Widened hysteresis 28 -> 36 dB (low 56 -> 48) so a carrier
        // sitting between two gain ranges stops oscillating idx <-> idx.
        BK4819_WriteRegister(BK4819_REG_49, (0 << 14) | (84 << 7) | (48 << 0));
    }
    BK4819_WriteRegister(BK4819_REG_7B, 0x8420);
    BK4819_WriteRegister(BK4819_REG_7C, 0x8000); // per-index RSSI correction was never set
}

void BK4819_ToggleGpioOut(BK4819_GPIO_PIN_t Pin, bool bSet)
{
    if (bSet)
        gBK4819_GpioOutState |=  (0x40u >> Pin);
    else
        gBK4819_GpioOutState &= ~(0x40u >> Pin);

    BK4819_WriteRegister(BK4819_REG_33, gBK4819_GpioOutState);
}

void BK4819_SetFilterBandwidth(const BK4819_FilterBandwidth_t Bandwidth, const bool weak_no_different)
{
    (void)weak_no_different;

    // REG_43 on BK4829, per BK4829 Registers Table.
    //
    // <14:12> RF filter bandwidth (Apass = 0.1dB)
    //         000 = 2.0 kHz
    //         001 = 2.5 kHz
    //         010 = 3.0 kHz
    //         011 = 3.5 kHz
    //         100 = 4.0 kHz
    //         101 = 4.5 kHz
    //         110 = 5.0 kHz
    //         111 = 5.5 kHz
    // if REG_43<5> == 1, RF filter bandwidth *= 2
    //
    // <11:9> RF filter bandwidth when signal is weak (Apass = 0.1dB)
    //         000 = 2.0 kHz
    //         001 = 2.5 kHz
    //         010 = 3.0 kHz
    //         011 = 3.5 kHz
    //         100 = 4.0 kHz
    //         101 = 4.5 kHz
    //         110 = 5.0 kHz
    //         111 = 5.5 kHz
    // if REG_43<5> == 1, RF filter bandwidth *= 2
    //
    // <8:6> AF Tx LPF2 filter bandwidth (Apass = 1dB)
    //         100 = 5.5 kHz
    //         101 = 5.0 kHz
    //         110 = 4.5 kHz
    //         111 = 4.0 kHz
    //         000 = 3.0 kHz
    //         001 = 2.5 kHz
    //         010 = 2.75 kHz
    //         011 = 3.5 kHz
    //
    // <5:4> BW mode selection
    //         00 = 12.5k
    //         01 =  6.25k
    //         10 = 25k/20k
    //
    // <2> gain after FM demodulation
    //         0 = 0 dB
    //         1 = 6 dB
    //
    // <3> and <1:0> remain undocumented here.

    uint16_t val = 0;
    switch (Bandwidth)
    {
        case BK4819_FILTER_BW_WIDE: // 25kHz
            // 0x3028 = (0b011 << 12) | (0b000 << 9) | (0b000 << 6) |
            //          (0b10 << 4)  | (1 << 3)
            //        = RF 3.5 kHz and weak-RF 2.0 kHz, both doubled because
            //          bit<5> is set in 25k/20k mode => RF 7.0 kHz, weak-RF
            //          4.0 kHz, AF Tx LPF2 3.0 kHz, FM gain 0 dB.
            val = 0x3028;
            break;

        case BK4819_FILTER_BW_NARROW:   // 12.5kHz
            // 0x4048 = (0b100 << 12) | (0b000 << 9) | (0b001 << 6) |
            //          (0b00 << 4)  | (1 << 3)
            //        = RF 4.0 kHz, weak-RF 2.0 kHz, AF Tx LPF2 2.5 kHz,
            //          12.5k mode, FM gain 0 dB.
            val = 0x4048;
            break;

        case BK4819_FILTER_BW_NARROWER: // 6.25kHz
            // 0x2058 = (0b010 << 12) | (0b000 << 9) | (0b001 << 6) |
            //          (0b01 << 4)  | (1 << 3)
            //        = RF 3.0 kHz, weak-RF 2.0 kHz, AF Tx LPF2 2.5 kHz,
            //          6.25k mode, FM gain 0 dB.
            val = 0x2058;
            break;

        case BK4819_FILTER_BW_AM:   // Stock AM preset
            // 0x345C = (0b011 << 12) | (0b010 << 9) | (0b001 << 6) |
            //          (0b01 << 4)  | (1 << 3)     | (1 << 2)
            //        = RF 3.5 kHz, weak-RF 3.0 kHz, AF Tx LPF2 2.5 kHz,
            //          6.25k mode, bit<2> set. The "8.33kHz AM" label used in
            //          the codebase is functional/empirical; it does not come
            //          directly from the BW mode bits of REG_43.
            val = 0x345C;
            break;

        default:
            val = 0x5C;
            break;
    }

    BK4819_WriteRegister(BK4819_REG_43, val);
}

void BK4819_SetFrequency(uint32_t Frequency)
{
    BK4819_WriteRegister(BK4819_REG_38, (Frequency >>  0) & 0xFFFF);
    BK4819_WriteRegister(BK4819_REG_39, (Frequency >> 16) & 0xFFFF);
}

void BK4819_SetupSquelch(
        uint8_t SquelchOpenRSSIThresh,
        uint8_t SquelchCloseRSSIThresh,
        uint8_t SquelchOpenNoiseThresh,
        uint8_t SquelchCloseNoiseThresh,
        uint8_t SquelchCloseGlitchThresh,
        uint8_t SquelchOpenGlitchThresh)
{
    // REG_70
    //
    // <15>   0 Enable TONE1
    //        1 = Enable
    //        0 = Disable
    //
    // <14:8> 0 TONE1 tuning gain
    //        0 ~ 127
    //
    // <7>    0 Enable TONE2
    //        1 = Enable
    //        0 = Disable
    //
    // <6:0>  0 TONE2/FSK tuning gain
    //        0 ~ 127
    //
    BK4819_WriteRegister(BK4819_REG_70, 0);

    // Glitch threshold for Squelch = close
    //
    // 0 ~ 255
    //
    BK4819_WriteRegister(BK4819_REG_4D, 0xA000 | SquelchCloseGlitchThresh);

    // REG_4E
    //
    // <15:14> 1 ???
    //
    // <13:11> 5 Squelch = open  Delay Setting
    //         0 ~ 7
    //
    // <10:9>  3 Squelch = close Delay Setting
    //         0 ~ 3
    //
    // <8>     1 ???
    //
    // <7:0>   8 Glitch threshold for Squelch = open
    //         0 ~ 255
    //
    BK4819_WriteRegister(BK4819_REG_4E,
    (1u << 14) |                  // 1 ???
    (5u << 11) |                  // 5 squelch = open  delay .. 0 ~ 7
    (3u <<  9) |                  // 3 squelch = close delay .. 0 ~ 3
    (1u <<  8) |                  // 1 ??? (matches stock BK4829)
    SquelchOpenGlitchThresh);     // 0 ~ 255


    // REG_4F
    //
    // <14:8> 47 Ex-noise threshold for Squelch = close
    //        0 ~ 127
    //
    // <7>    ???
    //
    // <6:0>  46 Ex-noise threshold for Squelch = open
    //        0 ~ 127
    //
    BK4819_WriteRegister(BK4819_REG_4F, ((uint16_t)SquelchCloseNoiseThresh << 8) | SquelchOpenNoiseThresh);

    // REG_78
    //
    // <15:8> 72 RSSI threshold for Squelch = open    0.5dB/step
    //
    // <7:0>  70 RSSI threshold for Squelch = close   0.5dB/step
    //
    BK4819_WriteRegister(BK4819_REG_78, ((uint16_t)SquelchOpenRSSIThresh   << 8) | SquelchCloseRSSIThresh);

    BK4819_SetAF(BK4819_AF_MUTE);

    BK4819_RX_TurnOn();
}

void BK4819_SetAF(BK4819_AF_Type_t AF)
{
    // AF Output Inverse Mode = Inverse
    // Undocumented bits 0x2040
    //
    BK4819_WriteRegister(BK4819_REG_47, 0x6042 | (AF << 8));
    // BK4819_WriteRegister(BK4819_REG_47, (6u << 12) | (AF << 8) | (1u << 6));
}

void BK4819_RX_TurnOn(void)
{
    // DSP Voltage Setting = 1
    // ANA LDO = 2.7v
    // VCO LDO = 2.7v
    // RF LDO  = 2.7v
    // PLL LDO = 2.7v
    // ANA LDO bypass
    // VCO LDO bypass
    // RF LDO  bypass
    // PLL LDO bypass
    // Reserved bit is 1 instead of 0
    // Enable  DSP
    // Enable  XTAL
    // Enable  Band Gap
    //
    BK4819_WriteRegister(BK4819_REG_37, 0x9F1F);  // 0001111100001111

    // Turn off everything
    BK4819_WriteRegister(BK4819_REG_30, 0);


    BK4819_WriteRegister(BK4819_REG_30, 0xBFF1);
        // BK4819_REG_30_ENABLE_VCO_CALIB |
        // BK4819_REG_30_DISABLE_UNKNOWN |
        // BK4819_REG_30_ENABLE_RX_LINK |
        // BK4819_REG_30_ENABLE_AF_DAC |
        // BK4819_REG_30_ENABLE_DISC_MODE |
        // BK4819_REG_30_ENABLE_PLL_VCO |
        // BK4819_REG_30_DISABLE_PA_GAIN |
        // BK4819_REG_30_DISABLE_MIC_ADC |
        // BK4819_REG_30_DISABLE_TX_DSP |
        // BK4819_REG_30_ENABLE_RX_DSP );
}

void BK4819_PickRXFilterPathBasedOnFrequency(uint32_t Frequency)
{
    if (Frequency < 28000000)
    {   // VHF
        BK4819_ToggleGpioOut(BK4819_GPIO4_PIN32_VHF_LNA, true);
        BK4819_ToggleGpioOut(BK4819_GPIO3_PIN31_UHF_LNA, false);
    }

void BK4819_SetRxAudioGain(void) {
    BK4819_WriteRegister(BK4819_REG_48,
        (11u << 12)                |     // ??? .. 0 ~ 15, doesn't seem to make any difference
        ( 0u << 10)                |     // AF Rx Gain-1
        (gEeprom.VOLUME_GAIN << 4) |     // AF Rx Gain-2
        (gEeprom.DAC_GAIN    << 0));     // AF DAC Gain (after Gain-1 and Gain-2)
}

uint16_t BK4819_GetRSSI(void)
{
    return BK4819_ReadRegister(BK4819_REG_67) & 0x01FF;
}

bool BK4819_GetFrequencyScanResult(uint32_t *pFrequency)
{
    const uint16_t High     = BK4819_ReadRegister(BK4819_REG_0D);
    const bool     Finished = (High & 0x8000) == 0;
    if (Finished)
    {
        const uint16_t Low = BK4819_ReadRegister(BK4819_REG_0E);
        *pFrequency = (uint32_t)((High & 0x7FF) << 16) | Low;
    }
    return Finished;
}

BK4819_CssScanResult_t BK4819_GetCxCSSScanResult(uint32_t *pCdcssFreq, uint16_t *pCtcssFreq)
{
    uint16_t Low;
    uint16_t High = BK4819_ReadRegister(BK4819_REG_69);

    if ((High & 0x8000) == 0)
    {
        Low         = BK4819_ReadRegister(BK4819_REG_6A);
        *pCdcssFreq = ((High & 0xFFF) << 12) | (Low & 0xFFF);
        return BK4819_CSS_RESULT_CDCSS;
    }

    Low = BK4819_ReadRegister(BK4819_REG_68);

    if ((Low & 0x8000) == 0)
    {
        *pCtcssFreq = ((Low & 0x1FFF) * 4843) / 10000;
        return BK4819_CSS_RESULT_CTCSS;
    }

    return BK4819_CSS_RESULT_NOT_FOUND;
}

void BK4819_SetFrequencyScan(bool enable)
{
    // REG_32
    //
    // <15:14> 0 frequency scan time
    //         0 = 0.2 sec
    //         1 = 0.4 sec
    //         2 = 0.8 sec
    //         3 = 1.6 sec
    //
    // <13:1>  ???
    //
    // <0>     0 frequency scan enable
    //         1 = enable
    //         0 = disable
    //
    BK4819_WriteRegister(BK4819_REG_32,
        (  0u << 14) |          // 0 frequency scan Time
        (290u <<  1) |          // ???
        (enable ? 1u : 0u));    // frequency scan (1: enable | 0: disable)
}