# newfw — UV-K1 RADIO (RX-only scanner firmware)

Firmware for the Quansheng UV-K1 / UV-K5 V3 family (Puya PY32F071 + BK4829),
built for listening and scanning. Two images with the same functions:
**UV-K1** (boot screen UV-K1 RADIO) and **UV-K5V3** (UV-K5V3 RADIO); they
differ only in name and reset defaults (`App/variant.h`). The calibration
is not in the firmware: every radio keeps and uses its own.

- **Receive only**: `ENABLE_RX_ONLY` is forced on; PTT never transmits.
- **Close Call**: frequency-counter capture of nearby transmitters, with an
  RSSI sweep for the airband (AIR preset), a ±500 kHz peak search per
  capture, digital (DMR/TDMA) detection, tone display/tone squelch and a
  capture log.
- **Spectrum scans** (Quick Menu): AIRBAND SCAN (118–136.675 MHz AM), MIL
  AIR SCAN (225–400 MHz AM), CIV LIST (163 civil NL airband frequencies),
  MIL LIST (230 military aviation frequencies, NL / NATO), CIV+MIL LIST
  (both), SAT LIST (143 UHF SATCOM 25 kHz transponders, FM) - the lists show
  the name of the last channel heard - PMR446, UHF survey, SATCOM, plus range / memory-channel / band
  scans. Key 7 sets the scan speed; STAR/F the minimum dBm.
- **Aviation scans** (AIRBAND, CIV LIST, MIL AIR, MIL LIST):
  - key 1 = DX: opens 6 dB lower, accepts a less steady level, holds longer;
  - key 6 = listen setting NORM (chip AGC) > KA (KA-52M V8 AGC tables) >
    KAF (fixed max gain) > AMF (the software AM gain servo);
  - civil airband locks are centred on their 8.33 kHz channel;
  - the airband has its own minimum dBm (shown as `A-115`); the spectrum's
    dBm scale uses the calibration of the band being scanned (as the main
    S-meter does), not that of the band the VFO happens to be on;
  - spectrum settings are saved ~1 s after a change.
- **Main-screen scanner** (`App/app/listscan.c`): every scan except BAND SCAN
  (Quick Menu AIRBAND SCAN, CIV LIST, MIL AIR SCAN, MIL LIST, CIV+MIL LIST,
  NL LIST (Dutch airports, traffic inbound to NL - SUGOL / ARTIP / RIVER,
  ACC inbound sectors, MUAC Delta - the Dutch military, gliding, ballooning
  and air-air; no ATIS, handling or departures),
  PMR446 SCAN (16 ch), UHF SCAN (400-470, 25 kHz + 12.5 kHz centring),
  CHANNEL SCAN (memory channels of the active list, their modulation and
  name), RANGE SCAN (+-1 MHz around the VFO, its step), SATCOM SCAN
  (243-270 MHz, FM + AFC), SAT LIST; F+6 / F+9 range, F+7 channels, SIDE1 /
  SIDE2 on the main screen SATCOM): no spectrum screen. The main screen shows the swept frequency, list position, Sql
  level, a progress bar and the channel name. A channel whose RSSI reaches
  the radio's own squelch open level (menu Sql, the calibration table of its
  band) and passes a second look (RSSI + noise indicator) is tuned on the
  main screen at once; the main screen's squelch decides (0.4 s, else the
  channel is skipped 10 s, busy channels 2 s). The 6 channels heard last (5 min) are re-measured every 4
  steps. Keys: EXIT stop (stays
  on the channel), UP/DOWN skip the call (30 s) or jump 10 % while sweeping,
  SIDE1 block the frequency for good, 7 the scan speed: S1 (default) the
  F4HWN fast scan (its ENABLE_FEAT_F4HWN_SCAN_FASTER: glitch settle <= 50 us,
  first read discarded, 6 ch per 10 ms tick ~600 ch/s, a near reading read
  again after 350 us), S2..S6 a fixed 1.5 / 3 / 6 / 10 / 15 ms settle.
  Candidate as F4HWN: >= 4 dB over the sweep's running noise floor (VHF /
  UHF path, relearned each pass) and at most 8 / 6 / 5 / 4 / 3 / 2 dB
  (S1..S6) under the Sql open level; the settled second look (25 ms) applies
  all three chip-squelch criteria at the Sql level (RSSI, noise, glitch); a
  tuned channel whose squelch does not open within 0.4 s is skipped for 10 s.
  A channel that keeps failing the second look (15 ms) pauses 0.5 / 1 / 2 /
  5 s (escalating while it keeps failing within 10 s; reset once it
  opens). AM silent carrier: squelch open but the RSSI flat (< 2 dB) for
  3 s - no voice - the scan goes on and skips it 5 s (10 / 20 / 30 s if
  the same carrier stays silent within a minute). After a call: 0.3 s,
  then the sweep goes on in the background and the channel just heard is
  re-measured between every 2 steps for 5 s (the reply).
