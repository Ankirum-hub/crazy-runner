#!/bin/bash
# The rules of the game on a Linux machine, the long runs of the bot shared between the processors. Usage: tests/test_core.sh
cd "$(dirname "$0")/.." || exit 1
mkdir -p build
gcc -std=c11 -O2 -Wall -Wextra tests/test_core.c src/core/{game,road,exits,bot,cars,garage,menu,outfits,places}.c -o build/test_core -lm || exit 1
n=$(nproc); bad=0
for k in $(seq 0 $((n - 1))); do ./build/test_core "$k" "$n" > "build/test_core_$k.log" & pids[k]=$!; done
for k in $(seq 0 $((n - 1))); do wait "${pids[k]}" || bad=1; cat "build/test_core_$k.log"; done
exit $bad
