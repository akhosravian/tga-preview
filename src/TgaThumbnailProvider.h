#pragma once

#include <thumbcache.h>
#include <ocidl.h>

class TgaThumbnailProvider : public IThumbnailProvider, public IInitializeWithStream {
public:
    // IUnknown
    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) override;
    IFACEMETHODIMP_(ULONG) AddRef() override;
    IFACEMETHODIMP_(ULONG) Release() override;

    // IInitializeWithStream
    IFACEMETHODIMP Initialize(IStream* pstream, DWORD grfMode) override;

    // IThumbnailProvider
    IFACEMETHODIMP GetThumbnail(UINT cx, HBITMAP* phbmp, WTS_ALPHATYPE* pdwAlpha) override;

    TgaThumbnailProvider();

private:
    ~TgaThumbnailProvider();
    long m_refCount;
    IStream* m_pStream;
};
