#include "game/Field.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
#include "game/MapResources.h"
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif

static inline void SelectSpouseRoom(s32& room, s32 spouse, s32 base) {
    switch (spouse) {
    case 3:
        room = base;
        break;
    case 4:
        room = base + 1;
        break;
    case 2:
        room = base + 2;
        break;
    }
}

extern "C" s32 ResolveRoomVariant(s32 room) {
#ifdef AWL_HOST
    // Collision and model archives select the same chapter and farm upgrades.
    room = MapResources::RoomVariant(room);
    if (!gSaveGame->flag299AD) {
        s32 spouse = gSaveGame->spouse;
#else
    s32 chapter = gClock->Chapter();
    switch (room) {
    case 3:
        switch (chapter) {
        default:
        case 0:
            room = 3;
            break;
        case 1:
            room = 45;
            break;
        case 2:
            room = 46;
            break;
        case 3:
        case 4:
        case 5:
            room = 47;
            break;
        }
        break;
    case 4:
        switch (chapter) {
        default:
        case 0:
        case 1:
        case 2:
            room = 4;
            break;
        case 3:
        case 4:
        case 5:
            room = 48;
            break;
        }
        break;
    case 5:
        switch (chapter) {
        default:
        case 0:
        case 1:
        case 2:
            room = 5;
            break;
        case 3:
        case 4:
        case 5:
            room = 49;
            break;
        }
        break;
    case 7:
        if (Field<bool>(gSaveGame, 0x299A6)) {
            room = 50;
        }
        break;
    case 10:
        if (Field<bool>(gSaveGame, 0x299A5)) {
            room = 51;
        }
        break;
    case 13:
        if (Field<bool>(gSaveGame, 0x299AE)) {
            room = 52;
        }
        break;
    case 40:
        switch (chapter) {
        default:
            room = 40;
            break;
        case 1:
            room = 77;
            break;
        case 2:
            room = 78;
            break;
        case 3:
            room = 79;
            break;
        case 4:
            room = 80;
            break;
        case 5:
            room = 81;
            break;
        }
        break;
    }

    void* save = gSaveGame;
    if (!Field<bool>(save, 0x299AD)) {
        s32 spouse = Field<s32>(save, 0x27E54);
#endif
        switch (room) {
        case 45:
            SelectSpouseRoom(room, spouse, 53);
            break;
        case 46:
            SelectSpouseRoom(room, spouse, 56);
            break;
        case 47:
            SelectSpouseRoom(room, spouse, 59);
            break;
        case 4:
            SelectSpouseRoom(room, spouse, 62);
            break;
        case 48:
            SelectSpouseRoom(room, spouse, 65);
            break;
        case 5:
            SelectSpouseRoom(room, spouse, 68);
            break;
        case 49:
            SelectSpouseRoom(room, spouse, 71);
            break;
        case 6:
            SelectSpouseRoom(room, spouse, 74);
            break;
        }
    }
    return room;
}
