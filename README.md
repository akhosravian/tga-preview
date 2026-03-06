# TGA Thumbnail Preview for Windows Explorer

A lightweight shell extension that adds thumbnail preview support for TGA (Targa) image files in Windows Explorer. No external dependencies — just a single COM DLL.

## Supported Formats

- Uncompressed truecolor (type 2) and grayscale (type 3)
- RLE-compressed truecolor (type 10) and grayscale (type 11)
- 8, 16, 24, and 32-bit pixel depths
- Bottom-left and top-left origin
- Alpha channel (32-bit and 16-bit)

## Installing

Double-click `TgaPreview.msi` and follow the prompts. The installer copies the DLL to `%ProgramFiles%\TgaPreview\` and registers the thumbnail handler.

To uninstall, use **Add or Remove Programs** in Windows Settings, or run:

```
msiexec /x TgaPreview.msi
```

For silent install/uninstall (no UI):

```
msiexec /i TgaPreview.msi /quiet
msiexec /x TgaPreview.msi /quiet
```

## Building from source

### Requirements

- Windows 10/11 (64-bit)
- Visual Studio 2019 or later (with C++ desktop workload)
- CMake 3.20+

### Build the DLL

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

To code-sign the DLL (required on machines with endpoint protection like CrowdStrike):

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DSIGN_THUMBPRINT=<your-cert-thumbprint>
cmake --build build --config Release
```

The DLL is automatically signed as a post-build step using `signtool.exe` from the Windows SDK.

To create a self-signed certificate for testing (run once):

```powershell
$cert = New-SelfSignedCertificate -Type CodeSigningCert -Subject "CN=TGA Preview Dev" -CertStoreLocation Cert:\CurrentUser\My
$cert.Thumbprint
```

### Build the MSI

```
cscript //nologo installer\build_msi.js build\Release\tga_thumbnail.dll
```

This produces `TgaPreview.msi` in the project root. No external tools needed — uses only the Windows Installer SDK COM automation built into Windows.

### Dev install / uninstall

For development, you can register the DLL directly from the build output directory instead of going through the MSI. Right-click and **Run as administrator**:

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

**MSI install fails:**

- Make sure you're on 64-bit Windows — this extension does not support 32-bit.
- Try running from an elevated command prompt: `msiexec /i TgaPreview.msi /log install.log` and check the log.
