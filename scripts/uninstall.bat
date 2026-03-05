@echo off
:: Distribution uninstall — unregisters and removes DLL from Program Files.
:: Right-click > Run as administrator, or run from an elevated command prompt.

if not exist "%ProgramFiles%\TgaPreview\tga_thumbnail.dll" (
    echo ERROR: Handler not installed — DLL not found in %ProgramFiles%\TgaPreview\
    pause
    exit /b 1
)

regsvr32 /u "%ProgramFiles%\TgaPreview\tga_thumbnail.dll"
rmdir /s /q "%ProgramFiles%\TgaPreview"
pause
