@echo off
rem ============================================================
rem  Build ddt-sdl.exe with TDM-GCC (32-bit) + SDL2 (MinGW).
rem
rem  Environment overrides:
rem    TDMGCC   (default C:\TDM-GCC-32)
rem    SDL2_DIR (default C:\SDL2)
rem ============================================================
setlocal
cd /d "%~dp0"
if not defined TDMGCC set TDMGCC=C:\TDM-GCC-32
if not defined SDL2_DIR set SDL2_DIR=C:\SDL2
set PATH=%TDMGCC%\bin;%PATH%

rem SDL2 package layouts:
rem   A) MSYS2-style: <dir>\i686-w64-mingw32\include\SDL2\SDL.h
rem   B) MinGW zip:   <dir>\i686-w64-mingw32\include\SDL.h
rem   C) VC zip:      <dir>\include\SDL.h + <dir>\lib\x86
if exist "%SDL2_DIR%\i686-w64-mingw32\include\SDL2\SDL.h" (
    set "SDLINC=%SDL2_DIR%\i686-w64-mingw32\include\SDL2"
    set "SDLLIB=%SDL2_DIR%\i686-w64-mingw32\lib"
    set "SDLDLL=%SDL2_DIR%\i686-w64-mingw32\bin\SDL2.dll"
) else if exist "%SDL2_DIR%\i686-w64-mingw32\include\SDL.h" (
    set "SDLINC=%SDL2_DIR%\i686-w64-mingw32\include"
    set "SDLLIB=%SDL2_DIR%\i686-w64-mingw32\lib"
    set "SDLDLL=%SDL2_DIR%\i686-w64-mingw32\bin\SDL2.dll"
) else (
    set "SDLINC=%SDL2_DIR%\include"
    set "SDLLIB=%SDL2_DIR%\lib\x86"
    set "SDLDLL=%SDL2_DIR%\lib\x86\SDL2.dll"
)

rem Static SDL2 builds need the SDL2 dependency list (see the package's
rem sdl2-config --static-libs).  Harmless for import-library layouts.
gcc -O2 -Wall -DSDL_MAIN_HANDLED ^
    -I"%SDLINC%" -I..\app ^
    hal_sdl.c ..\app\gfx.c ..\app\fusion_text.c ..\app\ddb.c ..\app\ddt_cfg.c ..\app\i18n.c ..\app\app_main.c ^
    -L"%SDLLIB%" -lSDL2 ^
    -lmingw32 -lm -lkernel32 -luser32 -lgdi32 -lwinmm -limm32 ^
    -lole32 -loleaut32 -lversion -luuid -ladvapi32 -lsetupapi ^
    -lshell32 -ldinput8 ^
    -o ddt-sdl.exe
if errorlevel 1 (
    echo BUILD FAILED
    exit /b 1
)

if exist "%SDLDLL%" copy /y "%SDLDLL%" . >nul
echo Built ddt-sdl.exe. Run it!
