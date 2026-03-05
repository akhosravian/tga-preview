@echo off
:: Dev install — registers the DLL in-place from the build output directory.
:: Right-click > Run as administrator, or run from an elevated command prompt.

set "DLL=%~dp0..\build\Release\tga_thumbnail.dll"

if not exist "%DLL%" (
    echo ERROR: DLL not found at %DLL%
    echo Build first: cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^&^& cmake --build build --config Release
    pause
    exit /b 1
)

regsvr32 "%DLL%"
pause
