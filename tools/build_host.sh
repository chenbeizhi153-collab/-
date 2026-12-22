#!/bin/bash
# Host preview: same engine/game sources, desktop shim (host/3ds.h),
# scripted input + PPM screenshots in shots/. Run from anywhere.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
mkdir -p shots build
python3 - <<'PYEOF'
# fail the build if UI text uses glyphs missing from font_data.c
import re,glob,sys
font=open('src/engine/font_data.c').read()
cps=set(int(x,16) for x in re.findall(r'0x([0-9A-Fa-f]{4,5})',font.split('font_bits')[0]))
missing=set()
for f in glob.glob('src/**/*.c',recursive=True):
 for lit in re.findall(r'"(?:[^"\\]|\\.)*"',open(f,encoding='utf-8').read()):
  for ch in lit:
   if ord(ch)>127 and ord(ch) not in cps: missing.add(ch)
if missing:
 print('MISSING GLYPHS (run tools/gen_font.py):',''.join(sorted(missing)));sys.exit(1)
print('font glyph check ok')
PYEOF
gcc -O2 -DHOST_PREVIEW -Ihost -Isrc -Wall \
  src/engine/fb.c src/engine/text.c src/engine/font_data.c \
  src/engine/assets.c src/engine/render.c src/engine/input.c src/engine/audio.c \
  src/game/*.c \
  host/host.c -lm -o build/host_preview
rm -f save_v3.dat
./build/host_preview | tee /tmp/xxyj_host.log
grep -q "SELFTEST TOTAL PASS" /tmp/xxyj_host.log || { echo "SELFTEST FAILED"; exit 1; }
python3 - <<'PY'
from PIL import Image
import glob
for ppm in sorted(glob.glob("shots/host_*.ppm")):
    png = ppm[:-4] + ".png"
    Image.open(ppm).save(png)
    print("png", png)
PY
