@echo off
:: Distribution install — copies DLL to Program Files and registers it.
:: Right-click > Run as administrator, or run from an elevated command prompt.

mkdir "%ProgramFiles%\TgaPreview" 2>nul
copy /y "%~dp0tga_thumbnail.dll" "%ProgramFiles%\TgaPreview\" >nul
if errorlevel 1 (
    echo ERROR: Failed to copy DLL. Are you running as administrator?
    pause
    exit /b 1
)

regsvr32 "%ProgramFiles%\TgaPreview\tga_thumbnail.dll"
pause
