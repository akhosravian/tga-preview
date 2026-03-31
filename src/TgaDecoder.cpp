#include "TgaDecoder.h"
#include <algorithm>
#include <cstring>

namespace {

struct TgaHeader {
    uint8_t  idLength;
    uint8_t  colorMapType;
    uint8_t  imageType;
    uint16_t cmapOrigin;
    uint16_t cmapLength;
    uint8_t  cmapDepth;
    uint16_t xOrigin;
    uint16_t yOrigin;
    uint16_t width;
    uint16_t height;
    uint8_t  pixelDepth;
    uint8_t  imageDescriptor;
};

bool ParseHeader(const uint8_t* data, size_t size, TgaHeader& h) {
    if (size < 18) return false;

    h.idLength        = data[0];
    h.colorMapType    = data[1];
    h.imageType       = data[2];
    h.cmapOrigin      = data[3]  | (data[4]  << 8);
    h.cmapLength      = data[5]  | (data[6]  << 8);
    h.cmapDepth       = data[7];
    h.xOrigin         = data[8]  | (data[9]  << 8);
    h.yOrigin         = data[10] | (data[11] << 8);
    h.width           = data[12] | (data[13] << 8);
    h.height          = data[14] | (data[15] << 8);
    h.pixelDepth      = data[16];
    h.imageDescriptor = data[17];

    return true;
}

uint32_t ReadPixel(const uint8_t* src, uint8_t bpp, bool& hasAlpha) {
    uint8_t b, g, r, a;
    switch (bpp) {
        case 8:
            b = g = r = src[0];
            a = 255;
            break;
        case 16: {
            uint16_t val = src[0] | (src[1] << 8);
            r = static_cast<uint8_t>(((val >> 10) & 0x1F) * 255 / 31);
            g = static_cast<uint8_t>(((val >> 5)  & 0x1F) * 255 / 31);
            b = static_cast<uint8_t>(( val        & 0x1F) * 255 / 31);
            a = (val & 0x8000) ? 255 : 0;
            if (a != 255) hasAlpha = true;
            break;
        }
        case 24:
            b = src[0]; g = src[1]; r = src[2];
            a = 255;
            break;
        case 32:
            b = src[0]; g = src[1]; r = src[2]; a = src[3];
            if (a != 255) hasAlpha = true;
            break;
        default:
            return 0xFF000000;
    }
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8)  |
           static_cast<uint32_t>(b);
}

bool DecodeUncompressed(const uint8_t* src, size_t srcSize,
                        uint32_t pixelCount, uint8_t bpp,
                        std::vector<uint32_t>& pixels, bool& hasAlpha) {
    uint32_t bytesPerPixel = bpp / 8;
    if (srcSize < static_cast<size_t>(pixelCount) * bytesPerPixel)
        return false;

    pixels.resize(pixelCount);
    for (uint32_t i = 0; i < pixelCount; ++i) {
        pixels[i] = ReadPixel(src + i * bytesPerPixel, bpp, hasAlpha);
    }
    return true;
}

bool DecodeRLE(const uint8_t* src, size_t srcSize,
               uint32_t pixelCount, uint8_t bpp,
               std::vector<uint32_t>& pixels, bool& hasAlpha) {
    uint32_t bytesPerPixel = bpp / 8;
    pixels.resize(pixelCount);
    size_t srcPos = 0;
    uint32_t dstPos = 0;

    while (dstPos < pixelCount) {
        if (srcPos >= srcSize) return false;
        uint8_t packet = src[srcPos++];
        uint32_t count = (packet & 0x7F) + 1;

        if (dstPos + count > pixelCount) return false;

        if (packet & 0x80) {
            // Run-length packet
            if (srcPos + bytesPerPixel > srcSize) return false;
            uint32_t pixel = ReadPixel(src + srcPos, bpp, hasAlpha);
            srcPos += bytesPerPixel;
            for (uint32_t i = 0; i < count; ++i)
                pixels[dstPos++] = pixel;
        } else {
            // Raw packet
            if (srcPos + static_cast<size_t>(count) * bytesPerPixel > srcSize) return false;
            for (uint32_t i = 0; i < count; ++i) {
                pixels[dstPos++] = ReadPixel(src + srcPos, bpp, hasAlpha);
                srcPos += bytesPerPixel;
            }
        }
    }
    return true;
}

} // namespace

bool DecodeTga(const uint8_t* data, size_t dataSize, DecodedImage& out) {
    TgaHeader h{};
    if (!ParseHeader(data, dataSize, h))
        return false;

    // Validate image type
    bool rle = false;
    switch (h.imageType) {
        case 2:  // Uncompressed truecolor
        case 3:  // Uncompressed grayscale
            break;
        case 10: // RLE truecolor
        case 11: // RLE grayscale
            rle = true;
            break;
        default:
            return false; // Unsupported (color-mapped, etc.)
    }

    // Validate dimensions
    if (h.width == 0 || h.height == 0)
        return false;
    if (h.width > 16384 || h.height > 16384)
        return false;

    // Validate pixel depth
    uint8_t bpp = h.pixelDepth;
    if (bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32)
        return false;

    // Skip image ID and color map
    size_t offset = 18 + h.idLength;
    if (h.colorMapType == 1) {
        uint32_t cmapBytesPerEntry = (h.cmapDepth + 7) / 8;
        offset += static_cast<size_t>(h.cmapLength) * cmapBytesPerEntry;
    }
    if (offset >= dataSize)
        return false;

    const uint8_t* pixelData = data + offset;
    size_t pixelDataSize = dataSize - offset;
    uint32_t pixelCount = static_cast<uint32_t>(h.width) * h.height;

    out.hasAlpha = false;
    bool ok;
    if (rle)
        ok = DecodeRLE(pixelData, pixelDataSize, pixelCount, bpp, out.pixels, out.hasAlpha);
    else
        ok = DecodeUncompressed(pixelData, pixelDataSize, pixelCount, bpp, out.pixels, out.hasAlpha);

    if (!ok) return false;

    out.width = h.width;
    out.height = h.height;

    // Fix for 16-bit TGA files where bit 15 is unused but the image descriptor
    // declares attribute bits.  Many exporters write attribute-bits=1 yet leave
    // bit 15 clear on every pixel, which causes the whole image to decode as
    // fully transparent.  If every decoded pixel has alpha==0 the attribute bit
    // is clearly unused, so force the image opaque.
    if (out.hasAlpha) {
        bool allTransparent = true;
        for (uint32_t i = 0; i < pixelCount; ++i) {
            if (out.pixels[i] & 0xFF000000) {
                allTransparent = false;
                break;
            }
        }
        if (allTransparent) {
            for (uint32_t i = 0; i < pixelCount; ++i)
                out.pixels[i] |= 0xFF000000;
            out.hasAlpha = false;
        }
    }

    // Handle vertical flip: TGA origin is in image descriptor bits 4-5.
    // Bit 5 = 0 means bottom-left origin (most common) → need to flip.
    bool originTop = (h.imageDescriptor & 0x20) != 0;
    if (!originTop) {
        for (uint32_t y = 0; y < h.height / 2; ++y) {
            uint32_t* rowTop = out.pixels.data() + y * h.width;
            uint32_t* rowBot = out.pixels.data() + (h.height - 1 - y) * h.width;
            std::swap_ranges(rowTop, rowTop + h.width, rowBot);
        }
    }

    return true;
}
