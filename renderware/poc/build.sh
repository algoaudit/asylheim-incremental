#!/usr/bin/env bash
# Baut den RenderWare/librw-Testraum zu WebAssembly.
# Voraussetzung: Emscripten-SDK unter renderware/emsdk (siehe ../README.md).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"

source renderware/emsdk/emsdk_env.sh >/dev/null 2>&1

# Local Emscripten patch for librw (ES 3.0 profile first + 300 es shaders).
if git -C renderware/librw diff --quiet -- src/gl/gl3device.cpp 2>/dev/null; then
  git -C renderware/librw apply ../poc/librw-emscripten.patch || true
fi

em++ -O2 \
  -DRW_GL3 -DLIBRW_SDL2 -DLODEPNG_NO_COMPILE_CPP -DNDEBUG \
  -Irenderware/librw \
  -sUSE_SDL=2 -sFULL_ES3=1 \
  -sMODULARIZE=1 -sEXPORT_NAME=createModule \
  -sEXPORTED_FUNCTIONS=_main,_setTouchVec,_getFrameCount,_getNumAtomics \
  -sEXIT_RUNTIME=0 -sALLOW_MEMORY_GROWTH=1 \
  renderware/poc/main.cpp \
  renderware/librw/src/*.cpp \
  renderware/librw/src/gl/*.cpp \
  renderware/librw/src/d3d/*.cpp \
  renderware/librw/src/ps2/*.cpp \
  renderware/librw/src/gl/glad/glad.c \
  renderware/librw/src/lodepng/lodepng.cpp \
  -lm \
  -o renderware/poc/poc.js

ls -lh renderware/poc/poc.js renderware/poc/poc.wasm
