#!/bin/bash
# Builds and runs the host preview. Needs LovyanGFX (Arduino libraries), SDL2 headers and python3 with Pillow.
# Usage: tools/build_preview.sh [output dir]   (default: tools/out)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${1:-$HERE/out}"
LGFX="${LGFX:-$HOME/Arduino/libraries/LovyanGFX/src}"
OBJ="$OUT/obj"
mkdir -p "$OBJ"

# LovyanGFX core, compiled once for the PC (no panel drivers needed, only sprites)
if [ ! -f "$OBJ/.lgfx_done" ]; then
  find "$LGFX/lgfx/v1" "$LGFX/lgfx/utility" "$LGFX/lgfx/Fonts" -maxdepth 3 \( -name '*.cpp' -o -name '*.c' \) \
    | grep -v -E 'platforms/(esp|rp2040|samd|stm32|spresense|opencv|framebuffer|arduino)' \
    | grep -v -E 'panel/Panel_.*(ST7|ILI|SSD|GC9|HX|RA8|NT3|S6|SH|GDEW|IT8|LGDW|M5|EPD|CVBS|RGB)' > "$OBJ/srcs.txt"
  while read -r f; do
    o="$OBJ/$(echo "$f" | md5sum | cut -c1-8).o"
    case "$f" in
      *.c) gcc -O2 -c "$f" -o "$o" -I"$LGFX" ;;
      *) g++ -std=c++17 -O2 -c "$f" -o "$o" -I"$LGFX" $(sdl2-config --cflags) ;;
    esac
  done < "$OBJ/srcs.txt"
  touch "$OBJ/.lgfx_done"
fi

g++ -std=c++17 -O2 -I"$LGFX" $(sdl2-config --cflags) "$HERE/preview.cpp" "$HERE/../dash_ui.cpp" "$OBJ"/*.o \
  -o "$OUT/preview" $(sdl2-config --libs) -lpthread
g++ -std=c++17 -O2 -I"$LGFX" $(sdl2-config --cflags) "$HERE/splash_preview.cpp" "$HERE/../splash.cpp" "$OBJ"/*.o \
  -o "$OUT/splash_preview" $(sdl2-config --libs) -lpthread
"$OUT/preview" "$OUT"
mkdir -p "$OUT/splash"
"$OUT/splash_preview" "$OUT/splash"
python3 - "$OUT" <<'PY'
import sys, glob, os
from PIL import Image
out = sys.argv[1]
for f in glob.glob(os.path.join(out, '*.rgb')):
    Image.frombytes('RGB', (800, 480), open(f, 'rb').read()).save(f[:-4] + '.png')
    os.remove(f)
frames = []
for f in sorted(glob.glob(os.path.join(out, 'splash', 'frame_*.rgb'))):
    frames.append(Image.frombytes('RGB', (800, 480), open(f, 'rb').read()))
    os.remove(f)
final = os.path.join(out, 'splash', 'final.rgb')
Image.frombytes('RGB', (800, 480), open(final, 'rb').read()).save(os.path.join(out, 'splash.png'))
os.remove(final)
small = [im.resize((400, 240), Image.LANCZOS) for im in frames]
small[0].save(os.path.join(out, 'splash.gif'), save_all=True, append_images=small[1:], duration=66, loop=0, optimize=True)
PY
echo "PNG files in $OUT"
