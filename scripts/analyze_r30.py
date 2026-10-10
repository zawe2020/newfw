#!/usr/bin/env python3
"""Resolve the value written to BK reg 0x30 at each FUN_08000698 call site.

Abstract-interprets r0-r7 over a window of preceding instructions so TX-enabling
writes (bits TX_DSP=1, MIC_ADC=2, PA_GAIN=3) can be told apart from RX writes.
Unknowns propagate as None; results print per site with provenance.
"""
import re
import sys

BASE = 0x08000000
BK_WRITE = 0x08000698

img = open("/home/openchamber/workspaces/rewnfw/firmware/ka52m.ouro.V.5.9.w.bin",
           "rb").read()


def rd16(a):
    o = a - BASE
    return img[o] | (img[o + 1] << 8)


def rd32(a):
    o = a - BASE
    return (img[o] | (img[o + 1] << 8) | (img[o + 2] << 16) | (img[o + 3] << 24))


def load_disasm(path):
    ins = []
    for ln in open(path).read().splitlines():
        m = re.match(r"\s*([0-9a-f]+):\s+([0-9a-f ]+)\t(\S+)\t(.*)", ln)
        if m:
            ins.append((int(m.group(1), 16), m.group(3), m.group(4).strip()))
    return ins


def imm_of(rest):
    """Parse '#imm @ ...' or '#imm' operand tail to int, else None."""
    m = re.search(r"#(-?\d+|0x[0-9a-fA-F]+)", rest)
    if not m:
        return None
    t = m.group(1)
    return int(t, 16) if t.startswith("0x") else int(t)


def reg_of(operand):
    m = re.match(r"(r\d+|sp|lr|pc)\b", operand)
    return m.group(1) if m else None


def analyze_site(ins, idx):
    regs = {}  # reg -> (value|None, provenance)
    win = ins[max(0, idx - 80):idx]
    for addr, op, rest in win:
        parts = [p.strip() for p in rest.split(",")]
        dst = reg_of(parts[0]) if parts else None
        if op == "movs" and dst and len(parts) == 2:
            v = imm_of(parts[1])
            regs[dst] = (v, f"{hex(addr)} movs #{v}" if v is not None else None)
        elif op == "mov" and dst and len(parts) == 2:
            s = reg_of(parts[1])
            regs[dst] = (regs.get(s, (None, None))[0], f"{hex(addr)} mov {s}")
        elif op == "ldr" and dst:
            m = re.search(r"\[pc, #(\d+)\]", rest)
            if m:
                pa = (addr + 4 + int(m.group(1))) & ~3
                try:
                    v = rd32(pa) & 0xFFFF
                except IndexError:
                    v = None
                regs[dst] = (v, f"{hex(addr)} pool[{hex(pa)}]={hex(v) if v is not None else None}")
            elif parts[1].startswith("[sp"):
                regs[dst] = (None, f"{hex(addr)} stack-load")
            else:
                regs[dst] = (None, f"{hex(addr)} mem-load")
        elif op in ("orrs", "ands", "bics", "eors") and dst and len(parts) == 2:
            s = reg_of(parts[1])
            sv = regs.get(s, (None, None))[0]
            dv = regs.get(dst, (None, None))[0]
            mm = re.search(r"#(0x[0-9a-fA-F]+|\d+)", parts[1])
            if mm:
                t = mm.group(1)
                mval = int(t, 16) if t.startswith("0x") else int(t)
                if dv is not None:
                    r = { "orrs": dv | mval, "ands": dv & mval,
                          "bics": dv & ~mval & 0xFFFF,
                          "eors": dv ^ mval }[op]
                    regs[dst] = (r & 0xFFFF, f"{hex(addr)} {op} #{hex(mval)}")
                else:
                    regs[dst] = (None, f"{hex(addr)} {op} #{hex(mval)} on unknown")
            elif sv is not None and dv is not None:
                r = { "orrs": dv | sv, "ands": dv & sv,
                      "bics": dv & ~sv & 0xFFFF, "eors": dv ^ sv }[op]
                regs[dst] = (r & 0xFFFF, f"{hex(addr)} {op} {s}")
            else:
                regs[dst] = (None, f"{hex(addr)} {op} {s} unknown")
        elif op == "lsls" and dst and len(parts) == 3:
            s = reg_of(parts[1]); sh = imm_of(parts[2])
            sv = regs.get(s, (None, None))[0]
            regs[dst] = ((sv << sh) & 0xFFFF if sv is not None and sh is not None
                         else None, f"{hex(addr)} lsl")
        elif dst and op in ("adds", "subs", "str", "strh", "strb"):
            if op.startswith("str"):
                continue
            regs[dst] = (None, f"{hex(addr)} {op}")
    return regs


def main():
    ins = load_disasm("/home/openchamber/workspaces/rewnfw/analysis/objdump_full.txt")
    idx = {a: i for i, (a, _, _) in enumerate(ins)}
    targets = [a for a, op, rest in ins if op == "bl" and "8000698" in rest]
    print(f"{len(targets)} BK-write call sites; reg-0x30 immediate sites:")
    for a in targets:
        regs = analyze_site(ins, idx[a])
        r0v, r0p = regs.get("r0", (None, None))
        if r0v != 0x30:
            continue
        r1v, r1p = regs.get("r1", (None, None))
        tx = ""
        if r1v is not None:
            txbits = r1v & 0xE
            tx = "TX_BITS=%s" % ("NONE" if txbits == 0 else hex(txbits))
        print(f"  site {hex(a)}: r1={hex(r1v) if r1v is not None else '?'} "
              f"{tx} via {r1p}")


if __name__ == "__main__":
    main()
