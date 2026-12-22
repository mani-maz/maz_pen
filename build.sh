#!/bin/sh
# Cross-compiles maz_pen.exe (64-bit Windows) with mingw-w64.
set -e
cd "$(dirname "$0")"
mkdir -p build
x86_64-w64-mingw32-windres res/app.rc -O coff -o build/app.res
x86_64-w64-mingw32-g++ -std=c++17 -Os -s -static -static-libgcc -static-libstdc++ -mwindows -municode -Wall -Wextra \
  -ffunction-sections -fdata-sections -Wl,--gc-sections -Isrc \
  src/engine.cpp src/gfx.cpp src/canvas.cpp src/shot.cpp src/radial.cpp src/pointer.cpp src/ui.cpp src/main.cpp build/app.res \
  -o build/maz_pen.exe -lgdiplus -lgdi32 -luser32 -lshell32 -lcomdlg32 -lshcore -lole32 -loleaut32 -luuid -ladvapi32
ls -la build/maz_pen.exe
