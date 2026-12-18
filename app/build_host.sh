#!/bin/sh
# Copyright (c) 2026 Conte Audio Lab
# Build the host tools into build/: the simulator (sim), the renderer (render), the engine tests (test_engine) and the
# panel's tests (beam, arp, seq, chord, extras, Link's clock).
# With DW8000_DATA set to a folder of the developer's own files (README.md), the user's ROMs and factory banks are built
# in (tools/gen_data.py -> build/gen/dw_data_gen.c, never committed); without it, DWGS-8000's own ROM and no factory bank.
set -e
cd "$(dirname "$0")"
CC="${CC:-cc}"
mkdir -p build/gen
DATA=engine/dw_data_none.c
if [ -n "$DW8000_DATA" ]; then
    M="$DW8000_DATA"
    python3 tools/gen_data.py build/gen/dw_data_gen.c --os "$M/roms/raw/Korg-DW8000-V0713.bin" --waves "$M/roms/raw" \
        --bank "$M/factory-bank/bank-A.json" --bank "$M/factory-bank/bank-B.json" \
        --names "$M/factory-recordings/A" --names "$M/factory-recordings/B" >/dev/null
    DATA=build/gen/dw_data_gen.c
fi
FLAGS="-O2 -std=c99 -Wall -Wextra -Wshadow -ffp-contract=off -Iengine -Iui -Ihost"
ENGINE="engine/dw_core.c engine/dw_params.c engine/dw_synth.c engine/dw_waves.c engine/dw_tables.c engine/dw_presets.c"
UI="ui/gfx.c ui/dw_app.c ui/arp.c ui/seq.c ui/chord.c ui/extras.c ui/ui.c ui/splash.c ui/beam.c ui/romload.c"
$CC $FLAGS -o build/sim host/sim.c host/hostio.c $ENGINE $UI $DATA -lm
$CC $FLAGS -o build/render host/render.c host/hostio.c $ENGINE $DATA -lm
$CC $FLAGS -o build/test_engine tests/test_engine.c $ENGINE engine/dw_data_none.c -lm
$CC $FLAGS -o build/test_beam tests/test_beam.c ui/beam.c
$CC $FLAGS -o build/test_arp tests/test_arp.c ui/arp.c
$CC $FLAGS -o build/test_seq tests/test_seq.c ui/seq.c ui/arp.c
$CC $FLAGS -o build/test_chord tests/test_chord.c ui/chord.c
$CC $FLAGS -o build/test_extras tests/test_extras.c ui/extras.c ui/arp.c ui/seq.c ui/chord.c
$CC $FLAGS -o build/test_link tests/test_link.c ui/link_clock.c
echo "built: build/sim build/render build/test_engine build/test_beam build/test_arp build/test_seq build/test_chord" \
     "build/test_extras build/test_link ($DATA)"
