#include <windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <strsafe.h>

#include <new>

#define INITGUID
#include "Guids.h"

#include "ClassFactory.h"

HMODULE g_hModule = nullptr;
long g_objectCount = 0;
long g_lockCount = 0;

// String form of our CLSID
static const wchar_t kClsidStr[] = L"{50A9A50C-CB74-4FA0-A346-0EEB73DAD9E4}";

// IThumbnailProvider handler GUID (system-defined)
static const wchar_t kThumbnailHandlerGuid[] = L"{E357FCCD-A995-4576-B01F-234630154E96}";

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID /*lpReserved*/) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
    }
    return TRUE;
}

STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, void** ppv) {
    if (!ppv) return E_POINTER;
    *ppv = nullptr;

    if (!IsEqualCLSID(rclsid, CLSID_TgaThumbnailProvider))
        return CLASS_E_CLASSNOTAVAILABLE;

    auto* factory = new (std::nothrow) ClassFactory();
    if (!factory) return E_OUTOFMEMORY;

    HRESULT hr = factory->QueryInterface(riid, ppv);
    factory->Release();
    return hr;
}

STDAPI DllCanUnloadNow() {
    return (g_objectCount == 0 && g_lockCount == 0) ? S_OK : S_FALSE;
}

// Helper: create a registry key and set its default value
static HRESULT SetRegistryKeyValue(HKEY hRoot, const wchar_t* subKey, const wchar_t* value) {
    HKEY hKey = nullptr;
    LONG result = RegCreateKeyExW(hRoot, subKey, 0, nullptr,
                                  REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, nullptr,
                                  &hKey, nullptr);
    if (result != ERROR_SUCCESS)
        return HRESULT_FROM_WIN32(result);

    if (value) {
        DWORD cbData = static_cast<DWORD>((wcslen(value) + 1) * sizeof(wchar_t));
        result = RegSetValueExW(hKey, nullptr, 0, REG_SZ,
                                reinterpret_cast<const BYTE*>(value), cbData);
    }

    RegCloseKey(hKey);
    return HRESULT_FROM_WIN32(result);
}

// Helper: set a named string value on a registry key
static HRESULT SetRegistryNamedValue(HKEY hRoot, const wchar_t* subKey,
                                     const wchar_t* valueName, const wchar_t* value) {
    HKEY hKey = nullptr;
    LONG result = RegOpenKeyExW(hRoot, subKey, 0, KEY_SET_VALUE, &hKey);
    if (result != ERROR_SUCCESS)
        return HRESULT_FROM_WIN32(result);

    DWORD cbData = static_cast<DWORD>((wcslen(value) + 1) * sizeof(wchar_t));
    result = RegSetValueExW(hKey, valueName, 0, REG_SZ,
                            reinterpret_cast<const BYTE*>(value), cbData);

    RegCloseKey(hKey);
    return HRESULT_FROM_WIN32(result);
}

// Helper: recursively delete a registry key tree
static HRESULT DeleteRegistryTree(HKEY hRoot, const wchar_t* subKey) {
    LONG result = RegDeleteTreeW(hRoot, subKey);
    if (result == ERROR_FILE_NOT_FOUND) return S_OK;
    return HRESULT_FROM_WIN32(result);
}

