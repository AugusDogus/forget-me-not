#pragma once

#include "gx.h"
#include "gx_display.h"

namespace awl::gx {

// The game embeds and copies 32-byte texture objects by value. Store the host
// pointers in the object, alongside the SDK's fixed-point sampler parameters.
struct Texture {
    const void* data;
    void* user;
    std::uint16_t width, height;
    std::uint8_t format, wrapS, wrapT, mipmap;
    std::uint8_t minFilter, magFilter, minLOD, maxLOD;
    std::int8_t bias;
    std::uint8_t flags;
    std::uint16_t tlut;
};

[[noreturn]] void unsupported(const char* call, const char* reason);

// This boundary keeps the original SDK headers and the renderer SDK headers
// in different translation units. In particular their texture sizes differ.
namespace renderer {
void initialize();
void resize(const Display& display);
void copyDisplay(void* destination, std::uint8_t clear);
void loadTexture(const Texture& texture, std::uint32_t map);
void loadPalette(const void* data, std::uint32_t format, std::uint16_t entries, std::uint32_t index);
void write(const void* value, std::uint32_t size);
void setArray(std::uint32_t attr, const void* data, std::uint32_t bytes, std::uint8_t stride);
std::uint32_t depth(std::uint16_t x, std::uint16_t y);
} // namespace renderer
} // namespace awl::gx
