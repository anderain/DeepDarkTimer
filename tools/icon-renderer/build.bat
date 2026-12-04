@echo off
rem Build icon-renderer.exe with TDM-GCC (32-bit).
rem Override the compiler root with TDMGCC if needed.
setlocal
cd /d "%~dp0"
if not defined TDMGCC set TDMGCC=C:\TDM-GCC-32
set PATH=%TDMGCC%\bin;%PATH%

if not exist out mkdir out

gcc -O2 -Wall -I. main.c projection.c render3d.c bmp.c -lm -o icon-renderer.exe
if errorlevel 1 (
    echo BUILD FAILED
    exit /b 1
)

echo Built icon-renderer.exe. Run: icon-renderer.exe  (writes app/tank_frames.h)
