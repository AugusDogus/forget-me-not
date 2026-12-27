#include <cassert>
#include <cstddef>
#include <cstring>

#include "game/Gpl.h"
#include "game/MemoryCards.h"
#include "game/Texture.h"
#include "wlp1/SaveSlot.h"

namespace MemoryCards {
// No OS or EXI services are needed for these host checks.
Channel::Channel() {}
Manager::Manager() {}
Manager::~Manager() {}

static Manager cards;
static Status metadata;
static s32 statusResult;
static s32 probes[2];

extern "C" s32 CARDProbeEx(s32 channel, s32* capacity, s32* sector) {
    assert(channel == 0 || channel == 1);
    if (probes[channel] == 0) {
        *capacity = 64;
        *sector = SaveSlot::BlockSize;
    }
    return probes[channel];
}

extern "C" s32 CARDGetStatus(s32 channel, s32 number, Status* result) {
    assert(channel == 1 && number == 23);
    if (statusResult == 0) {
        *result = metadata;
    }
    return statusResult;
}
} // namespace MemoryCards

static u8 banner[0xC00], images[3][0x400], colors[4][0x200];
static TextureHeader headers[4];
static TextureClut cluts[4];
static TextureEntry entries[4];
static TexturePalette palette;
static bool loaded;

extern "C" {
const char* lbl_2_data_44F0 = "Farm";
const char* lbl_2_data_44B0[] = {"Spring", "Summer", "Fall", "Winter", "Year 5", "Year 6"};
}

void LoadTexturePalette(TexturePalette** out, const char* path) {
    assert(!loaded);
    loaded = true;
    if (std::strcmp(path, "banner_card.tpl") == 0) {
        palette.count = 1;
        palette.entries = entries;
    } else {
        assert(std::strcmp(path, "card_icon.tpl") == 0);
        palette.count = 3;
        palette.entries = entries + 1;
    }
    *out = &palette;
}

void CloseTexturePalette(TexturePalette** out) {
    assert(loaded && *out == &palette);
    *out = NULL;
    loaded = false;
}

static void checkCardChanges() {
    using namespace MemoryCards;
    u16 changes, channels;
    probes[0] = 0;  // Ready
    probes[1] = -3; // No card
    assert(DetectMemoryCardChanges(&cards, &changes, &channels));
    assert(changes == 1 && channels == 1);
    assert(cards.channels[0].present && cards.channels[0].memorySize == 64);
    assert(cards.channels[0].sectorSize == SaveSlot::BlockSize);
    probes[0] = -1; // Busy leaves presence unchanged.
    assert(!DetectMemoryCardChanges(&cards, &changes, &channels));
    assert(changes == 0 && channels == 0 && cards.channels[0].present);
    probes[0] = -3;
    probes[1] = 0;
    assert(DetectMemoryCardChanges(&cards, &changes, &channels));
    assert(changes == 3 && channels == 3);
    assert(!cards.channels[0].present && cards.channels[1].present);
    // Switching to the wrong device replaces the channel before comparisons.
    probes[1] = -2;
    assert(!DetectMemoryCardChanges(&cards, &changes, &channels));
    assert(!cards.channels[1].present && cards.channels[1].result == -2);
    Channel& slot = cards.channels[0];
    slot.present = true;
    probes[0] = -128;
    assert(ProbeMemoryCardChannel(&cards, &slot, 0) && !slot.present);
    probes[0] = -7; // Unexpected host result.
    assert(!ProbeMemoryCardChannel(&cards, &slot, 0));
    assert(slot.result == -7 && !slot.present);
}

static void checkBannerLookup() {
    using namespace MemoryCards;
    static_assert(sizeof(Status) == 0x6C, "CARDStat size");
    static_assert(offsetof(Status, commentAddr) == 0x38, "CARDStat comment offset");
    static_assert(offsetof(Status, offsetBanner) == 0x3C, "CARDStat banner offset");
    cards.channels[1].fileNo = 23;
    metadata.commentAddr = 4;
    metadata.offsetBanner = 0xFFFFFFFF;
    assert(!HasMemoryCardFileBanner(&cards, 1));
    metadata.commentAddr = 0xFFFFFFFF;
    metadata.offsetBanner = 0x44;
    assert(HasMemoryCardFileBanner(&cards, 1));
    assert(cards.channels[1].result == 0);
    statusResult = -3;
    assert(!HasMemoryCardFileBanner(&cards, 1));
    assert(cards.channels[1].result == -3);
}

void checkCardArtwork() {
    checkCardChanges();
    checkBannerLookup();
    for (int i = 0; i < 4; ++i) {
        std::memset(colors[i], i + 1, sizeof(colors[i]));
        cluts[i].data = colors[i];
        headers[i].data = i == 0 ? banner : images[i - 1];
        std::memset(headers[i].data, 0x30 + i, i == 0 ? sizeof(banner) : sizeof(images[0]));
        entries[i].image = &headers[i];
        entries[i].clut = &cluts[i];
    }
    SaveDataManager file;
    file.cardStatus = {};
    file.cardStatus.bannerFormat = 0xFA;
    std::memset(file.buffer, 0xAB, SaveSlot::BlockSize);
    assert(BuildSaveCardArtwork(&file, 3) == 1 && !loaded);
    assert(file.cardStatus.bannerFormat == 0xFD);
    assert(file.cardStatus.commentAddr == 4 && file.cardStatus.iconAddr == 0x44);
    assert(file.cardStatus.iconSpeed == 0x2A && file.cardStatus.iconFormat == 0x15);
    assert(file.buffer[3] == 0xAB && file.buffer[0x1C44] == 0xAB);
    assert(std::memcmp(file.buffer + 4, "Farm", 5) == 0);
    assert(std::memcmp(file.buffer + 0x24, "Winter", 7) == 0);
    assert(std::memcmp(file.buffer + 0x44, banner, sizeof(banner)) == 0);
    assert(std::memcmp(file.buffer + 0xC44, colors[0], sizeof(colors[0])) == 0);
    assert(std::memcmp(file.buffer + 0xE44, images, sizeof(images)) == 0);
    // The game copies the last icon's palette for all three frames.
    assert(std::memcmp(file.buffer + 0x1A44, colors[3], sizeof(colors[3])) == 0);
}
