#!/bin/sh
# Builds the Windows version (Clockwise.exe + Clockwise.dat) from Linux/macOS.
# Uses MinGW-w64 (Debian/Ubuntu: sudo apt install gcc-mingw-w64-x86-64, macOS: brew install mingw-w64).
# Falls back to Zig (pip install ziglang), but Windows Defender is more likely to flag Zig-built exes.
set -e
cd "$(dirname "$0")"
LIBS="-luser32 -lgdi32 -lshell32 -ldwmapi -lcomdlg32 -lwinmm -lgdiplus -lshcore"
WARN="-Wall -Wno-misleading-indentation -Wno-unused-function"
if command -v x86_64-w64-mingw32-gcc >/dev/null 2>&1; then
  x86_64-w64-mingw32-windres res/app.rc -O coff -o app_res.o
  x86_64-w64-mingw32-gcc -O2 -s $WARN -static-libgcc src/main.c src/frames_data.c src/puff.c app_res.o \
    -o Clockwise.exe -mwindows $LIBS
  rm -f app_res.o
else
  echo "MinGW not found - using Zig"
  ZIG="zig"; command -v zig >/dev/null 2>&1 || ZIG="python3 -m ziglang"
  $ZIG cc -target x86_64-windows-gnu -O2 -s src/main.c src/frames_data.c src/puff.c res/app.rc \
    -o Clockwise.exe $LIBS -Wl,--subsystem,windows
  rm -f Clockwise.pdb
fi
cp res/Clockwise.dat Clockwise.dat       # the art (made by art/export.py)
echo "Done: Clockwise.exe + Clockwise.dat (keep them in the same folder)"
