/* bk_port.c — BK48xx radio layer reimplemented on vendor SPI primitives.
 *
 * Register sequences follow the BK chip protocol for the BK4819/BK4829 IC
 * family (same radio chip as the Sonic firmware drives); transport is the
 * vendor's bit-banged SPI write/read. Differences vs a from-scratch driver:
 * stateless where possible (live reads instead of caches, since the vendor
 * firmware owns the chip too); RX-only (reg 0x30 TX bits never set).
 */
#include "port_abi.h"
#include "../vendor_shim.h"

EEPROM_Config_t gEeprom;
bool gEnableSpeaker = false;
bool gUpdateDisplay = false;
GUI_DisplayType_t gScreenToDisplay = DISPLAY_MAIN;
GUI_DisplayType_t gRequestDisplayScreen = DISPLAY_MAIN;
static uint8_t gpio33_state = 0;

uint16_t BK4819_ReadRegister(BK4819_REGISTER_t reg)
{
    return VENDOR_BK_READ((uint16_t)reg);
}

void BK4819_WriteRegister(BK4819_REGISTER_t reg, uint16_t val)
{
    VENDOR_BK_WRITE((uint16_t)reg, val);
}

void BK4819_SetAGC(bool enable)
{
    uint16_t cur = BK4819_ReadRegister(BK4819_REG_7E);
    if ((!(cur & (1u << 15))) == enable)
        return;
    BK4819_WriteRegister(BK4819_REG_7E, (uint16_t)((cur & ~(1u << 15) & ~(0x7u << 12))
        | ((!enable) << 15) | (3u << 12)));
}

void BK4819_InitAGC(ModulationMode_t modulation)
{
    BK4819_WriteRegister(BK4819_REG_10, 0x0318);
    BK4819_WriteRegister(BK4819_REG_11, 0x033A);
    BK4819_WriteRegister(BK4819_REG_12, 0x035D);
    BK4819_WriteRegister(BK4819_REG_13, 0x03FF);
    if (modulation == MODULATION_AM) {
        BK4819_WriteRegister(BK4819_REG_14, 0x0000);
        BK4819_WriteRegister(BK4819_REG_49, (0u << 14) | (50u << 7) | (32u << 0));
    } else {
        BK4819_WriteRegister(BK4819_REG_14, 0x0019);
        BK4819_WriteRegister(BK4819_REG_49, (0u << 14) | (84u << 7) | (48u << 0));
    }
    BK4819_WriteRegister(BK4819_REG_7B, 0x8420);
    BK4819_WriteRegister(BK4819_REG_7C, 0x8000);
}

void BK4819_ToggleGpioOut(BK4819_GPIO_PIN_t pin, bool set)
{
    if (set)
        gpio33_state |= (uint8_t)(0x40u >> (uint8_t)pin);
    else
        gpio33_state &= (uint8_t)~(0x40u >> (uint8_t)pin);
    BK4819_WriteRegister(BK4819_REG_33, gpio33_state);
}

void BK4819_SetFilterBandwidth(BK4819_FilterBandwidth_t bw, bool weak_no_different)
{
    (void)weak_no_different;
    uint16_t val;
    switch (bw) {
    case BK4819_FILTER_BW_WIDE:     val = 0x3028; break;
    case BK4819_FILTER_BW_NARROW:   val = 0x4048; break;
    case BK4819_FILTER_BW_NARROWER: val = 0x2058; break;
    case BK4819_FILTER_BW_AM:       val = 0x345C; break;
    default:                        val = 0x005C; break;
    }
    BK4819_WriteRegister(BK4819_REG_43, val);
}

void BK4819_SetFrequency(uint32_t freq)
{
    BK4819_WriteRegister(BK4819_REG_38, (uint16_t)(freq & 0xFFFFu));
    BK4819_WriteRegister(BK4819_REG_39, (uint16_t)((freq >> 16) & 0xFFFFu));
}

void BK4819_SetAF(BK4819_AF_Type_t af)
{
    BK4819_WriteRegister(BK4819_REG_47, (uint16_t)(0x6042u | ((uint16_t)af << 8)));
}

