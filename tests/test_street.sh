#!/bin/bash
# Toll gates, police, horns and accidents (test_street.c) on a Linux machine. Usage: tests/test_street.sh
cd "$(dirname "$0")/.." || exit 1
mkdir -p build
gcc $CR_FLAGS -std=c11 -O2 -Wall -Wextra tests/test_street.c src/core/{road,exits,bot,cars,garage,menu,outfits,places,travel,daily,career}.c -o build/test_street -lm && ./build/test_street
