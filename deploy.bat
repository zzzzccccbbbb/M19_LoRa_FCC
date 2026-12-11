@echo off
rem ============================================================
rem  Collect the Qt runtime into Bin\ (windeployqt + MinGW/ICU)
rem  Usage: deploy.bat [Qt dir]
rem  Default: E:\SoftWord\QT\5.4\mingw491_32
rem  (ASCII-only on purpose: a .bat with Chinese text shows
rem   mojibake in a GBK console window.)
rem ============================================================
setlocal enabledelayedexpansion

set "QTDIR=%~1"
if "%QTDIR%"=="" set "QTDIR=E:\SoftWord\QT\5.4\mingw491_32"

set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"
set "BIN=%ROOT%\Bin"

if not exist "%QTDIR%\bin\windeployqt.exe" (
    echo [x] windeployqt.exe not found in "%QTDIR%\bin"
    echo     Pass the Qt install dir, e.g.
    echo     deploy.bat "E:\SoftWord\QT\5.4\mingw491_32"
    exit /b 1
)
if not exist "%BIN%\M19-LoRaFcc.exe" (
    echo [x] "%BIN%\M19-LoRaFcc.exe" not found - build Release in Qt Creator first
    exit /b 1
)

echo [1/3] windeployqt: collecting Qt runtime ...
set "PATH=%QTDIR%\bin;%PATH%"
"%QTDIR%\bin\windeployqt.exe" --release --no-translations "%BIN%\M19-LoRaFcc.exe"
if errorlevel 1 (
    echo [x] windeployqt failed
    exit /b 1
)

echo [2/3] MinGW and ICU runtime ...
for %%F in (libgcc_s_dw2-1.dll libstdc++-6.dll libwinpthread-1.dll icuin53.dll icuuc53.dll icudt53.dll) do (
    if exist "%QTDIR%\bin\%%F" (
        if not exist "%BIN%\%%F" (
            copy /y "%QTDIR%\bin\%%F" "%BIN%\%%F" >nul && echo     + %%F
        )
    )
)

echo [3/3] Checking required files ...
set "MISSING=0"
for %%F in (Qt5Core.dll Qt5Gui.dll Qt5Widgets.dll Qt5SerialPort.dll icudt53.dll platforms\qwindows.dll) do (
    if exist "%BIN%\%%F" (echo     OK   %%F) else (echo     MISS %%F & set "MISSING=1")
)
if "%MISSING%"=="1" (
    echo [x] Runtime incomplete, the app may not start
    exit /b 1
)

echo.
echo Done. Run: %BIN%\M19-LoRaFcc.exe
endlocal
