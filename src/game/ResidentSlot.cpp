#include "game/RoomActors.h"

struct ResidentSlot {
    s8 actor;
    s8 slot;
};

// Each search has its own copy. The last pair pads the table to a word boundary.
const ResidentSlot residentIds[34] = {
    {1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}, {6, 6},
    {7, 7}, {8, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12},
    {13, 13}, {14, 14}, {15, 15}, {16, 16}, {17, 17}, {18, 18},
    {19, 19}, {20, 20}, {21, 21}, {22, 22}, {23, 23}, {24, 24},
    {25, 25}, {26, 26}, {27, 27}, {28, 28}, {29, 29}, {30, 30},
    {31, 31}, {35, 32}, {36, 33},
};

const ResidentSlot residentSlots[34] = {
    {1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}, {6, 6},
    {7, 7}, {8, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12},
    {13, 13}, {14, 14}, {15, 15}, {16, 16}, {17, 17}, {18, 18},
    {19, 19}, {20, 20}, {21, 21}, {22, 22}, {23, 23}, {24, 24},
    {25, 25}, {26, 26}, {27, 27}, {28, 28}, {29, 29}, {30, 30},
    {31, 31}, {35, 32}, {36, 33},
};

s32 RoomActors::Slot(s32 actor) {
    return LookupSlot(actor);
}

s32 RoomActors::ActorId(s32 slot) {
    return LookupId(slot);
}

s32 RoomActors::LookupSlot(s32 actor) {
    for (u32 i = 0; i < 33; ++i) {
        if (actor == residentSlots[i].actor) {
            return residentSlots[i].slot;
        }
    }
    return 0;
}

s32 RoomActors::LookupId(s32 slot) {
    for (u32 i = 0; i < 33; ++i) {
        if (slot == residentIds[i].slot) {
            return residentIds[i].actor;
        }
    }
    return -1;
}
