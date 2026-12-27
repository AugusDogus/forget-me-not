#include "game/ToolRack.h"
#include "game/Item.h"
#include "game/Rucksack.h"

extern const s32 basicTools[ToolRack::Count] = {
    1262, 1260, 1278, 1276, 1254, 1253, 1255, 1246, 1247, 1248, 1249,
    1250, 1266, 1267, 1272, 1270, 1263, 1261, 1275, 1274, 1256, 1257,
};

extern const s32 upgradedTools[ToolRack::Count] = {
    1265, 1260, 1278, 1277, 1258, 1253, 1259, 1246, 1251, 1252, 1249,
    1250, 1266, 1267, 1273, 1271, 1263, 1264, 1275, 1274, 1256, 1257,
};

#if defined(__MWERKS__)
#define MASK_DATA __declspec(section ".sdata2")
#else
#define MASK_DATA
#endif

MASK_DATA extern const u8 registeredMask;
MASK_DATA extern const u8 activeMask;
MASK_DATA extern const u8 upgradeMask;

s32 ToolRack::Item(s32 slot) const {
    if (slot < 0 || slot >= Count) {
        return NoItem;
    }
    if (Upgraded(slot)) {
        return upgradedTools[slot];
    }
    return basicTools[slot];
}

// After an upgrade both IDs still refer to the same tool slot.
inline bool ToolRack::Recognizes(s32 item) const {
    for (s32 i = 0; i < Count; ++i) {
        if (item == Item(i)) {
            return true;
        }
        if (Upgraded(i) && item == basicTools[i]) {
            return true;
        }
    }
    return false;
}

inline s32 ToolRack::Find(s32 item) const {
    for (s32 i = 0; i < Count; ++i) {
        if (item == Item(i)) {
            return i;
        }
        if (Upgraded(i) && item == basicTools[i]) {
            return i;
        }
    }
    return -1;
}

s32 ToolRack::UpgradedItem(s32 item) const {
    if (Recognizes(item)) {
        return upgradedTools[Find(item)];
    }
    return NoItem;
}

bool ToolRack::Active(s32 slot) const {
    if (slot < 0 || slot >= Count) {
        return false;
    }
    return flags[slot] & 1;
}

bool ToolRack::HasItem(s32 item) const {
    if (Recognizes(item)) {
        return Active(Find(item));
    }
    return false;
}

bool ToolRack::Registered(s32 slot) const {
    if (slot < 0 || slot >= Count) {
        return false;
    }
    return (flags[slot] >> 7) & 1;
}

bool ToolRack::Upgraded(s32 slot) const {
    if (slot < 0 || slot >= Count) {
        return false;
    }
    return (flags[slot] & 0x10) != 0;
}

inline void ToolRack::RegisterSlot(s32 slot) {
    if (slot < 0 || slot >= Count) {
        return;
    }
    flags[slot] |= registeredMask;
}

void ToolRack::Register(s32 item) {
    if (Recognizes(item)) {
        RegisterSlot(Find(item));
    }
}

void ToolRack::Activate(s32 slot) {
    if (slot < 0 || slot >= Count) {
        return;
    }
    RegisterSlot(slot);
    flags[slot] |= activeMask;
}

void ToolRack::ActivateItem(s32 item) {
    if (Recognizes(item)) {
        Activate(Find(item));
    }
}

void ToolRack::Deactivate(s32 slot) {
    if (slot < 0 || slot >= Count) {
        return;
    }
    flags[slot] &= ~1;
}

void ToolRack::UpdateUpgrades() {
    for (s32 i = 0; i < Count; ++i) {
        if (HasTool(Item(i)) && (flags[i] & 0x80)) {
            flags[i] |= upgradeMask;
        }
    }
}

void ToolRack::ClearUpgrades() {
    for (s32 i = 0; i < Count; ++i) {
        s32 item = Item(i);
        if (!HasTool(item) && Recognizes(item)) {
            flags[i] &= ~0x10;
        }
    }
}

MASK_DATA const u8 registeredMask = 0x80;
MASK_DATA const u8 activeMask = 1;
MASK_DATA const u8 upgradeMask = 0x10;
