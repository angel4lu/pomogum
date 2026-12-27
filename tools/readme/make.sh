#!/bin/bash
# Makes every picture of the README again, in docs/images/readme/. Run it after the look of the app changed.
#   tools/readme/make.sh [APP]      APP is the built program, by default build/pomogum
# It needs python3 with Pillow and numpy, and GNOME (the app is recorded in a separate, invisible session).
# It takes about a minute.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
APP=$(realpath "${1:-$ROOT/build/pomogum}")
WORK=$ROOT/build/readme
mkdir -p "$WORK/sprites"

# 1. the bunny alone, drawn by the app's own code
g++ -std=c++20 -fPIC -I"$ROOT/src/art" $(pkg-config --cflags Qt6Gui) "$HERE/sprites.cpp" "$ROOT/src/art/BunnyArt.cpp" \
    -o "$WORK/sprites-tool" $(pkg-config --libs Qt6Gui)
QT_QPA_PLATFORM=offscreen "$WORK/sprites-tool" "$WORK/sprites"

# 2. one session of the real app, in light and in dark at the same time
for LOOK in light dark; do
    BUNNY_TIMEOUT=50 bash "$ROOT/tests/desktop/gnome-session.sh" 1 bash "$HERE/record.sh" "$APP" "$LOOK" "$WORK/recording-$LOOK" 2>/dev/null &
done
wait

# 3. the pictures
python3 "$HERE/pictures.py" "$WORK" "$ROOT/docs/images/readme"
