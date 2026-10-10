# newfw — UV-K1 RADIO (RX-only, Close Call)

Clean, stock-based firmware for the Quansheng UV-K1 / UV-K5 family (Puya PY32F071).

- Base: stock receiver behaviour of the `ka52m.ouro.V.5.9.w` line — no AM-fix,
  no squelch/scan reception mods (`ENABLE_AM_FIX` off, stock squelch).
- Only added feature: the **Close Call** screen (`App/app/close_call.c`,
  ported as-is; its `ENABLE_AM_FIX` code paths compile out).
- **TX disabled**: `ENABLE_RX_ONLY` is forced on — PTT opens Close Call
  instead of transmitting.
- No OURO/KA52 branding. Boot screen shows only **UV-K1 RADIO**.
- Version stamp: **V.5.9.w**, image `ka52m.ouro.V.5.9.w.bin` (S1K preset).

## Build (S1K)

With the ARM toolchain on `PATH` (no Docker needed):

```bash
export PATH=/tmp/opencode/radiofw-tools/arm-gnu-toolchain-13.3.rel1-x86_64-arm-none-eabi/bin:/tmp/opencode/radiofw-tools/cmake-3.28.3-linux-x86_64/bin:/tmp/opencode/radiofw-tools/ninja-bin:$PATH
cmake --preset S1K \
  -DTARGET=ka52m.ouro.V.5.9.w \
  -DVERSION_STRING_1=V.5.9.w -DVERSION_STRING_2=V.5.9.w \
  -DAUTHOR_STRING_1=UV-K1 -DAUTHOR_STRING_2=UV-K1 \
  -DAUTHOR_STRING="UV-K1+UV-K1" -DEDITION_STRING=RADIO
cmake --build --preset S1K -j
arm-none-eabi-size ./build/S1K/ka52m.ouro.V.5.9.w.elf
```

Output: `build/S1K/ka52m.ouro.V.5.9.w.bin`.

See `.DOWNLOAD_HERE/` for the matching CHIRP driver scripts.
