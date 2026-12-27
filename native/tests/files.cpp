#include "disc.h"
#include "game/Texture.h"
#include "game/DvdErrorScreen.h"
#include "game/Gpl.h"
#include "game/LoadQueue.h"
#include "game/Memory.h"
#include "sdk/aram.h"
#include "sdk/dvd.h"

#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct MessagePath {
    const char* file;
    const char* archive;
};

extern "C" {
extern const MessagePath messageBankPaths[70];
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
void CacheCharacterResources();
void InitializeMapResourceCache();
void ReserveWildAnimalMotionCache();
void LoadWorldMapResources(u32 chapter, u32 season, u32 day, u8 room);
void ReleaseWorldMapResources();
TexturePalette* GetMapGroundPalette();
TexturePalette* GetMapObjectPalette();
}

namespace {
void check(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

void checkCache(const awl::Disc& disc) {
    // The mounted livestock archive has already expanded. ARAM must still
    // contain exactly the original bytes, even when a different source in
    // the same slot would have filled the entire reservation.
    unsigned populated = 0;
    for (u32 i = 0; i < gAramCache->count; ++i) {
        const auto& slot = gAramCache->entries[i];
        if (slot.alternate == -1) continue;
        DVDFileInfo file{};
        check(DVDFastOpen(slot.alternate, &file), "Missing ARAM source on the DVD");
        const auto original = awl::slice(disc.bytes(), file.startAddr, file.length);
        DVDClose(&file);
        std::vector<u8> bytes(slot.size);
        AramFile cached(slot.path);
        check(original.size() <= bytes.size() &&
                  cached.Read(bytes.data(), slot.size, 0) == static_cast<s32>(slot.size) &&
                  !std::memcmp(bytes.data(), original.data(), original.size()),
              std::string("Incorrect raw ARAM data for ") + slot.path);
        ++populated;
    }
    check(populated == 98, "Expected 30 character, 5 map and 63 message cache entries");
}

void checkMessages() {
    ResourceArchive messages;
    check(messages.Load("Message.arc") && gArchives->Mount(&messages), "Cannot mount Message.arc");
    gLoadQueue->Reset();
    for (const auto& page : messageBankPaths) {
        if (!page.file) continue;
        check(gAramCache->Reserve(page.file, gFiles->Size(page.archive)) &&
                  gLoadQueue->Cache(page.file, page.archive),
              std::string("Cannot cache ") + page.archive);
    }
    gLoadQueue->Wait();
    // Use the same storage limit as the original Text::buffer.
    std::array<u32, 0x11e80 / 4> scratch;
    for (const auto& page : messageBankPaths) {
        auto* words = scratch.data();
        if (page.file) {
            check(gFiles->Size(page.file) <= sizeof(scratch), "MES page exceeds Text::buffer");
            gFiles->Read(page.file, words);
        } else {
            words = static_cast<u32*>(gFiles->Load(page.archive));
            check(words && gArchives->Contains(words), "Expected a borrowed MES page");
        }
        check(words[0] == 0xcdc3b0b0 && words[1], std::string("Invalid MES page ") + page.archive);
        if (!std::strcmp(page.archive, "string.mes")) {
            check(words[1] == 340 && words[19] == 1680 && words[20] == 1696,
                  "Invalid title message offsets");
        }
        if (!page.file) gFiles->Release(words);
    }
    gArchives->Unmount(&messages);
}

void checkMap(u32 chapter, u32 season, u8 room) {
    LoadWorldMapResources(chapter, season, 0, room);
    auto* ground = GetMapGroundPalette();
    auto* objects = GetMapObjectPalette();
    check(ground && ground->Count() == 8 && ground->Entry(0)->image->width == 128 &&
              objects && objects->Count() == 26 && objects->Entry(0)->image->width == 1024,
          "Title map texture palettes did not load from ARAM");
    ReleaseWorldMapResources();
}

void checkStartup(const awl::Disc& disc) {
    FileBuffer common, preload, livestock;
    ResourceArchive commonArchive, preloadArchive, livestockArchive;
    common.useBlock = preload.useBlock = livestock.useBlock = 1;
    gLoadQueue->Reset();
    check(gLoadQueue->ReadCompressed("commonall.arc.clz", &common) &&
              gLoadQueue->ReadCompressed("preload.arc.clz", &preload) &&
              gLoadQueue->Read("livestock-texture.arc", &livestock, FileManager::Automatic) &&
              gLoadQueue->Mount(&livestockArchive, &livestock),
          "Cannot queue common startup archives");
    CacheCharacterResources();
    InitializeMapResourceCache();
    gLoadQueue->Wait();
    check(common.decoded && preload.decoded && livestock.ready &&
              gArchives->Find(&livestockArchive) >= 0 && commonArchive.Open(common.buffer) &&
              gArchives->Mount(&commonArchive) && preloadArchive.Open(preload.buffer) &&
              gArchives->Mount(&preloadArchive),
          "Common startup archives were not decoded and mounted");
    for (auto* name : {"font.tpl", "mapwindow.tpl", "maplamp.tpl", "cloud.tpl",
                       "sun.tpl", "moon.tpl", "mapwater.tpl", "mapwater-bump.tpl"}) {
        TexturePalette* palette{};
        check(gFiles->Locate(name) == FileManager::Archive, std::string("Missing preload ") + name);
        LoadTexturePalette(&palette, name);
        check(palette->Count() && palette->Entry(0)->image->width, "Empty preload texture");
        CloseTexturePalette(&palette);
    }
    ReserveWildAnimalMotionCache();
    gArchives->Unmount(&preloadArchive);
    preloadArchive.Close();
    preload.Release();
    gArchives->Unmount(&livestockArchive);
    livestockArchive.Close();
    livestock.Release();
    for (auto* name : {"window.agc", "window.tpl", "2dcommon2.agc", "2dcommon2.tpl",
                       "opguide.agc", "opguide.tpl", "shortcut.agc", "shortcut.tpl",
                       "symbol.gpl", "symbol.tpl", "real.gpl", "real.tpl"}) {
        void* data = gFiles->Load(name);
        check(data && gArchives->Contains(data), std::string("Missing common asset ") + name);
        gFiles->Release(data);
    }
    checkMessages();
    checkCache(disc);
    checkMap(0, 0, 0);
    checkMap(1, 1, 1);
    checkMap(0, 0, 0);
    checkCache(disc);
    gArchives->Unmount(&commonArchive);
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Pass the path to the GYWEE9 ISO");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    DVDInit();
    ARInit(nullptr, 0);
    ARQInit();
    Memory::Initialize();
    DvdErrorScreen errors;
    // The game's static map archives outlive main and use this singleton.
    check(new ("files", 1) FileManager, "Cannot initialize the game file manager");
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    checkStartup(disc);
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Startup file buffers leaked game arena allocations");
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
