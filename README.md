# newfw — UV-K1 RADIO (RX-only scanner firmware)

Firmware for the Quansheng UV-K1 / UV-K5 V3 family (Puya PY32F071 + BK4829),
built for listening and scanning. Boot screen: **UV-K1 RADIO**.

- **Receive only**: `ENABLE_RX_ONLY` is forced on; PTT never transmits.
- **Close Call**: frequency-counter capture of nearby transmitters, with an
  RSSI sweep for the airband (AIR preset), a ±500 kHz peak search per
  capture, digital (DMR/TDMA) detection, tone display/tone squelch and a
  capture log.
- **List scans** use the normal main display with both VFOs visible. CIV LIST,
  MIL LIST, CIV+MIL LIST, SAT LIST and CHANNEL SCAN (also F+7) show the number
  of measured channels and a progress bar in the center row. The bar includes
  blocked entries that the scanner skips. The normal S-meter takes that row
  during main-receiver reception. Key 7 selects one of five speeds (`S1` to
  `S5`). While a channel plays inside the scan, the row shows its frequency
  and name. A key that changes a setting shows the new value there briefly.
  Each power-on starts at the normal speed (`S1`). EXIT stops the scan.
- **Spectrum scans** in the Quick Menu include AIRBAND SCAN (118–136.675 MHz AM),
  MIL AIR SCAN (225–400 MHz AM), PMR446, UHF survey, SATCOM, range and band
  scans. Key 7 sets the scan speed and STAR/F adjust the minimum dBm.
- **Aviation scans** (AIRBAND, CIV LIST, MIL AIR, MIL LIST):
  - key 1 = DX: opens 6 dB lower, accepts a less steady level, holds longer;
  - key 6 = listen setting NORM (chip AGC) > KA (KA-52M V8 AGC tables) >
    KAF (fixed max gain) > AMF (the software AM gain servo);
  - civil airband locks are centred on their 8.33 kHz channel;
  - the airband has its own minimum dBm (shown as `A-115`); the spectrum's
    dBm scale uses the calibration of the band being scanned (as the main
    S-meter does), not that of the band the VFO happens to be on;
  - spectrum settings are saved ~1 s after a change.
- **Scan-to-main** is enabled by default in the ScnMain menu. CIV LIST, MIL LIST,
  CIV+MIL LIST, AIRBAND SCAN, MIL AIR SCAN and Close Call hand a found signal
  to the main receiver with its frequency, modulation, filter and step.
  After 3 s without reception, the scan resumes on the heard channel with
  the learned noise floors. Any key stops the automatic resume.
- **List / memory-channel scans** open a channel the moment it reads over its
  own noise gate (not at the end of the sweep), re-measure the last 4 active
  channels between every 12 list steps for 2 minutes, and check a channel
  that keeps failing the confirmation only every other sweep.
- **AM**: the main screen uses the software AM gain servo (`ENABLE_AM_FIX`,
  `App/driver/am_fix.c`) with an RSSI noise gate; Close Call drives the same
  servo during airband locks. The gate mutes 50 ms after the carrier drops
  10 dB under its own level (carrier gone), else after 150 ms under the
  floor-relative level.
- Blocked everywhere: the radio's own spurs (24/26 MHz harmonics), the
  airband data link (ACARS 131.525/131.550/131.725/131.825, VDL
  136.700–136.975) and C2000/TETRA (380–385, 390–395 MHz), plus the user's
  permanent block list (SIDE1 in the spectrum, BLOCK in Close Call).

## Build

The CI (`.github/workflows/main.yml`) builds the S1K preset; locally:

```bash
sudo apt-get install -y gcc-arm-none-eabi libnewlib-arm-none-eabi cmake ninja-build
VER="$(tr -d '[:space:]' < VERSION)"
cmake --preset S1K -B build/S1K -DVERSION_STRING_1="$VER" -DVERSION_STRING_2="$VER"
cmake --build build/S1K -j
```

Output: `build/S1K/firmware.bin` (the CI publishes it as
`UV-K1-Firmware-<VERSION>.bin`). `compile-with-docker.sh` builds the same in
the Docker image from `Dockerfile`; `flash.py` / `Load_USB.sh` flash a `.bin`
over the serial bootloader (port in `.env`).

See `.DOWNLOAD_HERE/` for the matching CHIRP driver.
