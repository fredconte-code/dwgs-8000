#!/bin/sh
# Copyright (c) 2026 Conte Audio Lab
# Syntax-check app.c against fm1-base's headers (FM1_BASE: its checkout) without its build: the unity build's scope
# comes from tests/fm1_unity_shim.h. The real build is fm1-base's tools/build.py (README.md).
set -e
cd "$(dirname "$0")/.."
[ -z "$FM1_BASE" ] && [ -d ../base/include ] && FM1_BASE=../base   # the dwgs-8000 repository's submodule
: "${FM1_BASE:?set FM1_BASE to an fm1-base checkout}"
for def in "-DPLAT_HOST"; do   # (the device variant needs the toolchain: section names are ELF)
    cc -std=c99 -Wall -Wextra -fsyntax-only $def -I. -Iengine -Iui -I"$FM1_BASE/include" -I"$FM1_BASE/lib" \
        -include tests/fm1_unity_shim.h app.c
done
echo "app.c: syntax OK against $FM1_BASE"
