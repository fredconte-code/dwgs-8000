#!/bin/sh
# Copyright (c) 2026 Conte Audio Lab
# The firmware's tests (app/run_tests.sh): engine, LEDs, simulator scripts, the ROM loader, the page's modules.
# The release builder runs this from the repository's root.
set -e
cd "$(dirname "$0")/../app"
FM1_BASE=../base sh tests/check_app.sh
exec sh run_tests.sh
