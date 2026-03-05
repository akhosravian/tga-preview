#Requires -RunAsAdministrator

$ErrorActionPreference = 'Stop'

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$projectDir = Split-Path -Parent $scriptDir
$dllPath = Join-Path $projectDir 'build\Release\tga_thumbnail.dll'

if (-not (Test-Path $dllPath)) {
    Write-Error "DLL not found at: $dllPath"
    exit 1
}

Write-Host "Unregistering $dllPath ..."
$result = Start-Process -FilePath 'regsvr32.exe' -ArgumentList "/u /s `"$dllPath`"" -Wait -PassThru
if ($result.ExitCode -ne 0) {
    Write-Error "regsvr32 /u failed with exit code $($result.ExitCode)"
    exit 1
}

# Notify Explorer to refresh file associations
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public class ShellNotify {
    [DllImport("shell32.dll")]
    public static extern void SHChangeNotify(int wEventId, int uFlags, IntPtr dwItem1, IntPtr dwItem2);
}
"@
[ShellNotify]::SHChangeNotify(0x08000000, 0, [IntPtr]::Zero, [IntPtr]::Zero)

Write-Host "TGA thumbnail handler unregistered successfully."
