#include "dolphin/types.h"

struct RoomMaskList {
    void* vtable;
    s32 count;
    u16 masks[4];

    static inline bool Before(const u16& a, const u16& b, bool descending) {
        return descending ? a > b : b > a;
    }

    static inline void Swap(u16& a, u16& b) {
        u16 tmp = a;
        a = b;
        b = tmp;
    }
};

extern "C" void SortHybridMaskRange(RoomMaskList* list, u32 first, u32 last, bool descending) {
    u32 size = last - first + 1;
    if (size <= 1) {
        return;
    }
    if (size <= 5) {
        for (u32 i = first, end = last - 1; i <= end; ++i) {
            u16& a = list->masks[i];
            for (u32 j = i + 1; j <= last; ++j) {
                u16& b = list->masks[j];
                if (RoomMaskList::Before(b, a, descending)) {
                    RoomMaskList::Swap(a, b);
                }
            }
        }
        return;
    }

    u16 pivot = list->masks[size / 2 + first];
    u32 left = first;
    u32 right = last;
    for (;;) {
        while (RoomMaskList::Before(list->masks[left], static_cast<u16>(pivot), descending)) {
            ++left;
        }
        while (RoomMaskList::Before(static_cast<u16>(pivot), list->masks[right], descending)) {
            --right;
        }
        if (left >= right) {
            break;
        }
        RoomMaskList::Swap(list->masks[left], list->masks[right]);
        ++left;
        --right;
    }
    if (left > first) {
        SortHybridMaskRange(list, first, left - 1, descending);
    }
    if (left < last) {
        SortHybridMaskRange(list, left, last, descending);
    }
}
