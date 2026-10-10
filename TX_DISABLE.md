# TX disable — static analysis record

RX-only enforcement is done **without new code**: 7 BK literal-pool halfwords
had their TX-path bits cleared in place (little-endian hex in `src/patches.json`).

## Register semantics (BK4819/29 reg `0x30`, confirmed against Sonic `App/driver/bk4829.c`)

| Bit | Name | Role |
|---|---|---|
| 0 | RX_DSP | RX datapath |
| 1 | TX_DSP | TX datapath |
| 2 | MIC_ADC | TX mic ADC |
| 3 | PA_GAIN | TX PA |
| 9/8/4/15/14 | AF_DAC/DISC/PLL_VCO/VCO_CALIB/… | shared, kept |

Sonic reference states: RX = `0xBFF1` (bk4829.c:793) / RX composite (984–990);
`0xC1FE` = TX-link state (`BK4819_TxOn_Beep` :1032, roger TX tail :1571,
tone tail :956); `0x0302` = `BK4819_Enable_AfDac_DiscMode_TxDsp` (RX-mute
transient during PLL programming, RX composite `0xBFF1` follows at pool
`0x0800D784`).

## Patched pools (each has exactly one referencing site — no sharing)

| Pool | Was | Now | Site | Function |
|---|---|---|---|---|
| `0x0800D230` | `C1FE` | `C1F0` | `0x0800D214` | `FUN_0800d198` (TX programmer) |
| `0x0800F7AC` | `C1FE` | `C1F0` | `0x0800F6DC` | `FUN_0800f60c` |
| `0x08011204` | `C1FE` | `C1F0` | `0x080111E0` | `FUN_08011198` |
| `0x0800D224` | `C3FA` | `C3F0` | `0x0800D1C6` | `FUN_0800d198` |
| `0x0800F7C4` | `C3FA` | `C3F0` | `0x0800F76C` | `FUN_0800f60c` |
| `0x080111F8` | `C3FA` | `C3F0` | `0x080111B4` | `FUN_08011198` |
| `0x0800D774` | `0302` | `0300` | `0x0800D664` | `FUN_0800d5bc` (mode setter transient) |

Cleared bits: TX_DSP(1), MIC_ADC(2), PA_GAIN(3). Kept: AF_DAC, DISC, PLL_VCO,
VCO_CALIB and all other bits — the transient stays muted, final RX state
(`0xBFF1`) untouched.

## Why read-back sites are safe

`FUN_08004458`, main-loop `0x080197D0`, `FUN_080026c4`, `FUN_08005d30`,
`FUN_08006f04` rewrite values derived from live BK reads / RAM mirrors —
they can only echo chip state, never originate TX. With all constant TX
sources masked, the chip cannot enter TX, so echoes stay RX.
(`FUN_08004458` writes back `flag&0x10` = bit4 PLL_VCO only — benign.)

## Residual risk (no hardware to test)

PA power switching, if any, outside reg `0x30` was not found in the 27
`0x30`-write sites. Carrier-leakage cannot be excluded without RF measurement.
Status: **best-effort static TX kill, NOT RF-verified.**