void BK4819_RX_TurnOn(void)
{
    BK4819_WriteRegister(BK4819_REG_37, 0x9F1F);
    BK4819_WriteRegister(BK4819_REG_30, 0);
    BK4819_WriteRegister(BK4819_REG_30, 0xBFF1);
}

void BK4819_SetupSquelch(uint8_t oRssi, uint8_t cRssi, uint8_t oNoise,
        uint8_t cNoise, uint8_t cGlitch, uint8_t oGlitch)
{
    BK4819_WriteRegister(BK4819_REG_70, 0);
    BK4819_WriteRegister(BK4819_REG_4D, (uint16_t)(0xA000u | cGlitch));
    BK4819_WriteRegister(BK4819_REG_4E, (uint16_t)((1u << 14) | (5u << 11)
        | (3u << 9) | (1u << 8) | oGlitch));
    BK4819_WriteRegister(BK4819_REG_4F,
        (uint16_t)(((uint16_t)cNoise << 8) | oNoise));
    BK4819_WriteRegister(BK4819_REG_78,
        (uint16_t)(((uint16_t)oRssi << 8) | cRssi));
    BK4819_SetAF(BK4819_AF_MUTE);
    BK4819_RX_TurnOn();
}

void BK4819_PickRXFilterPathBasedOnFrequency(uint32_t freq)
{
    if (freq < 28000000u) {
        BK4819_ToggleGpioOut(BK4819_GPIO4_PIN32_VHF_LNA, true);
        BK4819_ToggleGpioOut(BK4819_GPIO3_PIN31_UHF_LNA, false);
    } else if (freq == 0xFFFFFFFFu) {
        BK4819_ToggleGpioOut(BK4819_GPIO4_PIN32_VHF_LNA, false);
        BK4819_ToggleGpioOut(BK4819_GPIO3_PIN31_UHF_LNA, false);
    } else {
        BK4819_ToggleGpioOut(BK4819_GPIO4_PIN32_VHF_LNA, false);
        BK4819_ToggleGpioOut(BK4819_GPIO3_PIN31_UHF_LNA, true);
    }
}

void BK4819_SetRxAudioGain(void)
{
    BK4819_WriteRegister(BK4819_REG_48,
        (uint16_t)((11u << 12) | (0u << 10) | (3u << 4) | 8u));
}

uint16_t BK4819_GetRSSI(void)
{
    return (uint16_t)(BK4819_ReadRegister(BK4819_REG_67) & 0x01FFu);
}

bool BK4819_GetFrequencyScanResult(uint32_t *pFreq)
{
    uint16_t hi = BK4819_ReadRegister(BK4819_REG_0D);
    bool finished = (hi & 0x8000u) == 0;
    if (finished) {
        uint16_t lo = BK4819_ReadRegister(BK4819_REG_0E);
        *pFreq = ((uint32_t)(hi & 0x7FFu) << 16) | lo;
    }
    return finished;
}

BK4819_CssScanResult_t BK4819_GetCxCSSScanResult(uint32_t *pCdcss, uint16_t *pCtcss)
{
    uint16_t hi = BK4819_ReadRegister(BK4819_REG_69);
    uint16_t lo;
    if ((hi & 0x8000u) == 0) {
        lo = BK4819_ReadRegister(BK4819_REG_6A);
        *pCdcss = ((uint32_t)(hi & 0xFFFu) << 12) | (lo & 0xFFFu);
        return BK4819_CSS_RESULT_CDCSS;
    }
    lo = BK4819_ReadRegister(BK4819_REG_68);
    if ((lo & 0x8000u) == 0) {
        *pCtcss = (uint16_t)(((uint32_t)(lo & 0x1FFFu) * 4843u) / 10000u);
        return BK4819_CSS_RESULT_CTCSS;
    }
    return BK4819_CSS_RESULT_NOT_FOUND;
}

void BK4819_SetFrequencyScan(bool enable)
{
    BK4819_WriteRegister(BK4819_REG_32,
        (uint16_t)((0u << 14) | (290u << 1) | (enable ? 1u : 0u)));
}
