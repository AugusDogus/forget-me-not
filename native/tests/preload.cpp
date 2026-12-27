#include "disc.h"
#include "dolphin/gx/GXGet.h"
#include "game/DvdErrorScreen.h"
#include "game/LoadQueue.h"
#include "game/Memory.h"
#include "game/Preload.h"
#include "game/Screen.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"

#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>

extern "C" {
void InitializeGameGraphics();
void* GXGetTexObjUserData(const GXTexObj*);
extern u32 lowArenaAllocationCount;
extern u32 highArenaAllocationCount;
}

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

// Compute the gradient in image coordinates independently of the game's
// vector operations. The I8 source and IA8 output use different GX tiles.
void checkNormals(const u8* heights, const u8* normals) {
    auto sample = [=](unsigned x, unsigned y) {
        x %= 128;
        y %= 128;
        const auto tile = y / 4 * 16 + x / 8;
        return heights[32 * tile + (y % 4) * 8 + x % 8] / 255.0;
    };
    for (unsigned y = 0; y < 128; ++y) {
        for (unsigned x = 0; x < 128; ++x) {
            const double h = sample(x, y);
            const double dx = 128 * (sample(x + 1, y) - h);
            const double dy = 128 * (sample(x, y + 1) - h);
            const double scale = 127 / std::sqrt(1 + dx * dx + dy * dy);
            const auto tile = y / 4 * 32 + x / 4;
            const auto* texel = normals + 32 * tile + 2 * ((y % 4) * 4 + x % 4);
            // Allow one quantization step for the PowerPC reciprocal square root.
            check(std::abs(texel[0] - int(128 + dx * scale)) <= 1 &&
                      std::abs(texel[1] - int(128 - dy * scale)) <= 1,
                  "Water normal differs from the wrapped I8 gradient");
        }
    }
}

struct Image {
    PreloadTexture* entry;
    std::vector<u8> pixels;
};

void checkPreloads() {
    constexpr const char* paths[]{"font.tpl", "mapwindow.tpl", "maplamp.tpl", "cloud.tpl",
                                  "sun.tpl", "moon.tpl", "mapwater.tpl"};
    constexpr u32 counts[]{4, 4, 5, 3, 14, 11, 3};
    PreloadManager manager;
    check(gPreloadManager == &manager && !manager.groups[0].textures,
          "Preload manager did not register with empty texture groups");
    FileBuffer buffer;
    buffer.useBlock = 1;
    gLoadQueue->Reset();
    check(gLoadQueue->ReadCompressed("preload.arc.clz", &buffer), "Cannot queue preload.arc.clz");
    gLoadQueue->Wait();
    ResourceDirectory archive;
    check(buffer.ready && buffer.decoded && archive.Open(buffer.buffer) && gArchives->Mount(&archive),
          "The compressed preload archive did not mount");
    PreloadFontAndMapTextures(&manager);
    check(manager.banks[0].used == 0x5a740 && manager.banks[1].used == 0x59a00 &&
              GXReadDrawSync() == gScreen->drawToken,
          "Unexpected TMEM bank allocation or stale draw sync token");

    std::vector<Image> images;
    for (int group = 0; group < 7; ++group) {
        auto* palette = static_cast<TexturePalette*>(gFiles->Load(paths[group]));
        check(palette && palette->Count() == counts[group], "Unexpected preload group size");
        for (u32 i = 0; i < counts[group]; ++i) {
            auto* entry = GetPreloadedTexture(&manager, group, i);
            const auto* source = palette->Entry(i)->image;
            const auto* texture = &entry->texture;
            check(entry == manager.groups[group].textures + i &&
                      GXGetTexObjUserData(texture) == &entry->region &&
                      GXGetTexObjWidth(texture) == source->width &&
                      GXGetTexObjHeight(texture) == source->height &&
                      GXGetTexObjFmt(texture) == source->format &&
                      !gArchives->Contains(GXGetTexObjData(texture)),
                  "Preloaded texture lost its format, region or independent storage");
            const auto bytes = GXGetTexBufferSize(source->width, source->height, source->format,
                                                  source->maxLod != 0, source->maxLod + 1);
            const auto* pixels = static_cast<const u8*>(source->data);
            images.push_back({entry, {pixels, pixels + bytes}});
        }
        gFiles->Release(palette);
    }
    auto* bump = static_cast<TexturePalette*>(gFiles->Load("mapwater-bump.tpl"));
    check(bump && bump->Count() == 1, "Missing water height map");
    const auto* height = bump->Entry(0)->image;
    check(height->width == 128 && height->height == 128 && height->format == GX_TF_I8,
          "Unexpected water height format");
    const auto* source = static_cast<const u8*>(height->data);
    const std::vector<u8> heights(source, source + 128 * 128);
    gFiles->Release(bump);
    gArchives->Unmount(&archive);
    buffer.Release();

    const auto before = awl::gx::stats().textures;
    for (const auto& image : images) {
        BindPreloadedTexture(image.entry, GX_TEXMAP0);
        check(std::memcmp(image.pixels.data(), GXGetTexObjData(&image.entry->texture),
                          image.pixels.size()) == 0, "Preloaded texture changed after archive release");
    }
    auto* water = GetPreloadedWaterBumpTexture(&manager);
    check(water == &manager.texture && GXGetTexObjFmt(&water->texture) == GX_TF_IA8 &&
              GXGetTexObjWidth(&water->texture) == 128 && GXGetTexObjHeight(&water->texture) == 128,
          "Generated water texture is missing or has invalid dimensions");
    checkNormals(heights.data(), static_cast<const u8*>(GXGetTexObjData(&water->texture)));
    BindPreloadedTexture(water, GX_TEXMAP0);
    check(awl::gx::stats().textures == before + 45, "Expected 44 preload textures and a water normal map");
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    DVDInit();
    Memory::Initialize();
    DvdErrorScreen errors;
    FileManager files;
    Screen screen;
    InitializeGameGraphics();
    const auto low = lowArenaAllocationCount;
    const auto high = highArenaAllocationCount;
    checkPreloads();
    check(!gPreloadManager && low == lowArenaAllocationCount && high == highArenaAllocationCount,
          "The preload manager left an archive or texture array allocated");
} catch (const std::exception& error) {
    std::cerr << "Preload test failed. " << error.what() << '\n';
    return 1;
}
