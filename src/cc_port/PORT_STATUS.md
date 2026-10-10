# PORT_STATUS — Close Call + Quick Menu port (branch `rewrite-v5.9w`)

## What builds

`src/cc_port/` compiles clean and links (provisional base `0x0801D540`):

| TU | role | notes |
|---|---|---|
| `close_call.c` | **verbatim copy** (md5 `86d9bd9e…`) of the Sonic `APP_RunCloseCall` engine | zero modifications; AM_FIX excluded (no `ENABLE_AM_FIX`) |
| `include/` | Sonic-compatible shim headers (`port_abi.h` + 21 path-compatible stubs) | real Sonic struct layouts; storage is ours |
| `bk_port.c` | BK48xx layer on vendor SPI `08000698`/`08004040` | stateless/live-read; RX-only (`0xBFF1`) |
| `sys_port.c` | delays, EABI div, tiny libc/`snprintf_` | owned code, no vendor-lib dependency |
| `cfg_port.c` | VFO/modulation/tones, RAM-only persistence | standard public tone tables |
| `ui_stub.c` | display/keys/audio shims | **stubs (L1)** — see below |
| `quickmenu.c` | lean Quick Menu: CLOSE CALL / LIGHT / EXIT | entry-point structure |

Build: `cd src/cc_port && sh build.sh` (ARM GCC 13.3, `-Os -fno-jump-tables`).

## Exact size accounting (measured, `ccfull.elf`)

- `.text` (+merged rodata) **11,680 B** + `.data` 4 B = **11,684 B** flash
- `.bss` **844 B** (fits the 1 KiB provisional RAM block at `0x20003C00`)
- Flash available `0x0801D540`→`0x08020000` = **10,948 B**
- **Deficit: 736 B** — the port does not fit even if the whole tail were free
- Biggest contributors: `APP_RunCloseCall` 4,720 · `CC_HandleKey` 740 ·
  `CC_Verify` 556 · `CC_Render` 536 · `snprintf_` 376 · `CC_WalkPeak` 290 ·
  `CC_LockOn` 256 · `ccPresets` 220 · `DCS_Options` 208
- Compiler flags exhausted: `-Oz` == `-Os`, jump tables save only 4 B,
  helpers (~700 B total) all genuinely used. No safe cuts inside scope
  ("copy the current CLOSE CALL" — verbatim).

## Limitations (what a flash dump / hardware would unblock)

- **L0 placement:** 736 B over budget; tail occupancy unproven (factory
  resources likely live there — 426 known refs). Reclaiming scattered
  ~684 B dead-code pockets is possible but unverifiable without HW test.
- **L1 display/keys:** vendor display takes screen IDs (semantics unknown);
  key values live in the missing-tail keymap. UI shims record-but-don't-
  render; key map is identity (wrong until dump). Marked `TODO-FROM-DUMP`.
- **L2 persistence:** RAM-only (no verified flash map). Log/threshold state
  does not survive reboot.
- **L3 settings:** port uses its own defaults (backlight min/max, volume);
  vendor user settings are not read.
- **A3 delays:** vendor delay units unverified (`PORT_DELAY_FACTOR`).

## Options to close the 736 B gap (ranked)

1. Full 128 KB dump → verify tail occupancy + keymap + display driver;
   place port + finish L1–L3 (recommended, unblocks everything).
2. Drop Quick Menu LIGHT item + `snprintf_` width handling (~150 B) —
   still ~590 B short; needs a feature cut from `close_call.c` itself.
3. Replace the (already debranded) OUROBEANS easter egg with Close Call —
   needs its code bounds from a dump; changes stock features (out of scope
   as agreed).

## Verification status

- [x] `close_call.c` byte-identical to Sonic source
- [x] Full port compiles with zero errors, links, entry `APP_RunQuickMenu`
- [x] Watchdog feed + RX-only register discipline by construction
- [x] Overlap audit vs 426 known out-of-image refs (see `build.sh`)
- [ ] NOT flash-tested (no hardware) — do not flash this branch
