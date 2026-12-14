#!/bin/sh
# Builds the shipped Windows exe with LLVM-MinGW. Static, no runtime DLLs, one file.
set -e
cd "$(dirname "$0")"
TC=${TC:-$HOME/opt/llvm-mingw-20261202-msvcrt-ubuntu-22.04-x86_64/bin}
CXX="$TC/x86_64-w64-mingw32-clang++"
mkdir -p build
"$CXX" -std=c++17 -O2 -mwindows -static -Wall -Wno-unused-parameter -Wno-unused-function \
  -I src -I third_party \
  -o build/SKYWELL.exe \
  src/core/log.cpp \
  src/render/gl_api.cpp src/render/renderer.cpp \
  src/audio/audio.cpp src/assets_audio.cpp \
  src/platform/platform_win32.cpp \
  src/game/shaft.cpp src/game/player.cpp \
  src/app/app.cpp src/app/settings.cpp src/app/render.cpp src/app/ui.cpp src/app/main.cpp \
  src/tests/selftest.cpp \
  -luser32 -lgdi32 -lopengl32 -lwinmm
echo "windows build ok: build/SKYWELL.exe"
