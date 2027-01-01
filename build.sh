#!/bin/bash
# Builds Crazy Runner on a Mac; build.ps1 does the same on Windows. Usage: ./build.sh [win|3ds|release|dev|test|models|all] (dev: after 3ds or release)
# Tools: in $CR_TOOLS (default: ../outils), and devkitPro in /opt/devkitpro.
set -eo pipefail
cd "$(dirname "$0")"
WHAT="${1:-all}"
T="${CR_TOOLS:-$(cd .. && pwd)/outils}"
export PATH="$T/bin:$T/mamba/envs/dev/bin:$PATH"
HOSTCC="${HOSTCC:-zig cc}"
WINCC="${WINCC:-$T/llvm-mingw/bin/x86_64-w64-mingw32-gcc}"
BLENDER="${BLENDER:-$T/Blender.app/Contents/MacOS/Blender}"
MAKEROM="${MAKEROM:-$T/bin/makerom}"
BANNERTOOL="${BANNERTOOL:-$T/bin/bannertool}"
CORE="src/core/game.c src/core/road.c src/core/exits.c src/core/bot.c src/core/cars.c src/core/garage.c src/core/menu.c src/core/outfits.c src/core/places.c src/core/travel.c src/core/daily.c src/core/career.c"
N=src/platform/n3ds
mkdir -p build
fail() { echo "FAILED: $*" >&2; exit 1; }
is() { local w; for w in "$@"; do [ "$WHAT" = "$w" ] && return 0; done; return 1; }

if is models; then "$BLENDER" --background --factory-startup --python-exit-code 1 --python tools/build_models.py; fi

