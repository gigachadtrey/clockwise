#!/bin/sh
# Builds the web version (WebAssembly) -> web-out/clockwise.js + clockwise.wasm (+ demo.html).
# Needs Emscripten (https://emscripten.org). In a shell where it is active (source emsdk_env.sh), run:  sh web/build-web.sh
set -e
cd "$(dirname "$0")/.."
command -v emcc >/dev/null 2>&1 || { echo "emcc not found: activate Emscripten first (source emsdk_env.sh)"; exit 1; }
mkdir -p web-out
emcc -O2 -Isrc web/main_web.c src/frames_data.c src/art_blobs.c src/puff.c -lm -o web-out/clockwise.js \
  --no-entry -sMODULARIZE=1 -sEXPORT_NAME=createClockwise -sENVIRONMENT=web \
  -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=201326592 -sMAXIMUM_MEMORY=2147483648 -sSTACK_SIZE=2097152 \
  -sEXPORTED_FUNCTIONS=_malloc,_free,_cw_boot,_cw_frame,_cw_resize,_cw_pointer,_cw_hit,_cw_down,_cw_context,_cw_menu_cmd,_cw_custom_image,_cw_do,_cw_dbg,_cw_key_r \
  -sEXPORTED_RUNTIME_METHODS=UTF8ToString,stringToUTF8,lengthBytesUTF8,HEAPU8,HEAP32 \
  --post-js web/cw_host.js --extern-pre-js web/cw_pre.js --extern-post-js web/cw_auto.js
cp web/demo.html web-out/demo.html
ls -la web-out
