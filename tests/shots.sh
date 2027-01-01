#!/bin/bash
# Pictures of the game on a Linux machine without a graphics card (see shot_soft.c), into build/.
# Usage: tests/shots.sh "name steps seed place hour [segment]" ...     PYTHON: one with pillow; CR_FLAGS=-DCR_DEV: the version for testing
cd "$(dirname "$0")/.." || exit 1
PY="${PYTHON:-python3}"
mkdir -p build/tex
"$PY" - <<'P'
import glob, os, struct
from PIL import Image
for f in glob.glob("src/gen/*.png") + ["src/platform/n3ds/gfx_dev/intro_fx.png"]:
    o = "build/tex/" + os.path.basename(f)[:-4] + ("_dev" if "gfx_dev" in f else "") + ".raw"
    if not os.path.exists(o) or os.path.getmtime(o) < os.path.getmtime(f):
        im = Image.open(f).convert("RGBA")
        open(o, "wb").write(struct.pack("<ii", *im.size) + im.tobytes())
P
FILES="$(sed -n 's/^#define PLACE_PNG(X) //p' src/platform/win32/main.c | tr -d ' ' | sed 's/X(\([a-z]*\))/"\1",/g; s/^\("[a-z]*",\)\{8\}//')"
core="src/core/game.c src/core/road.c src/core/exits.c src/core/bot.c src/core/cars.c src/core/garage.c src/core/menu.c src/core/outfits.c src/core/places.c src/core/travel.c src/core/daily.c src/core/career.c"
make -s -f - build/meshes.o <<'M' || exit 1
build/meshes.o: src/gen/meshes.c src/gen/meshes.h
	gcc -O1 -c src/gen/meshes.c -o build/meshes.o
M
gcc $CR_FLAGS -std=gnu11 -O2 -ffast-math -fopenmp -Wall -Wextra "-DPLACE_FILES=$FILES" tests/shot_soft.c src/core/view.c build/meshes.o $core -o build/shot_soft -lm || exit 1
printf '%s\n' "$@" | xargs -P 4 -I{} bash -c 'set -- {}; OMP_NUM_THREADS=1 ./build/shot_soft build/$1.ppm $2 $3 "$4 $5" $6 && "'"$PY"'" -c "import sys; from PIL import Image; Image.open(sys.argv[1]).save(sys.argv[2])" build/$1.ppm build/$1.png; rm -f build/$1.ppm'