STDAPI DllRegisterServer() {
    wchar_t dllPath[MAX_PATH];
    if (!GetModuleFileNameW(g_hModule, dllPath, MAX_PATH))
        return HRESULT_FROM_WIN32(GetLastError());

    HRESULT hr;

    // Register CLSID\{our-guid}
    wchar_t clsidKey[128];
    StringCchPrintfW(clsidKey, ARRAYSIZE(clsidKey),
                     L"CLSID\\%s", kClsidStr);

    hr = SetRegistryKeyValue(HKEY_CLASSES_ROOT, clsidKey, L"TGA Thumbnail Provider");
    if (FAILED(hr)) return hr;

    // Register InProcServer32
    wchar_t inprocKey[160];
    StringCchPrintfW(inprocKey, ARRAYSIZE(inprocKey),
                     L"%s\\InProcServer32", clsidKey);

    hr = SetRegistryKeyValue(HKEY_CLASSES_ROOT, inprocKey, dllPath);
    if (FAILED(hr)) return hr;

    hr = SetRegistryNamedValue(HKEY_CLASSES_ROOT, inprocKey,
                               L"ThreadingModel", L"Apartment");
    if (FAILED(hr)) return hr;

    // Create a ProgId for TGA files with our thumbnail handler
    hr = SetRegistryKeyValue(HKEY_CLASSES_ROOT, L"TgaPreview.tga", L"TGA Image");
    if (FAILED(hr)) return hr;

    wchar_t progIdShellEx[160];
    StringCchPrintfW(progIdShellEx, ARRAYSIZE(progIdShellEx),
                     L"TgaPreview.tga\\ShellEx\\%s", kThumbnailHandlerGuid);
    hr = SetRegistryKeyValue(HKEY_CLASSES_ROOT, progIdShellEx, kClsidStr);
    if (FAILED(hr)) return hr;

    // Set .tga to use our ProgId and mark it as an image type
    hr = SetRegistryKeyValue(HKEY_CLASSES_ROOT, L".tga", nullptr);
    if (FAILED(hr)) return hr;
    hr = SetRegistryNamedValue(HKEY_CLASSES_ROOT, L".tga",
                               L"PerceivedType", L"image");
    if (FAILED(hr)) return hr;

    // Add our ProgId to OpenWithProgids so it's in the resolution chain
    hr = SetRegistryKeyValue(HKEY_CLASSES_ROOT,
                             L".tga\\OpenWithProgids", nullptr);
    if (FAILED(hr)) return hr;
    {
        HKEY hKey = nullptr;
        LONG result = RegOpenKeyExW(HKEY_CLASSES_ROOT,
                                    L".tga\\OpenWithProgids", 0,
                                    KEY_SET_VALUE, &hKey);
        if (result == ERROR_SUCCESS) {
            RegSetValueExW(hKey, L"TgaPreview.tga", 0, REG_NONE, nullptr, 0);
            RegCloseKey(hKey);
        }
    }

    // Register .tga shell extension handler (direct on extension)
    wchar_t shellExKey[160];
    StringCchPrintfW(shellExKey, ARRAYSIZE(shellExKey),
                     L".tga\\ShellEx\\%s", kThumbnailHandlerGuid);
    hr = SetRegistryKeyValue(HKEY_CLASSES_ROOT, shellExKey, kClsidStr);
    if (FAILED(hr)) return hr;

    // Also register under SystemFileAssociations
    wchar_t sysAssocKey[200];
    StringCchPrintfW(sysAssocKey, ARRAYSIZE(sysAssocKey),
                     L"SystemFileAssociations\\.tga\\ShellEx\\%s", kThumbnailHandlerGuid);
    hr = SetRegistryKeyValue(HKEY_CLASSES_ROOT, sysAssocKey, kClsidStr);
    if (FAILED(hr)) return hr;

    // Notify Shell of the change
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);

    return S_OK;
}

STDAPI DllUnregisterServer() {
    // Remove CLSID entry
    wchar_t clsidKey[128];
    StringCchPrintfW(clsidKey, ARRAYSIZE(clsidKey),
                     L"CLSID\\%s", kClsidStr);
    DeleteRegistryTree(HKEY_CLASSES_ROOT, clsidKey);

    // Remove our ProgId
    DeleteRegistryTree(HKEY_CLASSES_ROOT, L"TgaPreview.tga");

    // Remove our entry from .tga\OpenWithProgids
    {
        HKEY hKey = nullptr;
        if (RegOpenKeyExW(HKEY_CLASSES_ROOT, L".tga\\OpenWithProgids", 0,
                          KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
            RegDeleteValueW(hKey, L"TgaPreview.tga");
            RegCloseKey(hKey);
        }
    }

    // Remove .tga shell extension handler
    wchar_t shellExKey[160];
    StringCchPrintfW(shellExKey, ARRAYSIZE(shellExKey),
                     L".tga\\ShellEx\\%s", kThumbnailHandlerGuid);
    DeleteRegistryTree(HKEY_CLASSES_ROOT, shellExKey);

    // Remove SystemFileAssociations entry
    wchar_t sysAssocKey[200];
    StringCchPrintfW(sysAssocKey, ARRAYSIZE(sysAssocKey),
                     L"SystemFileAssociations\\.tga\\ShellEx\\%s", kThumbnailHandlerGuid);
    DeleteRegistryTree(HKEY_CLASSES_ROOT, sysAssocKey);

    // Notify Shell of the change
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);

    return S_OK;
}
