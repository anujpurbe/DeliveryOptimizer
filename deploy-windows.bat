@echo off
setlocal enabledelayedexpansion

echo ============================================================
echo   Shortest Route Delivery Optimizer - Windows Deployment
echo ============================================================
echo.

REM ── 1. Detect Qt installation ──
REM    Checks common install paths for Qt 6.10.3 MinGW 64-bit

set "QT_FOUND=0"
set "QT_DIR="

REM Check default Qt installation paths
for %%V in (6.10.3 6.10.2 6.10.1 6.10.0 6.8.0 6.6.0 6.5.0) do (
    for %%P in (
        "C:\Qt\%%V\mingw_64"
        "C:\Qt\%%V\MinGW"
        "%USERPROFILE%\Qt\%%V\mingw_64"
        "C:\Qt\%%V\msvc2022_64"
    ) do (
        if exist "%%~P\bin\qmake.exe" (
            set "QT_DIR=%%~P"
            set "QT_FOUND=1"
            goto :qt_found
        )
    )
)

REM Also check Qt Creator default paths
for %%V in (6.10.3 6.10.2 6.10.1 6.10.0 6.8.0 6.6.0 6.5.0) do (
    for %%P in (
        "C:\Qt\%%V\msvc2022_64"
        "C:\Qt\%%V\mingw_64"
        "%USERPROFILE%\AppData\Local\Qt\%%V\mingw_64"
    ) do (
        if exist "%%~P\bin\qmake.exe" (
            set "QT_DIR=%%~P"
            set "QT_FOUND=1"
            goto :qt_found
        )
    )
)

:qt_found
if "%QT_FOUND%"=="0" (
    echo ERROR: Could not find Qt installation.
    echo.
    echo Please ensure Qt 6.x is installed and try one of:
    echo   1. Run from "Qt 6.x.x (MinGW 64-bit)" Command Prompt
    echo   2. Set QT_DIR environment variable to your Qt installation
    echo   3. Install Qt from https://www.qt.io/download
    echo.
    echo Searched paths:
    echo   C:\Qt\6.10.3\mingw_64
    echo   C:\Qt\6.10.3\msvc2022_64
    echo   %USERPROFILE%\Qt\6.10.3\mingw_64
    pause
    exit /b 1
)

echo [1/7] Qt found: %QT_DIR%
echo.

REM ── 2. Set up PATH for Qt and MinGW tools ──

set "PATH=%QT_DIR%\bin;%QT_DIR%\..\..\Tools\mingw1120_64\bin;%PATH%"
set "QMAKE=%QT_DIR%\bin\qmake.exe"
set "WINDEPLOYQT=%QT_DIR%\bin\windeployqt.exe"
set "MINGW_MAKE=mingw32-make.exe"

REM Verify tools exist
if not exist "%QMAKE%" (
    echo ERROR: qmake.exe not found at %QT_DIR%\bin\
    pause
    exit /b 1
)

if not exist "%WINDEPLOYQT%" (
    echo ERROR: windeployqt.exe not found at %QT_DIR%\bin\
    pause
    exit /b 1
)

REM ── 3. Navigate to project directory ──

cd /d "%~dp0"
echo [2/7] Project directory: %CD%
echo.

REM ── 4. Clean previous builds ──

echo [3/7] Cleaning previous builds...
if exist "release" (
    del /q /s "release\*" >nul 2>&1
    rmdir /q /s "release" >nul 2>&1
)
if exist "Makefile.Release" (
    %MINGW_MAKE% -f Makefile.Release clean >nul 2>&1
)
echo        Done.
echo.

REM ── 5. Configure Release build ──

echo [4/7] Configuring Release build...
"%QMAKE%" DeliveryOptimizer.pro -spec win32-g++ CONFIG+=release
if errorlevel 1 (
    echo ERROR: qmake failed.
    pause
    exit /b 1
)
echo        Done.
echo.