- **AM squelch scale**: on AM (main screen, list scanner)
  Sql uses 4 dB steps - open -117 + 4 x Sql dBm (Sql1 -113, Sql3 -105, Sql5
  -97, Sql8 -85, Sql9 -81), close 3 dB under; the calibration's RSSI levels
  span only 8 dB over Sql 1-9. FM keeps the calibration.
- **AM audio leveller** (menu AmBst, default ON): while a carrier is heard,
  the AF gain is raised by the dB the carrier sits under AMTarg (front end
  already at full gain: far aircraft), up to 16 dB, 1 dB per 50 ms.
- **Always-on display** (menu AOD, OFF / 3 % ... 78 %, the duty cycle of the
  BLMin level): after the light timeout the screen stays lit at that level
  instead of going dark; full brightness on a key and, switched on with
  it, on every call. Reset default ~40 % (level 7).
- **Close Call** listens on its own screen, exactly as V0.0.101, without the
  spectrum view (the +-0.5 MHz peak search per capture runs in the
  background); keys are read every 2 ms during its waits (EXIT /
  MENU act at once) (no hand-off
  to the main screen; minimum dBm on UP/DOWN); on its screen the AM servo,
  AM noise gate, chip squelch delays (5 / 3) and audio filters (expander
  1:2, RxNR) run as in V0.0.101, the main screen and the list scanner use
  the newer AM.
- **List / memory-channel scans** open a channel the moment it reads over its
  own noise gate (not at the end of the sweep), re-measure the last 4 active
  channels between every 12 list steps for 2 minutes, and check a channel
  that keeps failing the confirmation only every other sweep.
- **Aviation scans, two stages**: anything 5 dB over its own noise is a
  candidate; the confirmation measures the settled level (the quick sweep
  reading comes out low) and only that has to clear the dBm gate (a
  candidate that settles under it costs one 20 ms read).
- **AM**: the main screen uses the software AM gain servo (`ENABLE_AM_FIX`,
  `App/driver/am_fix.c`) with an RSSI noise gate; Close Call drives the same
  servo during airband locks. The gate mutes 50 ms after the carrier drops
  10 dB under its own level (carrier gone), else after 150 ms under the
  floor-relative level. The servo steers on the peak over 80 ms (the RSSI of
  an AM carrier follows the voice: steering on a 20 ms average pumped the
  speech), cuts at once, raises ~30 dB/s; target menu AMTarg (-100..-70 dBm,
  default -89, the average carrier level: the 80 ms peak is held 5 dB over
  it, 4 dB deadband). Menu AmNR (AM noise reduction): OFF / LOW (RX
  expander 1:2, noise point 56) / MID (default: expander 1:3, noise point
  64, 300 Hz high-pass + 3 kHz low-pass) / HIGH (expander 1:4, noise point
  72, both filters + de-emphasis); RxNR is FM-only now. AM plays with a
  fixed +6 dB audio lift over the volume (FM none); the leveller AmBst adds
  up to 20 dB for far carriers (the chip has ~16 dB of room in all). AM opens
  with a shorter chip squelch delay (first syllable).
- **Airband AM from the ebc81 airband build**
  ([ebc81/uv-k5-firmware-custom-airband](https://github.com/ebc81/uv-k5-firmware-custom-airband)):
  its servo control law (cut: one step, or a jump 8 dB short for 10 dB+,
  hold 300 ms; 8 dB deadband; restore one step per 40/80/160 ms, menu AMSpd
  FAST/MED/SLOW; a retune keeps the gain), the corrected gain-table entry 39
  (0x039F, -6 dB), the chip squelch (REG_78) shifted by the gain the servo
  takes away (antenna-referenced, no dropouts on cuts), menu AM BW
  (AUTO / 25k / 12.5k / 6.25k, default AUTO: per band - civil airband
  12.5k, mil UHF AM 25k; FM low-VHF / marine / SATCOM 25k, PMR / ham 12.5k,
  set by the list scanner and a typed airband
  frequency), AM squelch open/close delay 2/2, and
  airband defaults (a typed 108-137 MHz frequency selects AM + 8.33 kHz).
  Ours on top: the gain jumps back up when the level is 20 dB+ under the
  target (carrier gone).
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
cmake --preset K5V3 -B build/K5V3 -DVERSION_STRING_1="$VER" -DVERSION_STRING_2="$VER"
cmake --build build/K5V3 -j
```

Output: `build/S1K/firmware.bin` and `build/K5V3/firmware.bin` (the CI
publishes them as `UV-K1-Firmware-<VERSION>.bin` and
`UV-K5V3-Firmware-<VERSION>.bin`). Reset defaults: Sql 3, AmMode K5, AmNR
MID, AmBst ON, AMTarg -89, AM BW AUTO. `compile-with-docker.sh` builds the same in
the Docker image from `Dockerfile`; `flash.py` / `Load_USB.sh` flash a `.bin`
over the serial bootloader (port in `.env`).

See `.DOWNLOAD_HERE/` for the matching CHIRP driver.
