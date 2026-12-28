#!/bin/sh
# TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

cd "$(dirname "$0")"
x86_64-w64-mingw32-gcc -Ieos -O2 -s -shared -o XINPUT1_3.dll twdmp.c xinput.def -lws2_32 -lshell32 -luser32 -ladvapi32 -lole32 -lwinmm -lgdi32 -lwinhttp
