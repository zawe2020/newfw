/* vendor_shim.h — vendor primitive addresses + port ABI for the Close Call port.
 *
 * Evidence basis (all read-only, in rewnfw/analysis/):
 *  FUN_08000698(reg,val)  BK48xx bit-banged SPI write, same-value shadow cache
 *  FUN_08004040(reg)      BK48xx SPI read -> u16, updates cache
 *  FUN_0800060c(n)        SysTick-CVR busy-wait delay, per-unit unknown
 *  FUN_08015224(a,b,c)    display dispatcher (screen-id based, semantics unknown)
 *  FUN_08000978           key-matrix scanner, values from missing-tail keymap
 *  0x40003000             IWDG_KR, fed with 0xAAAA every main-loop iteration
 *
 * ASSUMPTIONS (all marked, see PORT_STATUS.md):
 *  A1 code base 0x0801D540 provisional (tail region, occupancy unproven).
 *  A2 our RAM block at 0x20003C00, 1KB (stack depth / vendor heap unknown).
 *  A3 delay factor TBD (timing degraded until calibrated, not fatal).
 *  A4 display/keys/menu-entry semantics unknown -> stubs (TODO-FROM-DUMP).
 */
#ifndef VENDOR_SHIM_H
#define VENDOR_SHIM_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef void (*vendor_bk_write_fn)(uint16_t reg, uint16_t val);
typedef uint16_t (*vendor_bk_read_fn)(uint16_t reg);
typedef void (*vendor_delay_fn)(uint32_t n);
typedef uint32_t (*vendor_keyscan_fn)(void);
typedef void (*vendor_disp_fn)(uint32_t a, uint32_t b, uint32_t c);

#define VENDOR_BK_WRITE   ((vendor_bk_write_fn)0x08000699)
#define VENDOR_BK_READ    ((vendor_bk_read_fn)0x08004041)
#define VENDOR_DELAY      ((vendor_delay_fn)0x0800060D)
#define VENDOR_KEYSCAN    ((vendor_keyscan_fn)0x080009D9)
/* NOTE: main loop reads the key via FUN_080009d8; the raw matrix scan is
 * FUN_08000978. Either may need the tail keymap; both marked L1. */
#define VENDOR_DISPLAY    ((vendor_disp_fn)0x08015225)

#define IWDG_KR (*(volatile uint16_t *)0x40003000u)
static inline void PORT_FeedWatchdog(void) { IWDG_KR = 0xAAAAu; }

/* A3: vendor delay units unknown; factor calibrated later. */
#ifndef PORT_DELAY_FACTOR
#define PORT_DELAY_FACTOR 1u
#endif

/* Our private RAM block (A2). Base + size fixed here so the linker script
 * and the overlap audit share one definition. */
#define PORT_RAM_BASE 0x20003C00u
#define PORT_RAM_SIZE 0x400u

/* BK chip register numbers (BK4819/BK4829, from Sonic bk4819-regs.h --
 * chip documentation knowledge, same radio IC family). */
enum {
    BKREG_0D = 0x0D, BKREG_0E = 0x0E,
    BKREG_10 = 0x10, BKREG_11 = 0x11, BKREG_12 = 0x12,
    BKREG_13 = 0x13, BKREG_14 = 0x14,
    BKREG_28 = 0x28, BKREG_2A = 0x2A, BKREG_2B = 0x2B,
    BKREG_2C = 0x2C, BKREG_2F = 0x2F, BKREG_30 = 0x30,
    BKREG_31 = 0x31, BKREG_32 = 0x32, BKREG_33 = 0x33,
    BKREG_37 = 0x37, BKREG_38 = 0x38, BKREG_39 = 0x39,
    BKREG_42 = 0x42, BKREG_43 = 0x43, BKREG_47 = 0x47,
    BKREG_48 = 0x48, BKREG_49 = 0x49, BKREG_4D = 0x4D,
    BKREG_4E = 0x4E, BKREG_4F = 0x4F, BKREG_67 = 0x67,
    BKREG_68 = 0x68, BKREG_69 = 0x69, BKREG_6A = 0x6A,
    BKREG_70 = 0x70, BKREG_78 = 0x78, BKREG_7B = 0x7B,
    BKREG_7C = 0x7C, BKREG_7E = 0x7E,
};

/* Modulation / AF / bandwidth enums (Sonic values, chip-level). */
typedef enum { PORT_MOD_FM = 0, PORT_MOD_AM = 1, PORT_MOD_USB = 2 } port_mod_t;
enum {
    PORT_AF_MUTE = 0, PORT_AF_FM = 1,
    PORT_AF_BASEBAND2 = 5,
    PORT_BW_WIDE = 0, PORT_BW_NARROW = 1,
    PORT_BW_NARROWER = 2, PORT_BW_AM = 3,
    PORT_CSS_NOT_FOUND = 0, PORT_CSS_CTCSS = 1, PORT_CSS_CDCSS = 2,
};

/* Minimal VFO + config state owned by the port (Sonic-compatible fields
 * actually used by close_call.c; our own RAM, NOT the vendor's layout). */
typedef struct { uint32_t Frequency; } port_freq_cfg_t;
typedef struct {
    port_freq_cfg_t freq_config_RX;
    uint8_t         CHANNEL_BANDWIDTH;
    uint8_t         Modulation;
    uint8_t         _pad[2];
} port_vfo_t;

typedef struct {
    uint8_t  TX_VFO;
    uint8_t  field7_0xa;   /* CC threshold dBm + 120 */
    uint8_t  field8_0xb;   /* CC preset index */
    uint8_t  BACKLIGHT_MIN;
    uint8_t  BACKLIGHT_MAX;
    uint16_t ScreenChannel;
    uint16_t MrChannel;
    port_vfo_t VfoInfo[2];
} port_eeprom_t;

extern port_eeprom_t port_eeprom;
extern bool port_speaker_on;
extern uint8_t port_gpio33_state;

#endif
