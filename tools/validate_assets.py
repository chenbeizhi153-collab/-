#!/usr/bin/env python3
"""Validate every romfs/*.bin against the asset format:
u16le width, u16le height, exactly 4 + w*h*4 bytes.
Exit non-zero on any mismatch so build.sh can gate on it."""
import glob
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
bad = 0
for path in sorted(glob.glob(os.path.join(ROOT, "romfs", "*.bin"))):
    data = open(path, "rb").read()
    name = os.path.basename(path)
    if len(data) < 4:
        print(f"BAD {name}: {len(data)} bytes, no header"); bad += 1; continue
    w, h = struct.unpack("<HH", data[:4])
    expect = 4 + w * h * 4
    if not (1 <= w <= 1024 and 1 <= h <= 512) or len(data) != expect:
        print(f"BAD {name}: header {w}x{h}, size {len(data)}, expect {expect}")
        bad += 1
    else:
        print(f"ok  {name}: {w}x{h} {len(data)} bytes")
print("FAIL" if bad else "all assets valid")
sys.exit(1 if bad else 0)
