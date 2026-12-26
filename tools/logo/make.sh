#!/bin/sh
# logo.svg -> logo.png, 1024 x 512 with a transparent background, through Chrome (the letters are fonts of Windows)
cd "$(dirname "$0")" && D=$(cygpath -m "$PWD") && T=$(cygpath -m "$PWD/../../build/logo/profile")
printf '<!doctype html><style>body{margin:0}svg{display:block}</style>' > ../../build/logo/one.html && cat logo.svg >> ../../build/logo/one.html
"/c/Program Files/Google/Chrome/Application/chrome.exe" --headless=new --disable-gpu --user-data-dir="$T" --window-size=1024,512 --hide-scrollbars --default-background-color=00000000 --screenshot="$D/logo.png" "file:///$(cygpath -m "$PWD/../../build/logo/one.html")"
