#include "dolphin/types.h"

extern "C" s32 CountFieldCropAncestors(u16 flags) {
    s32 count = 0;
    if (!(flags & 0x8000)) {
        if (flags & 0x1000) {
            ++count;
        }
        if (flags & 0x800) {
            ++count;
        }
        if (flags & 0x400) {
            ++count;
        }
        if (flags & 0x200) {
            ++count;
        }
        if (flags & 0x100) {
            ++count;
        }
        if (flags & 0x80) {
            ++count;
        }
        if (flags & 0x40) {
            ++count;
        }
        if (flags & 0x20) {
            ++count;
        }
    }
    return count;
}

extern "C" s32 CountTreeCropAncestors(u16 flags) {
    s32 count = 0;
    if (!(flags & 0x8000)) {
        if (flags & 0x10) {
            ++count;
        }
        if (flags & 0x8) {
            ++count;
        }
        if (flags & 0x4) {
            ++count;
        }
        if (flags & 0x2) {
            ++count;
        }
        if (flags & 0x1) {
            ++count;
        }
    }
    return count;
}

extern "C" u16 GetDominantFieldCropBit(u16 flags) {
    if (!(flags & 0x8000)) {
        if (flags & 0x1000) {
            return 0x1000;
        }
        if (flags & 0x800) {
            return 0x800;
        }
        if (flags & 0x400) {
            return 0x400;
        }
        if (flags & 0x200) {
            return 0x200;
        }
        if (flags & 0x100) {
            return 0x100;
        }
        if (flags & 0x80) {
            return 0x80;
        }
        if (flags & 0x40) {
            return 0x40;
        }
        if (flags & 0x20) {
            return 0x20;
        }
    }
    return 0;
}

struct RoomMaskList {
    void* vtable;
    s32 count;
    u16 masks[4];
};

extern "C" RoomMaskList* AppendHybridMask(RoomMaskList* list, const u16& mask) {
    list->masks[list->count] = mask;
    ++list->count;
    return list;
}
