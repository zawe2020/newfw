#!/usr/bin/env python3
"""Apply in-place patches from src/patches.json onto the pristine vendor image.

Usage: apply_patches.py <pristine.bin> <patches.json> <out.bin>

Guarantees (verified, exits nonzero on violation):
  - every patch site matches its expected original bytes
  - replacement length == original length (image size unchanged)
  - vector-table region 0x08000000-0x080000BF untouched
  - code region outside patch sites byte-identical (full-diff allowlist == patch sites)
"""
import json
import sys

BASE = 0x08000000
VECTOR_END_OFF = 0xC0  # first code byte (strcmp) starts at file offset 0xC0


def main():
    pristine_path, patches_path, out_path = sys.argv[1:4]
    img = bytearray(open(pristine_path, "rb").read())
    patches = json.load(open(patches_path))
    touched = bytearray(len(img))  # 1 where a patch wrote

    for p in patches["patches"]:
        addr = int(p["addr"], 16)
        off = addr - BASE
        if "orig_hex" in p:
            orig = bytes.fromhex(p["orig_hex"])
            new = bytes.fromhex(p["new_hex"])
        else:
            orig = p["orig_ascii"].encode("latin1")
            new = p["new_ascii"].encode("latin1")
            # null-pad ascii replacement to original length
            new = new + b"\x00" * (len(orig) - len(new))
        assert len(new) == len(orig), f"length mismatch at {p['addr']}"
        assert off >= 0 and off + len(orig) <= len(img), f"out of range {p['addr']}"
        assert off >= VECTOR_END_OFF, f"patch inside vector region: {p['addr']}"
        actual = bytes(img[off:off + len(orig)])
        assert actual == orig, (
            f"orig mismatch at {p['addr']}: image has {actual!r}, want {orig!r}")
        img[off:off + len(orig)] = new
        for i in range(len(orig)):
            touched[off + i] = 1

    open(out_path, "wb").write(img)

    # full-diff audit against pristine
    pristine = open(pristine_path, "rb").read()
    out = bytes(img)
    assert len(out) == len(pristine), "size changed!"
    bad = [i for i in range(len(out))
           if out[i] != pristine[i] and not touched[i]]
    assert not bad, f"{len(bad)} unexplained diff bytes, first at {bad[:5]}"
    assert not any(touched[:VECTOR_END_OFF]), "vector region touched"
    ndiff = sum(1 for i in range(len(out)) if out[i] != pristine[i])
    print(f"OK: {len(patches['patches'])} patches, {ndiff} bytes changed, "
          f"size {len(out)}, vectors untouched -> {out_path}")


if __name__ == "__main__":
    main()
