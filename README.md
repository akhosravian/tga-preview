# TGA Thumbnail Preview for Windows Explorer

A lightweight shell extension that adds thumbnail preview support for TGA (Targa) image files in Windows Explorer. No external dependencies — just a single COM DLL.

## Supported Formats

- Uncompressed truecolor (type 2) and grayscale (type 3)
- RLE-compressed truecolor (type 10) and grayscale (type 11)
- 8, 16, 24, and 32-bit pixel depths
- Bottom-left and top-left origin
- Alpha channel (32-bit and 16-bit)

## Installing (end users)

No runtime dependencies — the DLL is fully self-contained.

1. Download and extract the release zip.
2. Right-click `install.bat` > **Run as administrator**.

This copies `tga_thumbnail.dll` to `%ProgramFiles%\TgaPreview\` and registers it. You can delete the zip after installing.

To uninstall, right-click `uninstall.bat` > **Run as administrator**.

## Building from source

### Requirements

- Windows 10/11 (64-bit)
- Visual Studio 2019 or later (with C++ desktop workload)
- CMake 3.20+

### Build

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

The DLL is output to `build\Release\tga_thumbnail.dll`.

### Dev install / uninstall

These register the DLL directly from the build output directory — useful during development so you don't have to copy it each time.

Right-click and **Run as administrator**:

- `scripts\dev-install.bat` — register from `build\Release\`
- `scripts\dev-uninstall.bat` — unregister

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

- Make sure you're running as Administrator (right-click > Run as administrator).
- Make sure you built the x64 Release configuration — 64-bit Explorer cannot load 32-bit DLLs.
