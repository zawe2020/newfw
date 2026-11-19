# newfw — UV-K1 RADIO (RX-only scanner firmware)

Firmware for the Quansheng UV-K1 / UV-K5 V3 family (Puya PY32F071 + BK4829),
built for listening and scanning. Boot screen: **UV-K1 RADIO**.

- **Receive only**: `ENABLE_RX_ONLY` is forced on; PTT never transmits.
- **Close Call**: frequency-counter capture of nearby transmitters, with an
  RSSI sweep for the airband (AIR preset), a ±500 kHz peak search per
  capture, digital (DMR/TDMA) detection, tone display/tone squelch and a
  capture log.
- **Spectrum scans** (Quick Menu): AIRBAND SCAN (118–136.675 MHz AM, key 1 =
  DX, key 6 = NORM / KA / KAF receive settings), MIL AIR SCAN (225–400 MHz
  AM), MIL LIST (built-in military aviation frequency table), PMR446, UHF
  survey, SATCOM, plus range / memory-channel / band scans. Key 7 sets the
  scan speed.
- **AM**: the main screen uses the software AM gain servo (`ENABLE_AM_FIX`,
  `App/driver/am_fix.c`) with an RSSI noise gate; Close Call drives the same
  servo during airband locks. The spectrum scans listen with the chip AGC
  (AIRBAND SCAN key 6: KA = KA-52M V8 AGC tables, KAF = fixed max gain).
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
