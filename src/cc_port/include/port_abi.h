/* port_abi.h — Sonic-compatible ABI subset needed by close_call.c (verbatim).
 * Struct layouts replicate the real Sonic layouts (same hardware family);
 * the storage lives in OUR RAM block, values are OUR defaults (limitation L3:
 * vendor user settings are not read). Included by all shim headers.
 */
#ifndef PORT_ABI_H
#define PORT_ABI_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* ---------- radio.h subset ---------- */
typedef enum {
    MODULATION_FM = 0,
    MODULATION_AM = 1,
    MODULATION_USB = 2,
    MODULATION_UKNOWN = 3,
} ModulationMode_t;

typedef enum {
    CODE_TYPE_OFF = 0,
    CODE_TYPE_CONTINUOUS_TONE = 1,
    CODE_TYPE_DIGITAL = 2,
    CODE_TYPE_REVERSE_DIGITAL = 3,
} DCS_CodeType_t;

typedef struct {
    uint32_t     Frequency;
    DCS_CodeType_t CodeType;
    uint8_t      Code;
    uint8_t      Padding[2];
} FREQ_Config_t;

typedef struct {
    FREQ_Config_t  freq_config_RX;
    FREQ_Config_t  freq_config_TX;
    FREQ_Config_t *pRX;
    FREQ_Config_t *pTX;
    uint32_t       TX_OFFSET_FREQUENCY;
    uint16_t       StepFrequency;
    uint16_t       CHANNEL_SAVE;
    uint8_t        TX_OFFSET_FREQUENCY_DIRECTION;
    uint8_t        SquelchOpenRSSIThresh;
    uint8_t        SquelchOpenNoiseThresh;
    uint8_t        SquelchCloseGlitchThresh;
    uint8_t        SquelchCloseRSSIThresh;
    uint8_t        SquelchCloseNoiseThresh;
    uint8_t        SquelchOpenGlitchThresh;
    uint8_t        STEP_SETTING;
    uint8_t        OUTPUT_POWER;
    uint8_t        TXP_CalculatedSetting;
    bool           FrequencyReverse;
    uint8_t        CHANNEL_BANDWIDTH;
    uint8_t        SCANLIST_PARTICIPATION;
    uint16_t       Band;
    uint8_t        BUSY_CHANNEL_LOCK;
    ModulationMode_t Modulation;
    uint8_t        Compander;
    char           Name[16];
} VFO_Info_t;

#define FREQ_CHANNEL 0xFFFFu

void RADIO_InitInfo(VFO_Info_t *pInfo, uint16_t ChannelSave, uint32_t Frequency);
void RADIO_SetModulation(ModulationMode_t modulation);

/* ---------- settings.h subset (real Sonic layout) ---------- */
typedef struct {
    uint16_t ScreenChannel;
    uint16_t FreqChannel;
    uint16_t MrChannel;
    uint8_t  RX_VFO;
    uint8_t  TX_VFO;
    uint8_t  field7_0xa;
    uint8_t  field8_0xb;
    uint8_t  SQUELCH_LEVEL;
    uint8_t  TX_TIMEOUT_TIMER;
    bool     KEY_LOCK;
    bool     FlashlightOnRX;
    uint8_t  CHANNEL_DISPLAY_MODE;
    bool     TAIL_TONE_ELIMINATION;
    bool     VFO_OPEN;
    uint8_t  BATTERY_SAVE;
    uint8_t  BACKLIGHT_TIME;
    uint8_t  SCAN_RESUME_MODE;
    uint8_t  SCAN_LIST_DEFAULT;
    bool     SCAN_LIST_ENABLED;
    uint8_t  _pad_settings[32];
    uint8_t  MIC_SENSITIVITY;
    uint8_t  MIC_SENSITIVITY_TUNING;
    int16_t  BK4819_XTAL_FREQ_LOW;
    uint8_t  VOLUME_GAIN;
    uint8_t  DAC_GAIN;
    VFO_Info_t VfoInfo[2];
    uint8_t  KEY_M_LONG_PRESS_ACTION;
    uint8_t  BACKLIGHT_MIN;
    uint8_t  BACKLIGHT_MAX;
    uint8_t  BATTERY_TYPE;
} EEPROM_Config_t;

extern EEPROM_Config_t gEeprom;

void SETTINGS_SaveChannel(uint16_t Channel, uint8_t VFO, const VFO_Info_t *pVFO, uint8_t Mode);
void SETTINGS_SaveVfoIndices(void);
void SETTINGS_SaveSettings(void);

/* ---------- misc.h subset ---------- */
extern bool    gEnableSpeaker;
extern bool    gUpdateDisplay;
extern uint8_t gVfoConfigureMode;
enum { VFO_CONFIGURE_NONE = 0, VFO_CONFIGURE = 1, VFO_CONFIGURE_RELOAD = 2 };

/* ---------- ui/ui.h subset ---------- */
typedef enum {
    DISPLAY_MAIN = 0,
    DISPLAY_MENU = 1,
    DISPLAY_INVALID = 0xFFu,
} GUI_DisplayType_t;
extern GUI_DisplayType_t gScreenToDisplay;
extern GUI_DisplayType_t gRequestDisplayScreen;

