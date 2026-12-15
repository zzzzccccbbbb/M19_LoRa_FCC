@echo off
rem ============================================================
rem  Build Meshnology-LoRaFcc with Qt 6 (MinGW 64-bit).
rem  Usage: build.bat [Qt dir] [MinGW dir]
rem  Defaults:
rem    Qt    E:\SoftWord\QT\6.12.1\mingw_64
rem    MinGW E:\SoftWord\QT\Tools\mingw1510_64
rem  (ASCII-only on purpose: a .bat with Chinese text shows
rem   mojibake in a GBK console window.)
rem ============================================================
setlocal enabledelayedexpansion

set "QTDIR=%~1"
if "%QTDIR%"=="" set "QTDIR=E:\SoftWord\QT\6.12.1\mingw_64"
set "MINGW=%~2"
if "%MINGW%"=="" set "MINGW=E:\SoftWord\QT\Tools\mingw1510_64"

set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"
set "BUILD=%ROOT%\build-qt6"

if not exist "%QTDIR%\bin\qmake.exe" (
    echo [x] qmake.exe not found in "%QTDIR%\bin"
    exit /b 1
)
if not exist "%MINGW%\bin\mingw32-make.exe" (
    echo [x] mingw32-make.exe not found in "%MINGW%\bin"
    exit /b 1
)

echo [1/3] qmake ...
if not exist "%BUILD%" mkdir "%BUILD%"
set "PATH=%MINGW%\bin;%QTDIR%\bin;%PATH%"
pushd "%BUILD%"
"%QTDIR%\bin\qmake.exe" "%ROOT%\MeshnologyLoRaFcc.pro" -spec win32-g++ "CONFIG+=release"
if errorlevel 1 (
    echo [x] qmake failed - is Qt Serial Port installed?
    popd
    exit /b 1
)

echo [2/3] compile ...
mingw32-make -j%NUMBER_OF_PROCESSORS%
if errorlevel 1 (
    echo [x] build failed
    popd
    exit /b 1
)
popd

echo [3/3] result ...
if exist "%ROOT%\Bin\Meshnology-LoRaFcc.exe" (
    for %%F in ("%ROOT%\Bin\Meshnology-LoRaFcc.exe") do echo     OK   %%~nxF  %%~zF bytes
) else (
    echo     MISS Bin\Meshnology-LoRaFcc.exe
    exit /b 1
)

echo.
echo Done. Next: deploy.bat
endlocal
