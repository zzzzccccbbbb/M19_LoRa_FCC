@echo off
rem ============================================================
rem  Collect the Qt runtime into Bin\ (windeployqt + MinGW runtime)
rem  Usage: deploy.bat [Qt dir] [MinGW dir]
rem  Qt 6 default : E:\SoftWord\QT\6.12.1\mingw_64
rem  MinGW default: E:\SoftWord\QT\Tools\mingw1510_64
rem  Qt 5 still works:
rem      deploy.bat "E:\SoftWord\QT\5.4\mingw491_32"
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
set "BIN=%ROOT%\Bin"

set "QTMAJOR=5"
if exist "%QTDIR%\bin\Qt6Core.dll" set "QTMAJOR=6"

if not exist "%QTDIR%\bin\windeployqt.exe" (
    echo [x] windeployqt.exe not found in "%QTDIR%\bin"
    exit /b 1
)
if not exist "%BIN%\Meshnology-LoRaFcc.exe" (
    echo [x] "%BIN%\Meshnology-LoRaFcc.exe" not found - run build.bat first
    exit /b 1
)

echo Qt %QTMAJOR% from "%QTDIR%"

echo [1/4] windeployqt: collecting Qt runtime ...
set "PATH=%QTDIR%\bin;%PATH%"
if "%QTMAJOR%"=="6" set "PATH=%MINGW%\bin;%PATH%"
"%QTDIR%\bin\windeployqt.exe" --release --no-translations --compiler-runtime "%BIN%\Meshnology-LoRaFcc.exe"
if errorlevel 1 (
    echo [x] windeployqt failed
    exit /b 1
)

echo [2/4] MinGW runtime ...
if exist "%MINGW%\bin\libgcc_s_seh-1.dll" (
    for %%F in (libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll) do (
        if exist "%MINGW%\bin\%%F" if not exist "%BIN%\%%F" (
            copy /y "%MINGW%\bin\%%F" "%BIN%\%%F" >nul && echo     + %%F
        )
    )
) else (
    for %%F in (libgcc_s_dw2-1.dll libstdc++-6.dll libwinpthread-1.dll) do (
        if exist "%QTDIR%\bin\%%F" if not exist "%BIN%\%%F" (
            copy /y "%QTDIR%\bin\%%F" "%BIN%\%%F" >nul && echo     + %%F
        )
    )
)

echo [3/4] Checking required files ...
set "MISSING=0"
if "%QTMAJOR%"=="6" (
    for %%F in (Qt6Core.dll Qt6Gui.dll Qt6Widgets.dll Qt6SerialPort.dll platforms\qwindows.dll) do (
        if exist "%BIN%\%%F" (echo     OK   %%F) else (echo     MISS %%F & set "MISSING=1")
    )
) else (
    for %%F in (Qt5Core.dll Qt5Gui.dll Qt5Widgets.dll Qt5SerialPort.dll icudt53.dll platforms\qwindows.dll) do (
        if exist "%BIN%\%%F" (echo     OK   %%F) else (echo     MISS %%F & set "MISSING=1")
    )
)
if "%MISSING%"=="1" (
    echo [x] Runtime incomplete, the app may not start
    exit /b 1
)

echo [4/4] Removing Qt5 leftovers ...
if "%QTMAJOR%"=="6" (
    for %%F in (Qt5Core.dll Qt5Gui.dll Qt5Widgets.dll Qt5SerialPort.dll icuin53.dll icuuc53.dll icudt53.dll) do (
        if exist "%BIN%\%%F" del /q "%BIN%\%%F" && echo     - %%F
    )
)

echo.
echo Done. Run: %BIN%\Meshnology-LoRaFcc.exe
endlocal
