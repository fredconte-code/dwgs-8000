#!/bin/sh
# Copyright (c) 2026 Conte Audio Lab
# Compile the engine and the screens as the FM-1 build does (fm1.toml) in a freestanding
# environment without libc's headers, then check that every symbol they leave undefined is one of theirs or one of
# the three routines felucca-bsp's chip/libc.c gives (memset, memcpy, memcmp): no libm, no string routines.
set -e
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
OUT=build/devcheck
mkdir -p "$OUT"
rm -f "$OUT"/*.o
# libc's headers left out, the compiler's own (stdint.h, stddef.h) kept: clang's -nostdlibinc, else gcc's equivalent
if $CC -nostdlibinc -E -x c /dev/null >/dev/null 2>&1; then
    NOLIBC="-nostdlibinc"
else
    NOLIBC="-nostdinc -isystem $($CC -print-file-name=include)"
fi
FLAGS="-O2 -std=c99 -Wall -Wextra -Werror=implicit-function-declaration -ffreestanding $NOLIBC
       -fno-stack-protector -fno-builtin -Iengine -Iui"
for f in engine/dw_core.c engine/dw_params.c engine/dw_synth.c engine/dw_waves.c engine/dw_tables.c engine/dw_presets.c engine/dw_data_none.c ui/gfx.c ui/ui.c ui/dw_app.c ui/arp.c ui/seq.c ui/chord.c ui/extras.c ui/splash.c ui/beam.c ui/romload.c ui/link_clock.c; do
    $CC $FLAGS -c "$f" -o "$OUT/$(basename "$f" .c).o"
done
nm -g "$OUT"/*.o | awk '$2 ~ /^[TDBSCR]$/ { print $3 }' | sort -u > "$OUT/defined"
nm -u "$OUT"/*.o | awk 'NF == 1 || $1 == "U" { print $NF }' | grep -v ':$' | sort -u > "$OUT/undefined"
missing=$(comm -23 "$OUT/undefined" "$OUT/defined" | sed 's/^_//' | grep -v -x -E 'memset|memcpy|memcmp' || true)
if [ -n "$missing" ]; then
    echo "check_device: undefined on the FM-1:" $missing
    exit 1
fi
echo "check_device: engine and screens link against felucca-bsp's libc"
