#include <cassert>
#include <cstddef>
#include <new>
#include "game/Barn.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/MapCondition.h"
#include "game/ObjectBoxStorage.h"
#include "game/RoomActors.h"
#include "game/Storage.h"
#include "game/ToolRack.h"

extern void* gSaveGame;
static_assert(sizeof(Barn::Stall) == 24, "stall stride");
static_assert(sizeof(Barn) == 0xD4, "offset of the following feed stock");
static_assert(offsetof(Barn::Stall, feed) == 16, "stall feed offset");

static s32 animalType;
extern "C" const s32* FindAnimalRecord(void* data, s32 animal) {
    assert(data == static_cast<u8*>(gSaveGame) + 0x27E60);
    assert(animal >= 39 && animal < 47);
    return &animalType;
}

extern "C" f32 PSVECSquareDistance(const Vec* a, const Vec* b) {
    f32 x = a->x - b->x;
    f32 y = a->y - b->y;
    f32 z = a->z - b->z;
    return x * x + y * y + z * z;
}

static void barn(u8* save) {
    Barn& stalls = *new (save + 0x123D0) Barn();
    for (u32 i = 0; i < 8; ++i) {
        stalls.stalls[i].Reset();
        assert(stalls.Empty(i));
    }
    assert(!stalls.HasAnyFeed() && stalls.NearestFed(stalls.Position(0)) == -1);
    for (u32 i = 0; i < 8; ++i) {
        assert(stalls.Nearest(stalls.Position(i)) == s32(i));
        animalType = i % 2 == 0 ? 23 : 24;
        stalls.Assign(i, 39 + i);
        assert(stalls.Find(39 + i) == s32(i));
        assert(stalls.Animal(i) == s32(39 + i) && !stalls.Empty(i));
        assert(stalls.HasSpace(i) && !stalls.HasFeed(i));
        bool two = i % 2 == 0;
        assert(MapCondition(0x46 + i) == two && MapCondition(0x4E + i) == !two);
        stalls.SetFeed(i, 0, 1);
        assert(stalls.HasSpace(i) == two);
        assert(MapCondition(0x2F + 2 * i) == two && MapCondition(0x3E + i) == !two);
        assert(!MapCondition(0x2E + 2 * i));
        stalls.SetFeed(i, 1, 2);
        assert(MapCondition(0x2E + 2 * i) == two);
        assert(!stalls.HasSpace(i) && stalls.HasFeed(i) && stalls.HasAnyFeed());
        assert(stalls.NearestFed(stalls.Position(i)) == s32(i));
        stalls.ClearFeed(i, 0);
        assert(stalls.HasFeed(i) == two);
        assert(Barn::DoubleFeedId(i, 1) == 225 + 3 * s32(i));
        assert(Barn::SingleFeedId(i, 0) == 226 + 3 * s32(i));
    }
    assert(Barn::DoubleFeedId(8, 0) == -1 && Barn::SingleFeedId(0, 1) == -1);
    for (u32 mask = 0; mask < 256; ++mask) {
        for (u32 i = 0; i < 8; ++i) {
            stalls.SetEnabled(i, (mask >> i) & 1);
        }
        for (u32 i = 0; i < 8; ++i) {
            const bool active = (mask & (1 << i)) != 0;
            const bool previous = i >= 2 && (mask & (1 << (i - 2))) != 0;
            assert(MapCondition(0x56 + 3 * i) == (active || previous));
            assert(MapCondition(0x57 + 3 * i) == active);
            assert(MapCondition(0x58 + 3 * i) == active);
        }
        assert(MapCondition(0x6E) == ((mask & 0x40) != 0));
        assert(MapCondition(0x71) == ((mask & 0x80) != 0));
    }
    stalls.Remove(40);
    assert(stalls.Find(40) == -1 && stalls.Empty(1));
    stalls.Assign(1, 66);
    assert(stalls.Mode(1) == 3 && !stalls.HasFeed(1));

    FeedStock& stock = *new (save + 0x124A4) FeedStock();
    const s32 amounts[] = {-1, 0, 1, 8000, 8001, 16000, 16001};
    for (s32 amount : amounts) {
        stock.amount = amount;
        u32 level = amount <= 0 ? 0 : amount <= 8000 ? 3 : amount <= 16000 ? 2 : 1;
        for (u32 i = 0; i < 4; ++i) {
            assert(MapCondition(0x82 + i) == (level == i));
        }
    }
}

