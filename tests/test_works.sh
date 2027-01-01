#!/bin/bash
# Road works (test_works.c) on a Linux machine. Usage: tests/test_works.sh
cd "$(dirname "$0")/.." || exit 1
mkdir -p build
gcc $CR_FLAGS -std=c11 -O2 -Wall -Wextra tests/test_works.c src/core/{road,exits,bot,cars,garage,menu,outfits,places,travel,daily,career}.c -o build/test_works -lm && ./build/test_works
