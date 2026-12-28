#!/bin/sh
# Build the mobile/web version. Requires Emscripten (emcc) and a raylib
# build for PLATFORM_WEB. Set RAYLIB_WEB_DIR to the raylib source folder
# containing src/libraylib.web.a, or pass it as the first argument.
set -eu
cd "$(dirname "$0")/.."
RAYLIB_WEB_DIR="${1:-${RAYLIB_WEB_DIR:-}}"
if [ -z "$RAYLIB_WEB_DIR" ]; then
  echo "Usage: RAYLIB_WEB_DIR=/path/to/raylib ./web/build-web.sh" >&2
  exit 1
fi
mkdir -p web/dist
RAYLIB_LIB="$RAYLIB_WEB_DIR/src/libraylib.web.a"
[ -f "$RAYLIB_LIB" ] || RAYLIB_LIB="$RAYLIB_WEB_DIR/src/libraylib.a"
em++ -std=c++17 -O2 -DPLATFORM_WEB ${EXTRA_CXXFLAGS:-} \
  main.cpp \
  -I"$RAYLIB_WEB_DIR/src" \
  "$RAYLIB_LIB" \
  -o "${OUT_FILE:-web/dist/index.html}" \
  --shell-file "${SHELL_FILE:-web/shell.html}" \
  -sUSE_GLFW=3 \
  -sASYNCIFY \
  -sALLOW_MEMORY_GROWTH=1 \
  -sFORCE_FILESYSTEM=1 \
  -sSINGLE_FILE=1
echo "Built ${OUT_FILE:-web/dist/index.html}"