if is test all; then
    # the real 3DS freezes when a shader output is written in part or more than once; the emulator does not
    for f in $N/*.v.pica; do
        sed 's/;.*//; s/^[[:space:]]*//; s/[[:space:]]*$//' "$f" > build/shader.txt
        for o in $(awk '$1 == ".out" { print $2 }' build/shader.txt); do
            w=$(grep -E "^[A-Za-z0-9_]+[[:space:]]+$o([^A-Za-z0-9_]|$)" build/shader.txt || true)
            if [ "$(printf '%s' "$w" | grep -c .)" != 1 ] || printf '%s' "$w" | grep -qE "^[A-Za-z0-9_]+[[:space:]]+$o\."; then
                fail "$(basename "$f"): shader output $o must be written whole, exactly once"
            fi
        done
    done
    echo "shader outputs OK"
    # C3D_TexBind reads the texture before using it: NULL stops the real console, the emulator does not mind
    if grep -nE '^[^*]*C3D_TexBind\(.*NULL' $N/*.c; then fail "C3D_TexBind must never get NULL"; fi
    G="$HOSTCC -std=gnu11 -O2 -Wall"; DEC="src/core/engine.c src/core/song.c src/core/voice.c build/decoders.o"
    # builds two by two: the machine has two real cores
    $G -c src/core/decoders.c -o build/decoders.o & a=$!
    $HOSTCC -std=c11 -O2 -Wall -Wextra tests/test_core.c $CORE -o build/test_core -lm & b=$!
    wait $a || fail "decoder build"; wait $b || fail "test build"
    $G -Wextra tests/test_ways.c src/core/game.c src/core/road.c src/core/exits.c src/core/bot.c src/core/cars.c src/core/places.c src/core/travel.c -o build/test_ways -lm & a=$!
    $G -Wextra tests/test_works.c ${CORE#src/core/game.c} -o build/test_works -lm & b=$! # it includes game.c itself
    $G -Wextra tests/test_street.c ${CORE#src/core/game.c} -o build/test_street -lm || fail "street test build"
    wait $a || fail "ways test build"; wait $b || fail "works test build"
    $G -Wextra tests/test_room.c src/core/view.c src/gen/meshes.c $CORE -o build/test_room -lm || fail "room test build"
    $G -Wextra tests/test_audio.c src/core/audio.c $DEC $CORE -o build/test_audio -lm & a=$!
    $G -Wextra tests/test_songs.c build/decoders.o -o build/test_songs -lm & b=$!
    wait $a || fail "audio test build"; wait $b || fail "song test build"
    $G -Wextra tests/test_voice.c src/core/audio.c $DEC $CORE -o build/test_voice -lm & a=$!
    $G -Wextra tests/test_react.c src/core/audio.c $DEC $CORE -o build/test_react -lm || fail "reaction test build"
    $G -Wextra tests/test_daily.c $CORE -o build/test_daily -lm || fail "daily test build"
    $G -Wextra tests/test_travel.c $CORE -o build/test_travel -lm || fail "travel test build"
    $G -Wextra tests/test_passages.c src/gen/meshes.c $CORE -o build/test_passages -lm || fail "passages test build"
    $G -Wextra tests/test_career.c $CORE -o build/test_career -lm || fail "career test build"
    $G -Wextra -DCR_DEV tests/test_dev.c $CORE -o build/test_dev -lm || fail "test of the DEV version build"
    $G -Wextra -DCR_DEV -DCR_LANES=3 tests/test_turbo.c $CORE -o build/test_turbo -lm || fail "test of the turbo launched with Y build"
    # the road of three lanes of the version for testing
    L3="$G -Wextra -DCR_LANES=3"
    $L3 tests/test_ways.c src/core/game.c src/core/road.c src/core/exits.c src/core/bot.c src/core/cars.c src/core/places.c src/core/travel.c -o build/test_ways3 -lm || fail "three lanes: ways test build"
    $L3 tests/test_works.c ${CORE#src/core/game.c} -o build/test_works3 -lm || fail "three lanes: works test build"
    $L3 -DCR_TURBO_KEY tests/test_shows.c $CORE -o build/test_shows3 -lm || fail "three lanes: meetings test build"
    $G -Wextra tests/test_streak.c src/core/game.c src/core/road.c src/core/exits.c src/core/bot.c src/core/cars.c src/core/places.c src/core/travel.c -o build/test_streak -lm || fail "streak test build"
    $G -Wextra tests/test_sky.c src/core/places.c src/core/road.c -o build/test_sky -lm || fail "sky test build"
    $G -Wextra tests/test_talk.c src/core/audio.c $DEC $CORE -o build/test_talk -lm || fail "talk test build"
    $G -Wextra tests/test_engine.c src/core/engine.c src/core/cars.c -o build/test_engine -lm || fail "engine test build"
    $G -Wextra tests/test_keys.c src/platform/win32/keys.c -o build/test_keys || fail "key test build"
    $G -Wextra tests/test_music.c $DEC $CORE -o build/test_music -lm & b=$!
    wait $a || fail "voice test build"; wait $b || fail "my music test build"
    names=(); pids=(); bad=""; n=$(sysctl -n hw.ncpu 2>/dev/null || nproc)
    start() { local n=$1 log="$1_${#pids[@]}"; shift; "build/$n" "$@" > "build/$log.log" 2>&1 & names+=("$log"); pids+=($!); }
    finish() { # waits for those that run, shows what they say, notes those that fail
        local i code
        for i in "${!pids[@]}"; do
            code=0; wait "${pids[$i]}" || code=$?
            cat "build/${names[$i]}.log"; [ $code = 0 ] || bad="$bad ${names[$i]}($code)"
        done
        names=(); pids=()
    }
    start test_audio assets/romfs/radio build/audio_test.wav
    start test_songs assets/romfs/radio
    start test_voice assets/romfs/radio assets/romfs/voice build/voice_test.wav
    start test_music tests/music assets/romfs/radio
    start test_daily; start test_keys; start test_streak; start test_sky
    finish
    start test_talk assets/romfs/radio assets/romfs/voice; start test_engine; start test_dev; start test_career # not beside test_daily: both write build/garage.txt
    finish
    start test_works3; start test_shows3; start test_turbo
    finish
    for k in $(seq 0 $((n - 1))); do start test_ways3 "$k" "$n"; done; finish
    start test_react assets/romfs/radio assets/romfs/voice; start test_travel; start test_passages
    finish
    # the two long ones, shared between the processors
    for k in $(seq 0 $((n - 1))); do start test_core "$k" "$n"; done; finish
    start test_works; for k in $(seq 1 $((n - 1))); do start test_room "$((k - 1))" "$((n - 1))"; done; finish
    start test_street; for k in $(seq 0 $((n - 1))); do start test_ways "$k" "$n"; done; finish
    [ -z "$bad" ] || fail "$bad"
fi

if is win all; then
    $WINCC -std=gnu11 -O2 -Wall -Wextra -mwindows src/platform/win32/main.c src/core/view.c src/gen/meshes.c $CORE -o build/CrazyRunner.exe \
        -static -lopengl32 -lgdi32 -luser32 -lgdiplus -lshlwapi -lm
    echo "OK build/CrazyRunner.exe"
fi

# package NAME "TITLE" banner.png icon.png settings.rsf: the .cia from NAME.elf
package() {
    # never the 3D banner (-ci cia/banner.cgfx): it crashed the HOME menu of a real console on 26 December 2026
    "$BANNERTOOL" makebanner -i "$3" -a $N/cia/banner.wav -o "build/$1.bnr"
    "$BANNERTOOL" makesmdh -s "$2" -l "Endless highway runner" -p "A GAME BY ANKI" -i "$4" -f visible,allow3d,recordusage -o "build/$1.icn"
    v=$(git rev-list --count HEAD) # grows with each commit: the same number twice may leave the old icon in the HOME menu
    { [ "$v" -ge 1 ] && [ "$v" -le 1023 ]; } || fail "no version number for the .cia"
    "$MAKEROM" -f cia -o "build/$1.cia" -major $((v >> 4)) -micro $((v & 15)) -elf "$N/$1.elf" -rsf "$5" \
        -icon "build/$1.icn" -banner "build/$1.bnr" -target t -exefslogo
    echo "OK build/$1.cia (version $v)"
}
if is 3ds release dev all; then
    export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"; export DEVKITARM="${DEVKITARM:-$DEVKITPRO/devkitARM}"
    export PATH="$DEVKITPRO/tools/bin:$PATH"
    [ -d "$DEVKITARM" ] || fail "devkitARM is missing in $DEVKITARM"
fi
if is 3ds release all; then
    rm -f $N/CrazyRunner.3dsx # make does not notice new songs
    make -C $N -j3
    cp $N/CrazyRunner.3dsx build/; echo "OK build/CrazyRunner.3dsx"
    package CrazyRunner "Crazy Runner" $N/cia/banner.png $N/icon.png $N/cia/app.rsf
fi
# The version for testing: the same code with CR_DEV, and for now three lanes (a trial: CR_LANES=4 ./build.sh dev gives back the four of the game). For the console it is another game (number, name, folder on the SD card).
if is dev; then
    # the pictures take a quarter of an hour to convert: those of the game are used again, except the one with the logo
    lanes="${CR_LANES:-3}"; case "$lanes" in 3|4) ;; *) fail "CR_LANES is 3 or 4";; esac
    mkdir -p $N/build_dev
    if [ "$(cat $N/build_dev/lanes 2>/dev/null)" != "$lanes" ]; then rm -f $N/build_dev/*.o; echo "$lanes" > $N/build_dev/lanes; fi # make does not notice
    for f in $N/build/*.t3x; do
        n="$(basename "$f" .t3x)"
        if [ "$n" = intro_fx ] || [ ! -s "$f" ] || [ ! -s "$N/build/$n.h" ] || [ "$f" -ot "src/gen/$n.png" ] || [ "$f" -ot "$N/gfx/$n.t3s" ] || [ "$N/build_dev/$n.t3x" -nt "$f" ]; then continue; fi
        cp "$f" "$N/build_dev/$n.t3x"; cp "$N/build/$n.h" "$N/build_dev/$n.h"
    done
    sed -e 's/CrazyRun$/CrazyDev/' -e 's/CTR-P-CRZR$/CTR-P-CRZD/' -e 's/0xFA831$/0xFADE1/' $N/cia/app.rsf > build/dev.rsf
    [ "$(grep -cE ': (CrazyDev|CTR-P-CRZD|0xFADE1)$' build/dev.rsf)" = 3 ] || fail "the numbers of the DEV version: see app.rsf"
    rm -f src/platform/n3ds/CrazyRunnerDev.3dsx # make does not notice new songs
    make -C $N -j3 DEV=1 CR_LANES=$lanes
    cp $N/CrazyRunnerDev.3dsx build/; echo "OK build/CrazyRunnerDev.3dsx"
    package CrazyRunnerDev "Crazy Runner DEV" $N/gfx_dev/banner.png $N/gfx_dev/icon.png build/dev.rsf
fi
if is release; then mkdir -p 3ds; cp build/CrazyRunner.3dsx build/CrazyRunner.cia 3ds/; echo "OK 3ds/"; fi
