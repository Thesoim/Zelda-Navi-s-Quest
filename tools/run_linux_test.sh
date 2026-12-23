#!/bin/bash
# Desktop verification of the SAME sources that go into the APK (SDL2 from the system, headless).
#   tools/run_linux_test.sh                 -> builds, then runs the scripted smoke test and writes screenshots to /tmp/znsq_shots
# Needs: cmake g++ libsdl2-dev libsdl2-image-dev libsdl2-mixer-dev
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${BUILD:-/tmp/znsq_build}"
DATA="${DATA:-/tmp/znsq_data}"
SHOTS="${SHOTS:-/tmp/znsq_shots}"
cmake -S "$ROOT/app/src/main/cpp" -B "$BUILD" -DCMAKE_BUILD_TYPE=Debug >/dev/null
cmake --build "$BUILD" -j"$(nproc)"
mkdir -p "$DATA" "$SHOTS"
ln -sfn "$ROOT/app/src/main/assets/data" "$DATA/data"
ln -sfn "$ROOT/app/src/main/assets/port" "$DATA/port"
# script: frame:command ; commands: shot <name> | pulse <Key> | fd/fm/fu <id> <x> <y> (touch) | pad ... | bg | back | quit
SCRIPT="${ZNSQ_TEST:-150:pulse Return;300:pulse Return;905:pulse Return;1005:shot selection_screen;1010:quit}"
cd "$DATA"
ZNSQ_DATA="$DATA" ZNSQ_SHOTS="$SHOTS" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software \
ZNSQ_TEST_WINDOW="${ZNSQ_TEST_WINDOW:-1920x1080}" ZNSQ_TEST="$SCRIPT" "$BUILD/znsq_linux"
echo "screenshots in $SHOTS"
