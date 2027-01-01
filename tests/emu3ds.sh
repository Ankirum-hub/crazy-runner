#!/bin/bash
# emu3ds.ps1 on a Mac: runs the 3DS self-test build in Azahar and turns the dumped screens into build/3ds_*.png.
# Usage: tests/emu3ds.sh [1 the bot drives | 2 the garage | 3 the wardrobe | 4 every place | 5 the title | 6 wrenches | 7 every car | 8 menus | 9 a wrench is bought]
set -o pipefail
cd "$(dirname "$0")/.." || exit 1
T="${CR_TOOLS:-$(cd .. && pwd)/outils}"; test=${1:-1}; root=$PWD; n=src/platform/n3ds
az="${AZAHAR:-$T/Azahar.app/Contents/MacOS/azahar}"; user="$HOME/Library/Application Support/Azahar"; out="$user/sdmc/3ds/CrazyRunner"
export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"; export DEVKITARM="${DEVKITARM:-$DEVKITPRO/devkitARM}" PATH="$DEVKITPRO/tools/bin:$T/mamba/envs/dev/bin:$PATH"
fail() { echo "FAILED: $*"; exit 1; }
rm -f $n/selftest.3dsx $n/selftest.elf # never test an older program
# the pictures are the slow part and the same in every build: take those of the game itself when they are up to date
b=$n/build_selftest$test; mkdir -p "$b"
for f in $n/build/*.t3x; do
    p=$(basename "$f" .t3x)
    [ "$f" -nt "src/gen/$p.png" ] && [ ! "$b/$p.t3x" -nt "src/gen/$p.png" ] && cp $n/build/$p.t3x $n/build/$p.h "$b/"; cp $n/build/${p}_picture.d "$b/" 2>/dev/null
done
make -C $n -j3 TARGET=selftest BUILD=build_selftest$test SELFTEST=$test > build/selftest.log 2>&1 || { tail -20 build/selftest.log; fail "the 3DS build"; }
grep -i 'warning' build/selftest.log
rm -f "$out"/boot.txt "$out"/stats.txt "$out"/*.raw "$user/log/azahar_log.txt"
# Through "open": started directly, Azahar stops on a warning. What works on an Intel Mac, in its settings: use_hw_shader=false (MoltenVK
# crashes otherwise), frame_limit=0 (the limiter falls asleep) and output_type=1, no sound (opening the sound output can hang).
list() { ps -Ao pid,command | grep -F "$az $root/$n/selftest.3dsx" | grep -v grep | awk '{ print $1 }' | sort; }
before=$(list); open -n -a "${az%/Contents/MacOS/*}" --args "$root/$n/selftest.3dsx"; sleep 3
pid=$(comm -13 <(echo "$before") <(list) | head -1); [ -n "$pid" ] || fail "Azahar did not start"
i=0; while [ $i -lt "${WAIT:-300}" ] && [ ! -s "$out/stats.txt" ] && kill -0 $pid 2>/dev/null; do sleep 1; i=$((i + 1)); done
sleep 2; kill $pid 2>/dev/null; sleep 1; kill -9 $pid 2>/dev/null
[ -s "$out/stats.txt" ] || { tail -5 "$out/boot.txt" "$user/log/azahar_log.txt"; fail "no result after $i s"; }
cat "$out/stats.txt"
# the emulator forgives accesses to memory that does not exist; the real console stops
bad=$(grep -c UnmappedAccess "$user/log/azahar_log.txt")
[ "$bad" = 0 ] || { grep -m5 UnmappedAccess "$user/log/azahar_log.txt"; fail "$bad accesses to missing memory, this would crash a real console"; }
echo "no access to missing memory"
python - "$out" build <<'P'
import glob, os, sys
from PIL import Image
for f in sorted(glob.glob(os.path.join(sys.argv[1], "*.raw"))):
    d, name = open(f, "rb").read(), os.path.basename(f)[:-4]
    if name == "sound" or len(d) not in (400 * 720, 320 * 720): continue
    w = len(d) // 720
    Image.frombytes("RGB", (240, w), d, "raw", "BGR").transpose(Image.Transpose.ROTATE_90).save(os.path.join(sys.argv[2], "3ds_%s.png" % name))
    print("build/3ds_%s.png" % name)
P