/* ---------- driver/bk4819.h subset ---------- */
typedef enum {
    BK4819_REG_0D = 0x0D, BK4819_REG_0E = 0x0E,
    BK4819_REG_10 = 0x10, BK4819_REG_11 = 0x11,
    BK4819_REG_12 = 0x12, BK4819_REG_13 = 0x13,
    BK4819_REG_14 = 0x14, BK4819_REG_28 = 0x28, BK4819_REG_2A = 0x2A,
    BK4819_REG_2B = 0x2B, BK4819_REG_2C = 0x2C, BK4819_REG_2F = 0x2F,
    BK4819_REG_30 = 0x30,
    BK4819_REG_31 = 0x31, BK4819_REG_32 = 0x32,
    BK4819_REG_33 = 0x33, BK4819_REG_37 = 0x37,
    BK4819_REG_38 = 0x38, BK4819_REG_39 = 0x39,
    BK4819_REG_42 = 0x42, BK4819_REG_43 = 0x43,
    BK4819_REG_47 = 0x47, BK4819_REG_48 = 0x48,
    BK4819_REG_49 = 0x49, BK4819_REG_4D = 0x4D,
    BK4819_REG_4E = 0x4E, BK4819_REG_4F = 0x4F,
    BK4819_REG_67 = 0x67, BK4819_REG_68 = 0x68,
    BK4819_REG_69 = 0x69, BK4819_REG_6A = 0x6A,
    BK4819_REG_70 = 0x70, BK4819_REG_78 = 0x78,
    BK4819_REG_7B = 0x7B, BK4819_REG_7C = 0x7C,
    BK4819_REG_7E = 0x7E,
} BK4819_REGISTER_t;

typedef enum {
    BK4819_AF_MUTE = 0, BK4819_AF_FM = 1,
    BK4819_AF_BASEBAND2 = 5,
} BK4819_AF_Type_t;

typedef enum {
    BK4819_FILTER_BW_WIDE = 0, BK4819_FILTER_BW_NARROW = 1,
    BK4819_FILTER_BW_NARROWER = 2, BK4819_FILTER_BW_AM = 3,
} BK4819_FilterBandwidth_t;

typedef enum {
    BK4819_CSS_RESULT_NOT_FOUND = 0,
    BK4819_CSS_RESULT_CTCSS = 1,
    BK4819_CSS_RESULT_CDCSS = 2,
} BK4819_CssScanResult_t;

typedef enum {
    BK4819_GPIO0_PIN28_RX_ENABLE = 0,
    BK4819_GPIO1_PIN29_PA_ENABLE = 1,
    BK4819_GPIO3_PIN31_UHF_LNA = 3,
    BK4819_GPIO4_PIN32_VHF_LNA = 4,
} BK4819_GPIO_PIN_t;

uint16_t BK4819_ReadRegister(BK4819_REGISTER_t Register);
void BK4819_WriteRegister(BK4819_REGISTER_t Register, uint16_t Data);
void BK4819_SetAGC(bool enable);
void BK4819_InitAGC(ModulationMode_t modulation);
void BK4819_ToggleGpioOut(BK4819_GPIO_PIN_t Pin, bool bSet);
void BK4819_SetFilterBandwidth(BK4819_FilterBandwidth_t Bandwidth, bool weak_no_different);
void BK4819_SetFrequency(uint32_t Frequency);
void BK4819_SetupSquelch(uint8_t oRssi, uint8_t cRssi, uint8_t oNoise,
    uint8_t cNoise, uint8_t cGlitch, uint8_t oGlitch);
void BK4819_SetAF(BK4819_AF_Type_t AF);
void BK4819_RX_TurnOn(void);
void BK4819_PickRXFilterPathBasedOnFrequency(uint32_t Frequency);
void BK4819_SetRxAudioGain(void);
uint16_t BK4819_GetRSSI(void);
bool BK4819_GetFrequencyScanResult(uint32_t *pFrequency);
BK4819_CssScanResult_t BK4819_GetCxCSSScanResult(uint32_t *pCdcssFreq, uint16_t *pCtcssFreq);
void BK4819_SetFrequencyScan(bool enable);

/* ---------- dcs.h subset ---------- */
extern const uint16_t CTCSS_Options[50];
extern const uint16_t DCS_Options[104];
uint8_t DCS_GetCdcssCode(uint32_t Code);
uint8_t DCS_GetCtcssCode(int Code);

/* ---------- driver/keyboard.h subset (Sonic key codes) ---------- */
typedef enum {
    KEY_0 = 0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9,
    KEY_MENU, KEY_UP, KEY_DOWN, KEY_EXIT, KEY_STAR, KEY_F,
    KEY_PTT, KEY_SIDE2, KEY_SIDE1, KEY_INVALID,
} KEY_Code_t;
KEY_Code_t KEYBOARD_GetKey(void);

/* ---------- UI / display / misc drivers ---------- */
void UI_PrintStringSmallNormal(const char *pString, uint8_t Start, uint8_t End, uint8_t Line);
void UI_PrintStringSmallBold(const char *pString, uint8_t Start, uint8_t End, uint8_t Line);
void UI_DisplayFrequency(const char *string, uint8_t X, uint8_t Y, bool center);
void UI_DisplayClear(void);
void ST7565_BlitFullScreen(void);
void BACKLIGHT_SetBrightness(uint8_t b);
void BACKLIGHT_Update(void);
void GPIO_EnableAudioPath(void);
void GPIO_DisableAudioPath(void);
void PY25Q16_ReadBuffer(uint32_t addr, void *buf, uint32_t len);
void PY25Q16_WriteBuffer(uint32_t addr, const void *buf, uint32_t len, bool append);
void PY25Q16_SectorErase(uint32_t addr);
void SYSTEM_DelayMs(uint32_t ms);
void SYSTICK_DelayUs(uint32_t us);
int snprintf_(char *buffer, size_t count, const char *format, ...);

#endif