REM ── 6. Build Release ──

echo [5/7] Building Release (this may take a minute)...
%MINGW_MAKE% -j4
if errorlevel 1 (
    echo ERROR: Build failed.
    pause
    exit /b 1
)
echo        Done.
echo.

REM ── 7. Verify executable exists ──

if not exist "release\DeliveryOptimizer.exe" (
    echo ERROR: release\DeliveryOptimizer.exe not found after build.
    pause
    exit /b 1
)

for %%F in (release\DeliveryOptimizer.exe) do set "EXE_SIZE=%%~zF"
echo        Executable: release\DeliveryOptimizer.exe (%EXE_SIZE% bytes)
echo.

REM ── 8. Deploy Qt dependencies ──

echo [6/7] Deploying Qt dependencies with windeployqt...
"%WINDEPLOYQT%" --release --no-translations --no-angle-sw-rasterizer ^
    --no-pch --no-system-d3d-compiler release\DeliveryOptimizer.exe
if errorlevel 1 (
    echo ERROR: windeployqt failed.
    pause
    exit /b 1
)
echo        Done.
echo.

REM ── 9. Rename executable ──

echo [7/7] Finalizing deployment...
ren "release\DeliveryOptimizer.exe" "ShortestRouteDeliveryOptimizer.exe"
if errorlevel 1 (
    echo ERROR: Could not rename executable.
    pause
    exit /b 1
)

REM ── 10. Summary ──

echo.
echo ============================================================
echo   DEPLOYMENT COMPLETE
echo ============================================================
echo.
echo   Executable: release\ShortestRouteDeliveryOptimizer.exe
echo   Folder:     release\
echo.
echo   Required files:
echo     - ShortestRouteDeliveryOptimizer.exe
echo     - Qt6Core.dll
echo     - Qt6Gui.dll
echo     - Qt6Widgets.dll
echo     - platforms\qwindows.dll
echo     - imageformats\*.dll
echo     - styles\qwindowsvistastyle.dll
echo     - resources\qt_gui_resources.rcc
echo.
echo   To run: Double-click release\ShortestRouteDeliveryOptimizer.exe
echo.
echo ============================================================
echo.

REM ── 11. Create zip package ──

echo Creating zip package...
if exist "ShortestRouteDeliveryOptimizer-Windows.zip" (
    del /q "ShortestRouteDeliveryOptimizer-Windows.zip"
)

REM Try PowerShell first (available on all modern Windows)
powershell -Command "Compress-Archive -Path 'release\*' -DestinationPath 'ShortestRouteDeliveryOptimizer-Windows.zip' -Force" >nul 2>&1
if errorlevel 1 (
    REM Fallback to 7-Zip if available
    where 7z >nul 2>&1
    if errorlevel 1 (
        echo    [INFO] Could not auto-zip. Please manually zip the 'release' folder.
    ) else (
        7z a -tzip "ShortestRouteDeliveryOptimizer-Windows.zip" "release\*" >nul 2>&1
        echo    Zip: ShortestRouteDeliveryOptimizer-Windows.zip
    )
) else (
    echo    Zip: ShortestRouteDeliveryOptimizer-Windows.zip
)

echo.
echo ============================================================
echo   NEXT STEPS
echo ============================================================
echo.
echo   1. Test the deployed executable:
echo      cd release
echo      ShortestRouteDeliveryOptimizer.exe
echo.
echo   2. Verify:
echo      - Main window opens (1400x900)
echo      - Graph renders with 22 nodes
echo      - 8 delivery points selectable
echo      - "Optimize Routes" runs Dijkstra
echo      - Visualization plays (Play/Pause/Step/Restart)
echo      - Results display with routes and times
echo      - No missing DLL errors
echo.
echo   3. If tests pass, you can distribute the 'release' folder
echo      or the .zip file. No Qt installation needed on target machine.
echo.
echo ============================================================
echo.

pause
