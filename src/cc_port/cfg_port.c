/* cfg_port.c — config/VFO/modulation/tone tables owned by the port.
 * Tone tables are the standard public UV-K5 tone sets. Persistence is
 * RAM-only (no verified flash map -> no cross-boot state; limitation L2).
 */
#include "port_abi.h"
#include <string.h>

uint8_t gVfoConfigureMode = VFO_CONFIGURE_NONE;

const uint16_t CTCSS_Options[50] = {
     670,  693,  719,  744,  770,  797,  825,  854,  885,  915,
     948,  974, 1000, 1035, 1072, 1109, 1148, 1188, 1230, 1273,
    1318, 1365, 1413, 1462, 1514, 1567, 1598, 1622, 1655, 1679,
    1713, 1738, 1773, 1799, 1835, 1862, 1899, 1928, 1966, 1995,
    2035, 2065, 2107, 2181, 2257, 2291, 2336, 2418, 2503, 2541
};

const uint16_t DCS_Options[104] = {
    0x0013, 0x0015, 0x0016, 0x0019, 0x001A, 0x001E, 0x0023, 0x0027,
    0x0029, 0x002B, 0x002C, 0x0035, 0x0039, 0x003A, 0x003B, 0x003C,
    0x004C, 0x004D, 0x004E, 0x0052, 0x0055, 0x0059, 0x005A, 0x005C,
    0x0063, 0x0065, 0x006A, 0x006D, 0x006E, 0x0072, 0x0075, 0x007A,
    0x007C, 0x0085, 0x008A, 0x0093, 0x0095, 0x0096, 0x00A3, 0x00A4,
    0x00A5, 0x00A6, 0x00A9, 0x00AA, 0x00AD, 0x00B1, 0x00B3, 0x00B5,
    0x00B6, 0x00B9, 0x00BC, 0x00C6, 0x00C9, 0x00CD, 0x00D5, 0x00D9,
    0x00DA, 0x00E3, 0x00E6, 0x00E9, 0x00EE, 0x00F4, 0x00F5, 0x00F9,
    0x0109, 0x010A, 0x010B, 0x0113, 0x0119, 0x011A, 0x0125, 0x0126,
    0x012A, 0x012C, 0x012D, 0x0132, 0x0134, 0x0135, 0x0136, 0x0143,
    0x0146, 0x014E, 0x0153, 0x0156, 0x015A, 0x0166, 0x0175, 0x0186,
    0x018A, 0x0194, 0x0197, 0x0199, 0x019A, 0x01AC, 0x01B2, 0x01B4,
    0x01C3, 0x01CA, 0x01D3, 0x01D9, 0x01DA, 0x01DC, 0x01E3, 0x01EC,
};

static uint32_t dcs_golay(uint32_t cw)
{
    unsigned int i;
    uint32_t w = cw;
    for (i = 0; i < 12; i++) {
        w <<= 1;
        if (w & 0x1000u) w ^= 0x08EAu;
    }
    return cw | ((w & 0x0FFEu) << 11);
}

uint8_t DCS_GetCdcssCode(uint32_t code)
{
    unsigned int i;
    for (i = 0; i < 23; i++) {
        uint32_t shift;
        if (((code >> 9) & 0x7u) == 4) {
            unsigned int j;
            for (j = 0; j < 104; j++)
                if (DCS_Options[j] == (code & 0x1FFu)) {
                    if (dcs_golay(DCS_Options[j] + 0x800u) == code)
                        return (uint8_t)j;
                }
        }
        shift = code >> 1;
        if (code & 1u) shift |= 0x400000u;
        code = shift;
    }
    return 0xFF;
}

uint8_t DCS_GetCtcssCode(int code)
{
    unsigned int i;
    uint8_t result = 0xFF;
    int smallest = 50;
    for (i = 0; i < 50; i++) {
        int delta = code - (int)CTCSS_Options[i];
        if (delta < 0) delta = -delta;
        if (smallest > delta) { smallest = delta; result = (uint8_t)i; }
    }
    return result;
}

void RADIO_InitInfo(VFO_Info_t *info, uint16_t ch_save, uint32_t freq)
{
    memset(info, 0, sizeof(*info));
    info->CHANNEL_SAVE = ch_save;
    info->freq_config_RX.Frequency = freq;
    info->freq_config_TX.Frequency = freq;
    info->pRX = &info->freq_config_RX;
    info->pTX = &info->freq_config_TX;
    info->Modulation = MODULATION_FM;
    info->CHANNEL_BANDWIDTH = BK4819_FILTER_BW_NARROW;
}

void RADIO_SetModulation(ModulationMode_t modulation)
{
    if (modulation == MODULATION_AM) {
        uint16_t v = BK4819_ReadRegister(BK4819_REG_31);
        BK4819_WriteRegister(BK4819_REG_31, (uint16_t)(v | 1u));
        BK4819_WriteRegister(BK4819_REG_42, 0x6F5C);
        BK4819_WriteRegister(BK4819_REG_2A, 0x7434);
        BK4819_WriteRegister(BK4819_REG_2B, 0x0400);
        BK4819_WriteRegister(BK4819_REG_2F, 0x9990);
        BK4819_SetFilterBandwidth(BK4819_FILTER_BW_AM, true);
    } else {
        uint16_t v = BK4819_ReadRegister(BK4819_REG_31);
        BK4819_WriteRegister(BK4819_REG_31, (uint16_t)(v & 0xFFFEu));
        BK4819_SetAF(BK4819_AF_FM);
    }
}

void SETTINGS_SaveChannel(uint16_t ch, uint8_t vfo, const VFO_Info_t *info, uint8_t n)
{ (void)ch; (void)vfo; (void)info; (void)n; }
void SETTINGS_SaveSettings(void) {}
void SETTINGS_SaveVfoIndices(void) {}

void PY25Q16_ReadBuffer(uint32_t addr, void *buf, uint32_t len)
{ (void)addr; memset(buf, 0xFF, len); }
void PY25Q16_WriteBuffer(uint32_t addr, const void *buf, uint32_t len, bool append)
{ (void)addr; (void)buf; (void)len; (void)append; }
void PY25Q16_SectorErase(uint32_t addr) { (void)addr; }
