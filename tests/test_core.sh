#!/bin/bash
# The rules of the game and the way through the traffic (test_ways.c) on a Linux machine, shared between the processors.
# CR_FLAGS=-DCR_LANES=3: on the road of three lanes, the trial of the version for testing
cd "$(dirname "$0")/.." || exit 1
mkdir -p build
gcc $CR_FLAGS -std=c11 -O2 -Wall -Wextra tests/test_core.c src/core/{game,road,exits,bot,cars,garage,menu,outfits,places,travel,daily,career}.c -o build/test_core -lm || exit 1
gcc $CR_FLAGS -std=c11 -O2 -Wall -Wextra tests/test_daily.c src/core/{game,road,exits,bot,cars,garage,menu,outfits,places,travel,daily,career}.c -o build/test_daily -lm && ./build/test_daily || exit 1
gcc $CR_FLAGS -std=c11 -O2 -Wall -Wextra tests/test_career.c src/core/{game,road,exits,bot,cars,garage,menu,outfits,places,travel,daily,career}.c -o build/test_career -lm && ./build/test_career || exit 1
gcc $CR_FLAGS -std=gnu11 -O2 -Wall -Wextra tests/test_streak.c src/core/{game,road,exits,bot,cars,places,travel}.c -o build/test_streak -lm && ./build/test_streak || exit 1
gcc $CR_FLAGS -std=c11 -O2 -Wall -Wextra tests/test_sky.c src/core/{places,road}.c -o build/test_sky -lm && ./build/test_sky || exit 1
gcc $CR_FLAGS -std=gnu11 -O2 -Wall -Wextra tests/test_shows.c src/core/{game,road,exits,bot,cars,garage,menu,outfits,places,travel,daily,career}.c -o build/test_shows -lm && ./build/test_shows || exit 1
gcc $CR_FLAGS -std=gnu11 -O2 -Wall -Wextra tests/test_ways.c src/core/{game,road,exits,bot,cars,places,travel}.c -o build/test_ways -lm || exit 1
gcc $CR_FLAGS -std=c11 -O2 -Wall -Wextra tests/test_travel.c src/core/{game,road,exits,bot,cars,garage,menu,outfits,places,travel,daily,career}.c -o build/test_travel -lm && ./build/test_travel || exit 1
gcc $CR_FLAGS -std=gnu11 -O2 -Wall -Wextra tests/test_passages.c src/gen/meshes.c src/core/{game,road,exits,bot,cars,garage,menu,outfits,places,travel,daily,career}.c -o build/test_passages -lm && ./build/test_passages || exit 1
gcc $CR_FLAGS -std=gnu11 -O2 -Wall -Wextra tests/test_rest.c src/core/{game,road,exits,bot,cars,places,travel}.c -o build/test_rest -lm && ./build/test_rest || exit 1
n=$(nproc); bad=0
{ tests/test_works.sh && tests/test_street.sh; } > build/test_works.log 2>&1 & w=$!
run() { ./build/test_core "$1" "$n"; a=$?; ./build/test_ways "$1" "$n" && return $a; }
for k in $(seq 0 $((n - 1))); do run "$k" > "build/test_core_$k.log" & pids[k]=$!; done
for k in $(seq 0 $((n - 1))); do wait "${pids[k]}" || bad=1; cat "build/test_core_$k.log"; done
wait $w || bad=1; cat build/test_works.log
exit $bad
