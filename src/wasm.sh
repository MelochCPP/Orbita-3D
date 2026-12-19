#!/bin/sh
set -eu
mkdir -p build
CLANG=${CLANG:-clang++}
"$CLANG" -std=c++17 -Wall -O3 -ffreestanding -fno-exceptions -fno-rtti -nostdlib --target=wasm32 -Iassets src/web.cpp -Wl,--no-entry,--export=__wasm_call_ctors,--export=init,--export=frame,--export=verts,--export=mouse,--export=part,--export=act,--export=get,--export=fullscreen,--allow-undefined,--strip-all -o build/game.wasm
python3 src/pack_web.py