static void toolConditions(u8* save) {
    ToolRack& tools = *new (save + 0x1550) ToolRack();
    const s32 ids[] = {
        1270, 1271, 1272, 1273, 1246, 1247, 1251, 1248, 1252, 1249, 1250,
        1253, 1254, 1258, 1255, 1259, 1256, 1257, 1260, 1261, 1264, 1262,
        1265, 1263, 1278, 1274, 1275, 1276, 1277, 1266, 1267,
    };
    for (s32 i = 0; i < ToolRack::Count; ++i) {
        s32 basic = tools.Item(i);
        s32 upgraded = tools.UpgradedItem(basic);
        for (s32 upgrade = 0; upgrade < 2; ++upgrade) {
            tools.flags[i] = upgrade ? 0x11 : 1;
            for (u32 j = 0; j < sizeof(ids) / sizeof(ids[0]); ++j) {
                assert(MapCondition(0xA2 + j) == (ids[j] == basic || (upgrade && ids[j] == upgraded)));
            }
        }
        tools.flags[i] = 0;
    }
}

static void checkState(u32 state) {
    for (u32 i = 0; i < 6; ++i) {
        assert(MapCondition(0x91 + i) == (state == i));
    }
}

static void inventory() {
    // The box and stock start at offsets divisible by eight. This second
    // buffer also satisfies the native ABI on hosts with 64-bit pointers.
    alignas(8) static u8 data[0x15000];
    void* old = gSaveGame;
    gSaveGame = data;
    Stock* stock = new (data + 0x11248) Stock();
    assert(MapCondition(0x8B));
    stock->quantities[30] = 1;
    assert(!MapCondition(0x8B));
    stock->~Stock();

    ItemSlot items[330] = {};
    auto* box = new (data + 0x14A8) ObjectBoxStorage();
    box->capacity = 330;
    box->limit = 99;
    box->entries = items;
    s16 milk = 0, eggs = 0;
    for (s16 i = 1; i <= LastItem; ++i) {
        if (itemTable[i].category == 19) {
            milk = i;
        }
        if (itemTable[i].category == 29) {
            eggs = i;
        }
    }
    assert(milk && eggs);
    checkState(0);
    items[329] = {milk, 9, 0};
    checkState(1);
    items[17] = {eggs, 10, 0};
    checkState(4);
    items[329].quantity = 10;
    checkState(2);
    items[329].quantity = 1;
    items[17].quantity = 1;
    for (s32 i = 0; i < 8; ++i) {
        items[i] = {1, 1, 0};
    }
    checkState(3);
    for (s32 i = 0; i < 30; ++i) {
        items[i] = {milk, 1, 0};
    }
    checkState(5);
    box->~ObjectBoxStorage();
    gSaveGame = old;
}

static void set(PackedArray& flags, u32 index, u32 value) {
    PackedValue entry = flags[index];
    entry.value = value;
}

static void flagsAndChapters(u8* save) {
    u8 mainBits[48] = {}, otherBits[48] = {}, indexedBits[2] = {};
    auto* flags = new (save + 0x120A4) PackedArray(1, sizeof(mainBits), mainBits, 0);
    auto* other = new (save + 0x1213C) PackedArray(1, sizeof(otherBits), otherBits, 0);
    auto* indexed = new (save + 0x14AD4) PackedArray(1, sizeof(indexedBits), indexedBits, 0);
    auto* supplies = new (save + 0x118B4) AnimalSupplies();
    for (u32 i = 0; i < 16; ++i) {
        indexed->Clear();
        set(*indexed, i, 1);
        for (u32 j = 0; j < 16; ++j) {
            assert(MapCondition(0x11 + j) == (i == j));
        }
    }
    assert(!MapCondition(4) && !MapCondition(0x2A) && !MapCondition(0x8C));
    set(*flags, 0x160, 1);
    assert(MapCondition(4) && !MapCondition(0x2A));
    set(*other, 0x138, 1);
    assert(!MapCondition(4) && MapCondition(0x2A));
    set(*flags, 0x161, 1);
    assert(MapCondition(0x29));
    set(*flags, 0x135, 1);
    assert(MapCondition(0x88) && MapCondition(0x8A));
    // Only the 32-bit ABI can naturally align both original offsets at once.
    if (alignof(Stock) == 4) {
        auto* stock = new (save + 0x11248) Stock();
        assert(MapCondition(0x8C));
        stock->quantities[444] = 1;
        assert(!MapCondition(0x8C));
        stock->~Stock();
    }
    for (u32 chapter = 0; chapter < 6; ++chapter) {
        gClock->Set(chapter, 0, 0, 0, 0, 0, 0);
        for (u32 bit = 0; bit < 2; ++bit) {
            set(*flags, 0x170, bit);
            for (u32 id = 0xE5; id <= 0xEC; ++id) {
                bool early = chapter == 0 || bit != 0;
                assert(MapCondition(id) == ((id == 0xE5 || id == 0xE7) ? !early : early));
            }
        }
    }
    assert(!MapCondition(0x8D));
    supplies->counts[1] = -1;
    assert(!MapCondition(0x8D));
    supplies->counts[2] = 1;
    assert(MapCondition(0x8D));
    indexed->~PackedArray();
    other->~PackedArray();
    flags->~PackedArray();
}

