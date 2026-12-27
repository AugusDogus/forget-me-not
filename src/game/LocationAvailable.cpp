#include "game/Location.h"
#include "game/FrameEvents.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif

bool LocationAvailable(s32 id) {
    u32 chapter = gClock->Chapter();
#ifndef AWL_HOST
    void* data = gSaveGame;
#endif
    switch (id) {
    case 0:
        return false;
    case 20:
        return chapter < 1;
    case 3:
    case 16:
    case 17:
    case 18:
    case 43:
    case 54:
    case 62:
    case 64:
    case 87:
    case 88:
    case 93:
    case 94:
    case 95:
    case 96:
    case 117:
    case 118:
    case 119:
    case 137:
        return chapter >= 1;
    case 61:
    case 92:
    case 98:
    case 127:
        return chapter >= 2;
    case 60:
        return chapter >= 3;
    case 36:
        return false;
#ifdef AWL_HOST
    case 37:
        return gSaveGame->flag299AE;
    case 56:
        return gSaveGame->facility2;
    case 58:
        return gSaveGame->facility1;
    case 77:
        return gSaveGame->calfAreaActive;
#else
    case 37:
        return Field<bool>(data, 0x299AE);
    case 56:
        return Field<bool>(data, 0x299A6);
    case 58:
        return Field<bool>(data, 0x299A5);
    case 77:
        return Field<bool>(data, 0x299AF);
#endif
    case 99:
    case 100:
    case 101:
    case 102:
    case 103:
    case 104:
    case 105:
    case 106:
        return false;
    case 115:
        return false;
    case 132:
#ifdef AWL_HOST
        return gSaveGame->facility0;
#else
        return Field<bool>(data, 0x299A4);
#endif
    case 133:
        return false;
    case 190:
    case 191:
    case 192:
    case 193:
        return false;
    default:
        return true;
    }
}
