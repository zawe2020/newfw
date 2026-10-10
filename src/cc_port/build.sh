#!/bin/sh
# build.sh — compile + link the Close Call port, audit size/overlap.
# Usage: sh build.sh   (runs from src/cc_port/)
set -e
T=/tmp/opencode/radiofw-tools/arm-gnu-toolchain-13.3.rel1-x86_64-arm-none-eabi/bin
CFLAGS="-mcpu=cortex-m0plus -mthumb -Os -ffreestanding -nostdlib -fno-jump-tables \
  -ffunction-sections -fdata-sections -Wall -Iinclude -I."
mkdir -p build
for f in bk_port sys_port cfg_port ui_stub quickmenu close_call; do
  $T/arm-none-eabi-gcc $CFLAGS -c $f.c -o build/$f.o
done
$T/arm-none-eabi-gcc -nostdlib -T link.ld build/*.o -o build/cc_port.elf \
  -Wl,--gc-sections -Wl,-Map,build/cc_port.map
$T/arm-none-eabi-size -B build/cc_port.elf
echo "--- section sizes ---"
$T/arm-none-eabi-size -A -d build/cc_port.elf | tail -n 8
echo "--- undefined symbols (must only be vendor_* absolute addrs) ---"
$T/arm-none-eabi-nm -u build/cc_port.elf || true
echo "--- flash range used ---"
python3 - "$@" <<'EOF'
import re
sym = {}
for line in open('build/cc_port.map'):
    m = re.match(r' \.(text|rodata|data)\S*\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)', line)
    if m:
        try:
            a, s = int(m.group(1), 16), int(m.group(2), 16)
        except ValueError:
            continue
        if s:
            sym.setdefault('lo', a)
            sym['hi'] = max(sym.get('hi', 0), a + s)
if sym:
    print('flash: 0x%08x - 0x%08x (%d bytes)' % (sym['lo'], sym['hi'], sym['hi'] - sym['lo']))
    print('flash ceiling 0x08020000 overrun:', sym['hi'] - 0x08020000 if sym['hi'] > 0x08020000 else 0)
EOF
echo "--- overlap audit vs known out-of-image data refs ---"
python3 - <<'EOF'
import re
ooi = set()
try:
    for line in open('../../analysis/pool_scan.txt'):
        m = re.search(r'0x08[01][0-9a-f]+', line)
        if m:
            ooi.add(int(m.group(0), 16))
except FileNotFoundError:
    print('pool_scan.txt missing, skip')
lo, hi = 0x0801D540, 0x08020000
# linked extent from map
ext = None
for line in open('build/cc_port.map'):
    m = re.match(r' \.(text|rodata)\S*\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)', line)
    if m:
        a, s = int(m.group(1), 16), int(m.group(2), 16)
        if s:
            ext = (a, max(ext[1] if ext else 0, a + s)) if ext else (a, a + s)
if ext:
    hits = sorted(x for x in ooi if ext[0] <= x < ext[1])
    print('linked extent 0x%08x-0x%08x, known-OOI refs inside: %d' % (ext[0], ext[1], len(hits)))
    for h in hits[:20]:
        print('  0x%08x' % h)
EOF