static void residents(u8* save) {
    Field<s32>(save, 0x27E54) = 2;
    SavedResident(save, 1)->field00[6] = 1;
    SavedResident(save, 2)->field00[6] = 0;
    gClock->Set(0, 0, 0, 0, 0, 0, 0);
    assert(MapCondition(2) && !MapCondition(3) && !MapCondition(0x10));
    gClock->Set(1, 0, 0, 0, 0, 0, 0);
    assert(!MapCondition(2) && MapCondition(3) && MapCondition(0x28));
    SavedResident(save, 2)->field00[6] = 1;
    assert(!MapCondition(3) && !MapCondition(0x28));
    Resident people[7] = {};
    const s32 ids[] = {3, 27, 1, 2, 4, 5, 36};
    for (u32 i = 0; i < 7; ++i) {
        people[i].room = i == 6 ? 24 : 18;
        roomActors->residents[RoomActors::Slot(ids[i])] = &people[i];
        for (u32 threshold = 1; threshold <= 4; ++threshold) {
            assert(MapCondition(0xD0 + threshold) == (i >= threshold + 1));
        }
        for (u32 j = 0; j < 4; ++j) {
            assert(MapCondition(0xF0 + j) == (bool(j & 1) == (i == 6)));
        }
    }
    assert(MapCondition(0xFD));
    *roomActors = RoomActors();
}

void testMap() {
    u8* save = static_cast<u8*>(gSaveGame);
    barn(save);
    toolConditions(save);
    inventory();
    flagsAndChapters(save);
    residents(save);
    for (int bit = 0; bit <= 1; ++bit) {
        Field<bool>(save, 0x299AB) = bit;
        Field<bool>(save, 0x299A7) = bit;
        Field<bool>(save, 0x299AF) = bit;
        Field<s8>(save, 0x11A09) = bit;
        Field<s8>(save, 0x11A08) = 0;
        assert(MapCondition(1) == bit && MapCondition(0x27) == bit);
        assert(MapCondition(0x9E) == bit && MapCondition(0xA1) != bit);
        assert(MapCondition(0x7B) == bit && MapCondition(0x7E) != bit);
    }
    for (u32 id = 0; id <= 0x122; ++id) {
        if ((id >= 1 && id <= 4) || (id >= 0x10 && id <= 0x20) ||
            (id >= 0x27 && id <= 0x2A) || (id >= 0x2E && id <= 0x6E) ||
            id == 0x71 || id == 0x7B || id == 0x7E || (id >= 0x82 && id <= 0x85) ||
            id == 0x88 || (id >= 0x8A && id <= 0x8D) || (id >= 0x91 && id <= 0x96) ||
            id == 0x9E || (id >= 0xA1 && id <= 0xC0) || (id >= 0xD1 && id <= 0xD4) ||
            (id >= 0xE5 && id <= 0xEC) || (id >= 0xF0 && id <= 0xF3) || id == 0xFD) {
            continue;
        }
        bool disabled = id == 0x6F || id == 0x70 || id == 0x79 || id == 0x7A ||
                        id == 0x7D || id == 0x81 || id >= 0x11D;
        assert(MapCondition(id) == !disabled);
    }
    assert(MapCondition(0x123) && MapCondition(0xFFFFFFFF));
}
