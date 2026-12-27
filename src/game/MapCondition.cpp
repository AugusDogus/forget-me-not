#include "game/MapCondition.h"
#include "game/Barn.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/ObjectBoxStorage.h"
#include "game/PackedArray.h"
#include "game/RoomActors.h"
#include "game/Storage.h"
#include "game/ToolRack.h"

extern void* gSaveGame;

Vec mapDirections[4] = {axisNorth, axisSouth, axisWest, axisEast};

static inline bool Flag(void* save, u32 offset, u32 index) {
    bool value = (u8)(Field<PackedArray>(save, offset).Get(index) != 0);
    return value;
}

// Only nonempty slots count toward the 10 and 30 slot thresholds.
// Item categories 19 and 29 instead use the sums of their quantities.
static inline u32 InventoryState(u8* save) {
    u32 occupied;
    u32 category19;
    u32 category29;
    const ObjectBoxStorage& inventory = *reinterpret_cast<ObjectBoxStorage*>(save + 0x14A8);
    u32 i;
    occupied = category19 = category29 = 0;
    i = 0;
    for (; i < inventory.Capacity(); ++i) {
        s32 item;
        s32 quantity;
        inventory.Read(&item, &quantity, i);
        if (item != NoItem) {
            ++occupied;
            switch (itemTable[item].category) {
            case 19:
                category19 += quantity;
                break;
            case 29:
                category29 += quantity;
                break;
            }
        }
    }
    if (occupied == 0) {
        return 0;
    }
    if (occupied >= 30) {
        return 5;
    }
    if (category19 >= 10) {
        return 2;
    }
    if (category29 >= 10) {
        return 4;
    }
    if (occupied < 10 && category19 >= 1) {
        return 1;
    }
    return 3;
}

static inline s32 ResidentsInRoom18(const RoomActors& actors) {
    s32 count = 0;
    for (s32 actor = 1; actor < 39; ++actor) {
        switch (actor) {
        case 3:
        case 27:
            continue;
        }
        if (actors.InRoom(actor, 18)) {
            ++count;
        }
    }
    return count;
}

