#!/usr/bin/env python3
"""Build res/gb2312_tbl.bin from res/cheat_gbk.bin.

The reader can no longer trust the SDRAM copy of the GBK table on every
cartridge, so the GB2312 part (rows 0xA1..0xF7, cols 0xA1..0xFE, 8178 entries)
is baked into the firmware image as a compact uint16 table.  GBK extension
characters still come from the SDRAM copy when it validates.
"""
import struct, sys

src = "res/cheat_gbk.bin"
dst = "res/gb2312_tbl.bin"

raw = open(src, "rb").read()
assert len(raw) == 126 * 190 * 2, len(raw)
big = struct.unpack("<%dH" % (126 * 190), raw)

def big_idx(c0, c1):
    return (c0 - 0x81) * 190 + c1 - 0x40 - (1 if c1 > 0x7F else 0)

out = []
for c0 in range(0xA1, 0xF8):
    for c1 in range(0xA1, 0xFF):
        out.append(big[big_idx(c0, c1)])

assert len(out) == 87 * 94
open(dst, "wb").write(struct.pack("<%dH" % len(out), *out))
print("wrote %s: %d entries, %d bytes" % (dst, len(out), len(out) * 2))
