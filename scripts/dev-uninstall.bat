@echo off
:: Dev uninstall — unregisters the DLL from the build output directory.
:: Right-click > Run as administrator, or run from an elevated command prompt.

set "DLL=%~dp0..\build\Release\tga_thumbnail.dll"

if not exist "%DLL%" (
    echo ERROR: DLL not found at %DLL%
    pause
    exit /b 1
)

regsvr32 /u "%DLL%"
pause
