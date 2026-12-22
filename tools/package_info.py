#!/usr/bin/env python3
"""Parse build outputs to prove they are well-formed packages:
- CIA: header size + cert/ticket/TMD/meta/content offsets, NCCH magic
- 3DSX: magic + header fields
- ELF: magic
Usage: python3 tools/package_info.py [build-dir]"""
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build")
fail = 0

def align64(n):
    return (n + 63) & ~63

for name in sorted(os.listdir(BUILD)):
    path = os.path.join(BUILD, name)
    data = open(path, "rb").read()
    if name.endswith(".cia"):
        # CIA header: size,type,version,cert,ticket,tmd,meta,content(u64)
        hdr = struct.unpack("<I", data[0:4])[0]
        cert, ticket, tmd, meta = struct.unpack("<IIII", data[8:24])
        content = struct.unpack("<Q", data[24:32])[0]
        off = align64(hdr)
        parts = []
        for label, size in [("cert", cert), ("ticket", ticket),
                            ("tmd", tmd), ("meta", meta),
                            ("content", content)]:
            parts.append(f"{label}@{off}+{size}")
            off = align64(off + size) if label != "content" else off + size
        ncch = data.find(b"NCCH")
        ok = hdr == 0x2020 and ncch > 0 and off == len(data)  # content is encrypted NCCH
        print(f"{'ok ' if ok else 'BAD'} {name}: {len(data)} bytes, "
              f"header={hdr:#x}, {' '.join(parts)}, NCCH@{ncch}")
        fail += 0 if ok else 1
    elif name.endswith(".3dsx"):
        magic, hdr_size, reloc = struct.unpack("<IHH", data[:8])
        ok = magic == 0x58534433  # '3DSX'
        print(f"{'ok ' if ok else 'BAD'} {name}: {len(data)} bytes, "
              f"magic={'3DSX' if ok else hex(magic)}, header={hdr_size}, reloc={reloc}")
        fail += 0 if ok else 1
    elif name.endswith(".elf"):
        ok = data[:4] == b"\x7fELF"
        print(f"{'ok ' if ok else 'BAD'} {name}: {len(data)} bytes, ELF={ok}")
        fail += 0 if ok else 1
    elif name.endswith(".smdh"):
        ok = data[:4] == b"SMDH"
        print(f"{'ok ' if ok else 'BAD'} {name}: {len(data)} bytes, SMDH={ok}")
        fail += 0 if ok else 1
sys.exit(1 if fail else 0)
