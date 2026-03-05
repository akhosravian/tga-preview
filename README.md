# TGA Thumbnail Preview for Windows Explorer

A lightweight shell extension that adds thumbnail preview support for TGA (Targa) image files in Windows Explorer. No external dependencies — just a single COM DLL.

## Supported Formats

- Uncompressed truecolor (type 2) and grayscale (type 3)
- RLE-compressed truecolor (type 10) and grayscale (type 11)
- 8, 16, 24, and 32-bit pixel depths
- Bottom-left and top-left origin
- Alpha channel (32-bit and 16-bit)

## Requirements

- Windows 10/11 (64-bit)
- Visual Studio 2019 or later (with C++ desktop workload)
- CMake 3.20+

## Building

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

The DLL is output to `build\Release\tga_thumbnail.dll`.

## Installing

Run PowerShell **as Administrator**:

```powershell
.\scripts\install.ps1
```

Then open any folder containing `.tga` files and switch to Medium or Large icon view — thumbnails should appear.

## Uninstalling

Run PowerShell **as Administrator**:

```powershell
.\scripts\uninstall.ps1
```

## Troubleshooting

**Thumbnails don't appear after installing:**

1. Open Explorer, navigate to a folder with `.tga` files, and make sure you're in an icon view (not Details/List).
2. Clear the thumbnail cache — delete all `thumbcache_*.db` files in `%LocalAppData%\Microsoft\Windows\Explorer\`, then restart Explorer.
3. Verify the registry keys exist:
   ```
   HKCR\.tga\ShellEx\{E357FCCD-A995-4576-B01F-234630154E96}
   ```
   Its default value should be `{50A9A50C-CB74-4FA0-A346-0EEB73DAD9E4}`.

**DLL fails to register:**

- Make sure you're running PowerShell as Administrator.
- Make sure you built the x64 Release configuration — 64-bit Explorer cannot load 32-bit DLLs.
