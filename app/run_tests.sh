#!/bin/sh
# Copyright (c) 2026 Conte Audio Lab
# Build the host tools without Korg data (synthetic waves, no factory bank) and run the tests; then again with the
# user's ROMs when DW8000_DATA points at the material folder. First, the FM-1's freestanding compile (check_device.sh),
# then the page's tables (tests/params.mjs), Wi-Fi frames (tests/wifi.mjs), Link tab (tests/linktab.mjs) and tape banks.
set -e
cd "$(dirname "$0")"
run() {
    ./build/test_engine
    ./build/test_beam
    ./build/test_arp
    ./build/test_seq
    ./build/test_chord
    ./build/test_extras
    ./build/test_link
    mkdir -p build/test-out
    ./build/sim tests/basic.txt build/test-out
    ./build/sim tests/sysex.txt build/test-out
    ./build/sim tests/tell.txt build/test-out
    ./build/sim tests/arp.txt build/test-out
    ./build/sim tests/seq.txt build/test-out
    ./build/sim tests/chord.txt build/test-out
    node tests/extras.mjs build/test-out
    node tests/rom_frames.mjs build/test-out
    ./build/sim tests/romload.txt build/test-out
}
tests/check_device.sh
(cd tools && python3 -m unittest -q test_tape_bank)
node tests/params.mjs
node tests/wifi.mjs
node tests/linktab.mjs
node tests/tape.mjs ${DW8000_DATA:+"$DW8000_DATA"}
DW8000_DATA= ./build_host.sh
run
./build/sim tests/presets.txt build/test-out
./build/sim tests/banks.txt build/test-out
if [ -n "$DW8000_DATA" ]; then
    ./build_host.sh
    run
    R="$DW8000_DATA/roms/raw"
    node tests/rom_frames.mjs build/test-out "$R/Korg-DW8000-V0713.bin" "$R/HN613256P-T70.bin" "$R/HN613256P-T71.bin" \
        "$R/HN613256P-CB4.bin" "$R/HN613256P-CB5.bin"
    ./build/sim tests/romload_real.txt build/test-out
fi
