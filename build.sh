#!/bin/bash
# 《小小英杰》v2 build: compile -> link -> SMDH -> .3dsx -> .cia
# Toolchain is the proven one from ~/workspace/.build3ds
# (override with XXYJ_TOOLCHAIN). This script never touches the
# old ~/workspace/3ds-game project.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
B="${XXYJ_TOOLCHAIN:-$HOME/workspace/.build3ds}"
export PATH="$B/armtc/root/usr/bin:$PATH"
ARCH="-march=armv6k -mtune=mpcore -mfpu=vfp -mfloat-abi=softfp -mtp=soft"

for tool in "$B/armtc/root/usr/bin/arm-none-eabi-gcc" "$B/smdhtool" \
            "$B/3dsxtool" "$B/makerom" "$B/citro/lib/libcitro2d.a" \
            "$B/devkitpro/libctru/lib/libctru.a"; do
  [ -e "$tool" ] || { echo "missing toolchain piece: $tool" >&2; exit 1; }
done

python3 "$ROOT/tools/validate_assets.py" >/dev/null
mkdir -p "$ROOT/build"

# Rebuild libctru softfp only if the proven marker is absent
# (same recipe as the old project; normally a no-op).
if [ ! -f "$B/devkitpro/libctru/lib/.softfp" ]; then
  echo "rebuilding libctru (softfp)..."
  ( cd "$B/libctru/libctru"; rm -rf "$B/ctru-obj"; mkdir -p "$B/ctru-obj"
    CFLAGS="-O2 $ARCH -mword-relocations -ffunction-sections -fdata-sections -Iinclude -I$B/extra -I$B/dkp-newlib/newlib/libc/include -D__3DS__ -DNDEBUG=1 -Wno-incompatible-pointer-types -Wno-implicit-function-declaration -Wno-int-conversion"
    for f in $(find source -name "*.c"); do o="$B/ctru-obj/$(echo "$f"|tr / _).o"; arm-none-eabi-gcc $CFLAGS -c "$f" -o "$o"; done
    for f in $(find source -name "*.s"); do o="$B/ctru-obj/$(echo "$f"|tr / _).o"; arm-none-eabi-gcc $CFLAGS -x assembler-with-cpp -c "$f" -o "$o"; done
    arm-none-eabi-ar rcs "$B/devkitpro/libctru/lib/libctru.a" "$B"/ctru-obj/*.o
    touch "$B/devkitpro/libctru/lib/.softfp" )
fi

CFLAGS="-O2 $ARCH -mword-relocations -ffunction-sections -fdata-sections \
 -I$ROOT/src -I$B/devkitpro/libctru/include -I$B/citro/include -I$B/extra \
 -I$B/dkp-newlib/newlib/libc/include -D__3DS__ \
 -Wno-incompatible-pointer-types -Wno-implicit-function-declaration \
 -Wno-int-conversion -Wall"

OBJS=""
for src in "$ROOT"/src/engine/*.c "$ROOT"/src/game/*.c; do
  obj="$ROOT/build/$(basename "$(dirname "$src")")_$(basename "$src" .c).o"
  arm-none-eabi-gcc $CFLAGS -c "$src" -o "$obj"
  OBJS="$OBJS $obj"
done
arm-none-eabi-gcc $CFLAGS -c "$ROOT/platform/3ds/crt0.s" -o "$ROOT/build/crt0.o"

arm-none-eabi-gcc -nostdlib $ARCH -T "$ROOT/platform/3ds/3ds.ld" \
  "$ROOT/build/crt0.o" $OBJS \
  -L"$B/devkitpro/libctru/lib" -L"$B/citro/lib" \
  -Wl,--start-group -lcitro2d -lcitro3d -lctru \
  "$B/newliblib/usr/lib/arm-none-eabi/newlib/arm/v5te/softfp/libm.a" \
  "$B/newliblib/usr/lib/arm-none-eabi/newlib/arm/v5te/softfp/libc.a" \
  -lgcc -Wl,--end-group -o "$ROOT/build/game.elf"

"$B/smdhtool" --create "小小英杰" "v3 回合制 · 三城六副本" "呆嚼布" \
  "$ROOT/icon.png" "$ROOT/build/game.smdh"
"$B/3dsxtool" "$ROOT/build/game.elf" "$ROOT/build/小小英杰-v3.3dsx" \
  --smdh="$ROOT/build/game.smdh" --romfs="$ROOT/romfs"
# makerom resolves game.rsf RomFs RootPath ./romfs from the cwd.
( cd "$ROOT" && "$B/makerom" -f cia -o "build/小小英杰-v3.cia" \
    -rsf game.rsf -elf build/game.elf -icon build/game.smdh )

python3 "$ROOT/tools/package_info.py" "$ROOT/build"
ls -lh "$ROOT/build/game.elf" "$ROOT/build/game.smdh" \
       "$ROOT/build/小小英杰-v3.3dsx" "$ROOT/build/小小英杰-v3.cia"
