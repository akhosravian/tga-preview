#pragma once

#include <cstdint>
#include <vector>

struct DecodedImage {
    uint32_t width = 0;
    uint32_t height = 0;
    bool hasAlpha = false;
    std::vector<uint32_t> pixels; // BGRA, one entry per pixel
};

// Decodes a TGA file from a raw byte buffer.
// Returns true on success, false on malformed/unsupported input.
bool DecodeTga(const uint8_t* data, size_t dataSize, DecodedImage& out);
