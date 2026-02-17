@echo off
REM Build script for Storm Courier
REM Run this from the project root directory

echo Building Storm Courier...
cd /d "%~dp0build"
cmake --build . --config Release

if %ERRORLEVEL% EQU 0 (
    echo.
    echo Build successful!
    echo Copying executable...
    copy /Y "Release\StormCourier.exe" "..\StormCourier.exe"
    echo Done!
) else (
    echo.
    echo Build failed with error code %ERRORLEVEL%
)

echo.
pause