// Conditions used by map objects, collision surfaces and room variants.
// Missing IDs take the default true path, including IDs above 0x122.
bool MapCondition(u32 id) {
    u8* save = static_cast<u8*>(gSaveGame);
    switch (id) {
    case 0x01:
        return Field<bool>(save, 0x299AB);
    case 0x02: {
        u8 result = true;
        if (gClock->Chapter() != 0 && (s32)SavedResident(save, 1)->field00[6] == 1) {
            result = false;
        }
        return (u8)(result != 0);
    }
    case 0x03: {
        u8 result = false;
        if (gClock->Chapter() != 0) {
            if ((s32)SavedResident(save, Field<s32>(save, 0x27E54))->field00[6] != 1) {
                result = true;
            }
        }
        return (u8)(result != 0);
    }
    case 0x04: {
        bool result = false;
        u8 set = Field<PackedArray>(save + 0x12000, 0xA4).Get(0x160) != 0;
        if (set && !Flag(save, 0x1213C, 0x138)) {
            result = true;
        }
        return result;
    }
    case 0x05:
        return true;
    case 0x06:
        return true;
    case 0x09:
        return true;
    case 0x0A:
        return true;
    case 0x0B:
        return true;
    case 0x0C:
        return true;
    case 0x0D:
        return true;
    case 0x10:
        return (s8)SavedResident(save, 1)->field00[6] != 1;
    case 0x11:
        return Flag(save, 0x14AD4, 0x0);
    case 0x12:
        return Flag(save, 0x14AD4, 0x1);
    case 0x13:
        return Flag(save, 0x14AD4, 0x2);
    case 0x14:
        return Flag(save, 0x14AD4, 0x3);
    case 0x15:
        return Flag(save, 0x14AD4, 0x4);
    case 0x16:
        return Flag(save, 0x14AD4, 0x5);
    case 0x17:
        return Flag(save, 0x14AD4, 0x6);
    case 0x18:
        return Flag(save, 0x14AD4, 0x7);
    case 0x19:
        return Flag(save, 0x14AD4, 0x8);
    case 0x1A:
        return Flag(save, 0x14AD4, 0x9);
    case 0x1B:
        return Flag(save, 0x14AD4, 0xA);
    case 0x1C:
        return Flag(save, 0x14AD4, 0xB);
    case 0x1D:
        return Flag(save, 0x14AD4, 0xC);
    case 0x1E:
        return Flag(save, 0x14AD4, 0xD);
    case 0x1F:
        return Flag(save, 0x14AD4, 0xE);
    case 0x20:
        return Flag(save, 0x14AD4, 0xF);
    case 0x21:
        return true;
    case 0x22:
        return true;
    case 0x23:
        return true;
    case 0x24:
        return true;
    case 0x27:
        return Field<bool>(save, 0x299AB);
    case 0x28: {
        u8 result = true;
        if (gClock->Chapter() != 0 && (s32)SavedResident(save, Field<s32>(save, 0x27E54))->field00[6] == 1) {
            result = false;
        }
        return (u8)(result != 0);
    }
    case 0x29:
        return Flag(save, 0x120A4, 0x161);
    case 0x2A: {
        bool result = false;
        u8 set = Field<PackedArray>(save + 0x12000, 0xA4).Get(0x160) != 0;
        if (set && Flag(save, 0x1213C, 0x138)) {
            result = true;
        }
        return result;
    }
    case 0x2B:
        return true;
    case 0x2E: {
        bool result = false;
        if (MapCondition(0x46) && Field<Barn>(save, 0x123D0).Feed(0, 1) != 0) {
            result = true;
        }
        return result;
    }
    case 0x2F: {
        bool result = false;
        if (MapCondition(0x46) && Field<Barn>(save, 0x123D0).Feed(0, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x30: {
        bool result = false;
        if (MapCondition(0x47) && Field<Barn>(save, 0x123D0).Feed(1, 1) != 0) {
            result = true;
        }
        return result;
    }
    case 0x31: {
        bool result = false;
        if (MapCondition(0x47) && Field<Barn>(save, 0x123D0).Feed(1, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x32: {
        bool result = false;
        if (MapCondition(0x48) && Field<Barn>(save, 0x123D0).Feed(2, 1) != 0) {
            result = true;
        }
        return result;
    }
    case 0x33: {
        bool result = false;
        if (MapCondition(0x48) && Field<Barn>(save, 0x123D0).Feed(2, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x34: {
        bool result = false;
        if (MapCondition(0x49) && Field<Barn>(save, 0x123D0).Feed(3, 1) != 0) {
            result = true;
        }
        return result;
    }
    case 0x35: {
        bool result = false;
        if (MapCondition(0x49) && Field<Barn>(save, 0x123D0).Feed(3, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x36: {
        bool result = false;
        if (MapCondition(0x4A) && Field<Barn>(save, 0x123D0).Feed(4, 1) != 0) {
            result = true;
        }
        return result;
    }
    case 0x37: {
        bool result = false;
        if (MapCondition(0x4A) && Field<Barn>(save, 0x123D0).Feed(4, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x38: {
        bool result = false;
        if (MapCondition(0x4B) && Field<Barn>(save, 0x123D0).Feed(5, 1) != 0) {
            result = true;
        }
        return result;
    }
    case 0x39: {
        bool result = false;
        if (MapCondition(0x4B) && Field<Barn>(save, 0x123D0).Feed(5, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x3A: {
        bool result = false;
        if (MapCondition(0x4C) && Field<Barn>(save, 0x123D0).Feed(6, 1) != 0) {
            result = true;
        }
        return result;
    }
    case 0x3B: {
        bool result = false;
        if (MapCondition(0x4C) && Field<Barn>(save, 0x123D0).Feed(6, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x3C: {
        bool result = false;
        if (MapCondition(0x4D) && Field<Barn>(save, 0x123D0).Feed(7, 1) != 0) {
            result = true;
        }
        return result;
    }
    case 0x3D: {
        bool result = false;
        if (MapCondition(0x4D) && Field<Barn>(save, 0x123D0).Feed(7, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x3E: {
        bool result = false;
        if (MapCondition(0x4E) && Field<Barn>(save, 0x123D0).Feed(0, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x3F: {
        bool result = false;
        if (MapCondition(0x4F) && Field<Barn>(save, 0x123D0).Feed(1, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x40: {
        bool result = false;
        if (MapCondition(0x50) && Field<Barn>(save, 0x123D0).Feed(2, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x41: {
        bool result = false;
        if (MapCondition(0x51) && Field<Barn>(save, 0x123D0).Feed(3, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x42: {
        bool result = false;
        if (MapCondition(0x52) && Field<Barn>(save, 0x123D0).Feed(4, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x43: {
        bool result = false;
        if (MapCondition(0x53) && Field<Barn>(save, 0x123D0).Feed(5, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x44: {
        bool result = false;
        if (MapCondition(0x54) && Field<Barn>(save, 0x123D0).Feed(6, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x45: {
        bool result = false;
        if (MapCondition(0x55) && Field<Barn>(save, 0x123D0).Feed(7, 0) != 0) {
            result = true;
        }
        return result;
    }
    case 0x46:
        return Field<Barn>(save, 0x123D0).Mode(0) == 0;
    case 0x47:
        return Field<Barn>(save, 0x123D0).Mode(1) == 0;
    case 0x48:
        return Field<Barn>(save, 0x123D0).Mode(2) == 0;
    case 0x49:
        return Field<Barn>(save, 0x123D0).Mode(3) == 0;
    case 0x4A:
        return Field<Barn>(save, 0x123D0).Mode(4) == 0;
    case 0x4B:
        return Field<Barn>(save, 0x123D0).Mode(5) == 0;
    case 0x4C:
        return Field<Barn>(save, 0x123D0).Mode(6) == 0;
    case 0x4D:
        return Field<Barn>(save, 0x123D0).Mode(7) == 0;
    case 0x4E:
        return Field<Barn>(save, 0x123D0).Mode(0) == 1;
    case 0x4F:
        return Field<Barn>(save, 0x123D0).Mode(1) == 1;
    case 0x50:
        return Field<Barn>(save, 0x123D0).Mode(2) == 1;
    case 0x51:
        return Field<Barn>(save, 0x123D0).Mode(3) == 1;
    case 0x52:
        return Field<Barn>(save, 0x123D0).Mode(4) == 1;
    case 0x53:
        return Field<Barn>(save, 0x123D0).Mode(5) == 1;
    case 0x54:
        return Field<Barn>(save, 0x123D0).Mode(6) == 1;
    case 0x55:
        return Field<Barn>(save, 0x123D0).Mode(7) == 1;
    // Some pairs intentionally check the same stall twice in the retail code.
    case 0x56: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(0) || slots.Enabled(0);
    }
    case 0x57: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(0) || slots.Enabled(0);
    }
    case 0x58: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(0) || slots.Enabled(0);
    }
    case 0x59: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(1) || slots.Enabled(1);
    }
    case 0x5A: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(1) || slots.Enabled(1);
    }
    case 0x5B: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(1) || slots.Enabled(1);
    }
    case 0x5C: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(0) || slots.Enabled(2);
    }
    case 0x5D: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(2) || slots.Enabled(2);
    }
    case 0x5E: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(2) || slots.Enabled(2);
    }
    case 0x5F: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(1) || slots.Enabled(3);
    }
    case 0x60: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(3) || slots.Enabled(3);
    }
    case 0x61: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(3) || slots.Enabled(3);
    }
    case 0x62: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(2) || slots.Enabled(4);
    }
    case 0x63: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(4) || slots.Enabled(4);
    }
    case 0x64: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(4) || slots.Enabled(4);
    }
    case 0x65: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(3) || slots.Enabled(5);
    }
    case 0x66: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(5) || slots.Enabled(5);
    }
    case 0x67: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(5) || slots.Enabled(5);
    }
    case 0x68: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(4) || slots.Enabled(6);
    }
    case 0x69: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(6) || slots.Enabled(6);
    }
    case 0x6A: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(6) || slots.Enabled(6);
    }
    case 0x6B: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(5) || slots.Enabled(7);
    }
    case 0x6C: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(7) || slots.Enabled(7);
    }
    case 0x6D: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(7) || slots.Enabled(7);
    }
    case 0x6E: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(6) || slots.Enabled(6);
    }
    case 0x6F:
        return false;
    case 0x70:
        return false;
    case 0x71: {
        const Barn& slots = Field<Barn>(save, 0x123D0);
        return slots.Enabled(7) || slots.Enabled(7);
    }
    case 0x72:
        return true;
    case 0x73:
        return true;
    case 0x74:
        return true;
    case 0x75:
        return true;
    case 0x76:
        return true;
    case 0x79:
        return false;
    case 0x7A:
        return false;
    case 0x7B:
        return Field<s8>(save, 0x11A08) != Field<s8>(save, 0x11A09);
    case 0x7C:
        return true;
    case 0x7D:
        return false;
    case 0x7E:
        return Field<s8>(save, 0x11A08) == Field<s8>(save, 0x11A09);
    case 0x81:
        return false;
    case 0x82:
        return Field<FeedStock>(save, 0x124A4).Level() == 3;
    case 0x83:
        return Field<FeedStock>(save, 0x124A4).Level() == 0;
    case 0x84:
        return Field<FeedStock>(save, 0x124A4).Level() == 1;
    case 0x85:
        return Field<FeedStock>(save, 0x124A4).Level() == 2;
    case 0x88:
        return Flag(save, 0x120A4, 0x135);
    case 0x89:
        return true;
    case 0x8A:
        return Flag(save, 0x120A4, 0x135);
    case 0x8B:
        return !Field<Stock>(save, 0x11248).HasProducts();
    case 0x8C: {
        bool result = false;
        u8 set = Field<PackedArray>(save + 0x12000, 0xA4).Get(0x135) != 0;
        if (set && !Field<Stock>(save, 0x11248).HasCrops()) {
            result = true;
        }
        return result;
    }
    case 0x8D:
        return !Field<AnimalSupplies>(save, 0x118B4).Empty();
    case 0x8E:
        return true;
    case 0x8F:
        return true;
    case 0x90:
        return true;
    case 0x91:
        return InventoryState(save) == 0;
    case 0x92:
        return InventoryState(save) == 1;
    case 0x93:
        return InventoryState(save) == 2;
    case 0x94:
        return InventoryState(save) == 3;
    case 0x95:
        return InventoryState(save) == 4;
    case 0x96:
        return InventoryState(save) == 5;
    case 0x99:
        return true;
    case 0x9A:
        return true;
    case 0x9B:
        return true;
    case 0x9E:
        return Field<bool>(save, 0x299A7);
    case 0x9F:
        return true;
    case 0xA0:
        return true;
    case 0xA1:
        return !Field<bool>(save, 0x299AF);
    case 0xA2:
        return Field<ToolRack>(save, 0x1550).HasItem(1270);
    case 0xA3:
        return Field<ToolRack>(save, 0x1550).HasItem(1271);
    case 0xA4:
        return Field<ToolRack>(save, 0x1550).HasItem(1272);
    case 0xA5:
        return Field<ToolRack>(save, 0x1550).HasItem(1273);
    case 0xA6:
        return Field<ToolRack>(save, 0x1550).HasItem(1246);
    case 0xA7:
        return Field<ToolRack>(save, 0x1550).HasItem(1247);
    case 0xA8:
        return Field<ToolRack>(save, 0x1550).HasItem(1251);
    case 0xA9:
        return Field<ToolRack>(save, 0x1550).HasItem(1248);
    case 0xAA:
        return Field<ToolRack>(save, 0x1550).HasItem(1252);
    case 0xAB:
        return Field<ToolRack>(save, 0x1550).HasItem(1249);
    case 0xAC:
        return Field<ToolRack>(save, 0x1550).HasItem(1250);
    case 0xAD:
        return Field<ToolRack>(save, 0x1550).HasItem(1253);
    case 0xAE:
        return Field<ToolRack>(save, 0x1550).HasItem(1254);
    case 0xAF:
        return Field<ToolRack>(save, 0x1550).HasItem(1258);
    case 0xB0:
        return Field<ToolRack>(save, 0x1550).HasItem(1255);
    case 0xB1:
        return Field<ToolRack>(save, 0x1550).HasItem(1259);
    case 0xB2:
        return Field<ToolRack>(save, 0x1550).HasItem(1256);
    case 0xB3:
        return Field<ToolRack>(save, 0x1550).HasItem(1257);
    case 0xB4:
        return Field<ToolRack>(save, 0x1550).HasItem(1260);
    case 0xB5:
        return Field<ToolRack>(save, 0x1550).HasItem(1261);
    case 0xB6:
        return Field<ToolRack>(save, 0x1550).HasItem(1264);
    case 0xB7:
        return Field<ToolRack>(save, 0x1550).HasItem(1262);
    case 0xB8:
        return Field<ToolRack>(save, 0x1550).HasItem(1265);
    case 0xB9:
        return Field<ToolRack>(save, 0x1550).HasItem(1263);
    case 0xBA:
        return Field<ToolRack>(save, 0x1550).HasItem(1278);
    case 0xBB:
        return Field<ToolRack>(save, 0x1550).HasItem(1274);
    case 0xBC:
        return Field<ToolRack>(save, 0x1550).HasItem(1275);
    case 0xBD:
        return Field<ToolRack>(save, 0x1550).HasItem(1276);
    case 0xBE:
        return Field<ToolRack>(save, 0x1550).HasItem(1277);
    case 0xBF:
        return Field<ToolRack>(save, 0x1550).HasItem(1266);
    case 0xC0:
        return Field<ToolRack>(save, 0x1550).HasItem(1267);
    case 0xC5:
        return true;
    case 0xCE:
        return true;
    case 0xD1:
        return ResidentsInRoom18(*roomActors) >= 1;
    case 0xD2:
        return ResidentsInRoom18(*roomActors) >= 2;
    case 0xD3:
        return ResidentsInRoom18(*roomActors) >= 3;
    case 0xD4:
        return ResidentsInRoom18(*roomActors) >= 4;
    case 0xD5:
        return true;
    case 0xD8:
        return true;
    case 0xDB:
        return true;
    case 0xDC:
        return true;
    case 0xE1:
        return true;
    case 0xE2:
        return true;
    case 0xE5: {
        bool result = false;
        if (gClock->Chapter() != 0 && !Flag(save, 0x120A4, 0x170)) {
            result = true;
        }
        return result;
    }
    case 0xE6: {
        bool result = true;
        if (gClock->Chapter() != 0 && !Flag(save, 0x120A4, 0x170)) {
            result = false;
        }
        return result;
    }
    case 0xE7: {
        bool result = false;
        if (gClock->Chapter() != 0 && !Flag(save, 0x120A4, 0x170)) {
            result = true;
        }
        return result;
    }
    case 0xE8: {
        bool result = true;
        if (gClock->Chapter() != 0 && !Flag(save, 0x120A4, 0x170)) {
            result = false;
        }
        return result;
    }
    case 0xE9: {
        bool result = true;
        if (gClock->Chapter() != 0 && !Flag(save, 0x120A4, 0x170)) {
            result = false;
        }
        return result;
    }
    case 0xEA: {
        bool result = true;
        if (gClock->Chapter() != 0 && !Flag(save, 0x120A4, 0x170)) {
            result = false;
        }
        return result;
    }
    case 0xEB: {
        bool result = true;
        if (gClock->Chapter() != 0 && !Flag(save, 0x120A4, 0x170)) {
            result = false;
        }
        return result;
    }
    case 0xEC: {
        bool result = true;
        if (gClock->Chapter() != 0 && !Flag(save, 0x120A4, 0x170)) {
            result = false;
        }
        return result;
    }
    case 0xED:
        return true;
    case 0xF0:
        return !roomActors->InRoom(36, 24);
    case 0xF1:
        return roomActors->InRoom(36, 24);
    case 0xF2:
        return !roomActors->InRoom(36, 24);
    case 0xF3:
        return roomActors->InRoom(36, 24);
    case 0xF4:
        return true;
    case 0xF7:
        return true;
    case 0xF8:
        return true;
    case 0xFD:
        return !roomActors->Check8_14();
    case 0xFE:
        return true;
    case 0xFF:
        return true;
    case 0x108:
        return true;
    case 0x109:
        return true;
    case 0x10A:
        return true;
    case 0x10B:
        return true;
    case 0x10E:
        return true;
    case 0x11D:
        return false;
    case 0x11E:
        return false;
    case 0x11F:
        return false;
    case 0x120:
        return false;
    case 0x121:
        return false;
    case 0x122:
        return false;
    default:
        return true;
    }
}
