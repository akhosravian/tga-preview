#include "TgaThumbnailProvider.h"
#include "TgaDecoder.h"
#include <shlwapi.h>
#include <algorithm>

extern long g_objectCount;

// Maximum stream size we'll read (256 MB)
static constexpr size_t kMaxStreamSize = 256 * 1024 * 1024;

TgaThumbnailProvider::TgaThumbnailProvider()
    : m_refCount(1), m_pStream(nullptr) {
    InterlockedIncrement(&g_objectCount);
}

TgaThumbnailProvider::~TgaThumbnailProvider() {
    if (m_pStream) m_pStream->Release();
    InterlockedDecrement(&g_objectCount);
}

IFACEMETHODIMP TgaThumbnailProvider::QueryInterface(REFIID riid, void** ppv) {
    if (!ppv) return E_POINTER;

    if (IsEqualIID(riid, IID_IUnknown)) {
        *ppv = static_cast<IThumbnailProvider*>(this);
    } else if (IsEqualIID(riid, IID_IThumbnailProvider)) {
        *ppv = static_cast<IThumbnailProvider*>(this);
    } else if (IsEqualIID(riid, IID_IInitializeWithStream)) {
        *ppv = static_cast<IInitializeWithStream*>(this);
    } else {
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    AddRef();
    return S_OK;
}

IFACEMETHODIMP_(ULONG) TgaThumbnailProvider::AddRef() {
    return InterlockedIncrement(&m_refCount);
}

IFACEMETHODIMP_(ULONG) TgaThumbnailProvider::Release() {
    long count = InterlockedDecrement(&m_refCount);
    if (count == 0) delete this;
    return count;
}

IFACEMETHODIMP TgaThumbnailProvider::Initialize(IStream* pstream, DWORD /*grfMode*/) {
    if (m_pStream) return HRESULT_FROM_WIN32(ERROR_ALREADY_INITIALIZED);
    if (!pstream) return E_POINTER;

    m_pStream = pstream;
    m_pStream->AddRef();
    return S_OK;
}

IFACEMETHODIMP TgaThumbnailProvider::GetThumbnail(UINT cx, HBITMAP* phbmp, WTS_ALPHATYPE* pdwAlpha) {
    if (!phbmp || !pdwAlpha) return E_POINTER;
    *phbmp = nullptr;
    *pdwAlpha = WTSAT_UNKNOWN;

    if (!m_pStream) return E_UNEXPECTED;

    // Get stream size
    STATSTG stat{};
    HRESULT hr = m_pStream->Stat(&stat, STATFLAG_NONAME);
    if (FAILED(hr)) return hr;

    size_t streamSize = static_cast<size_t>(stat.cbSize.QuadPart);
    if (streamSize == 0 || streamSize > kMaxStreamSize)
        return E_FAIL;

    // Read entire stream
    std::vector<uint8_t> buffer(streamSize);
    LARGE_INTEGER seekPos{};
    hr = m_pStream->Seek(seekPos, STREAM_SEEK_SET, nullptr);
    if (FAILED(hr)) return hr;

    ULONG bytesRead = 0;
    hr = m_pStream->Read(buffer.data(), static_cast<ULONG>(streamSize), &bytesRead);
    if (FAILED(hr)) return hr;

    // Decode TGA
    DecodedImage image;
    if (!DecodeTga(buffer.data(), bytesRead, image))
        return E_FAIL;

    if (image.width == 0 || image.height == 0)
        return E_FAIL;

    // Compute scaled dimensions (fit within cx×cx, preserve aspect ratio, don't upscale)
    uint32_t srcW = image.width;
    uint32_t srcH = image.height;
    uint32_t dstW, dstH;

    if (srcW <= cx && srcH <= cx) {
        dstW = srcW;
        dstH = srcH;
    } else {
        double scale = std::min(static_cast<double>(cx) / srcW,
                                static_cast<double>(cx) / srcH);
        dstW = std::max(1u, static_cast<uint32_t>(srcW * scale));
        dstH = std::max(1u, static_cast<uint32_t>(srcH * scale));
    }

    // Create 32-bit top-down DIB section
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = static_cast<LONG>(dstW);
    bmi.bmiHeader.biHeight = -static_cast<LONG>(dstH); // Top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* pBits = nullptr;
    HBITMAP hbmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
    if (!hbmp || !pBits) return E_OUTOFMEMORY;

    // Nearest-neighbor scale
    uint32_t* dst = static_cast<uint32_t*>(pBits);
    for (uint32_t y = 0; y < dstH; ++y) {
        uint32_t srcY = y * srcH / dstH;
        for (uint32_t x = 0; x < dstW; ++x) {
            uint32_t srcX = x * srcW / dstW;
            dst[y * dstW + x] = image.pixels[srcY * srcW + srcX];
        }
    }

    // Pre-multiply alpha if image has alpha channel
    if (image.hasAlpha) {
        uint32_t totalPixels = dstW * dstH;
        for (uint32_t i = 0; i < totalPixels; ++i) {
            uint32_t pixel = dst[i];
            uint32_t a = (pixel >> 24) & 0xFF;
            uint32_t r = (pixel >> 16) & 0xFF;
            uint32_t g = (pixel >> 8) & 0xFF;
            uint32_t b = pixel & 0xFF;
            r = r * a / 255;
            g = g * a / 255;
            b = b * a / 255;
            dst[i] = (a << 24) | (r << 16) | (g << 8) | b;
        }
    }

    *phbmp = hbmp;
    *pdwAlpha = image.hasAlpha ? WTSAT_ARGB : WTSAT_RGB;
    return S_OK;
}
