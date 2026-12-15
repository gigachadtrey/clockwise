@echo off
rem Builds Clockwise.exe + Clockwise.dat.
rem Best: MinGW-w64 gcc on your PATH, e.g. w64devkit (github.com/skeeto/w64devkit) or MSYS2.
rem Otherwise Zig is used:  winget install zig.zig   (Windows Defender flags Zig-built exes more often).
cd /d "%~dp0"
set FILES=src\main.c src\frames_data.c src\puff.c
set LIBS=-luser32 -lgdi32 -lshell32 -ldwmapi -lcomdlg32 -lwinmm -lgdiplus -lshcore
where gcc >nul 2>nul
if %errorlevel%==0 goto mingw
set ZIG=zig
where zig >nul 2>nul
if not %errorlevel%==0 set ZIG=python -m ziglang
echo MinGW gcc not found - using Zig
%ZIG% cc -target x86_64-windows-gnu -O2 -s %FILES% res\app.rc -o Clockwise.exe %LIBS% -Wl,--subsystem,windows || goto fail
if exist Clockwise.pdb del Clockwise.pdb
goto dat
:mingw
windres res\app.rc -O coff -o app_res.o || goto fail
gcc -O2 -s -static-libgcc %FILES% app_res.o -o Clockwise.exe -mwindows %LIBS% || goto fail
del app_res.o
:dat
copy /y res\Clockwise.dat Clockwise.dat >nul || goto fail
echo Done: Clockwise.exe + Clockwise.dat (keep them in the same folder)
pause
exit /b 0
:fail
echo Build failed.
pause
exit /b 1
