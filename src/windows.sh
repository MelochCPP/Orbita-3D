#!/bin/sh
set -eu
: "${SL_ROOT:?Point SL_ROOT to extracted Streamline 2.14.16 x64}"
mkdir -p build release/Orbita/rtx release/Orbita/licenses
res=${WINDRES:-x86_64-w64-mingw32-windres}
cxx=${CXX:-x86_64-w64-mingw32-g++}
"$res" --preprocessor="$cxx" --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED -I . src/resources.rc build/app.o
"$cxx" -std=c++17 -DUNICODE -D_UNICODE -Wall -Wno-cast-function-type -Wno-deprecated-declarations -Wno-unknown-pragmas -O2 -s -Iassets -isystem "$SL_ROOT/include" src/win.cpp build/app.o -static -municode -mwindows -ld3d11 -ldxgi -ld3dcompiler -lwinmm -luser32 -lbcrypt -lshell32 -lgdi32 -o release/Orbita/Orbita.exe
for f in sl.interposer.dll sl.dlss.dll sl.common.dll nvngx_dlss.dll; do cp "$SL_ROOT/bin/x64/$f" release/Orbita/rtx/; done
cp "$SL_ROOT/bin/x64/nvngx_dlss.license.txt" release/Orbita/licenses/
cp "$SL_ROOT/license.txt" release/Orbita/licenses/Streamline.txt
cp "$SL_ROOT/3rd-party-licenses.md" release/Orbita/licenses/
cp licenses/OFL* release/Orbita/licenses/
