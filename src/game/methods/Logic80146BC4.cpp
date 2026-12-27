#include "game/Field.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

static inline s32 SelectVariant(bool alternate, s32 value, s32 other) {
    if (alternate) {
        value = other;
    }
    return value;
}

s32 GetResidentHomeIndex(s32 actor) {
#ifdef AWL_HOST
    const bool spouse = actor == gSaveGame->spouse;
#else
    bool spouse = !(actor != Field<s32>(gSaveGame, 0x27E54));
#endif
    s32 chapter = gClock->Chapter();
    bool second = chapter >= 1;
    bool third = chapter >= 2;
    bool fourth = chapter >= 3;
    s32 result;
    switch (actor) {
    case 1:
        result = SelectVariant(third, 1, 2);
        break;
    case 2:
        if (spouse) {
            result = SelectVariant(fourth, 28, 29);
            break;
        }
        result = 3;
        break;
    case 3:
        if (spouse) {
            result = SelectVariant(fourth, 28, 29);
            break;
        }
        result = 24;
        break;
    case 4:
        if (spouse) {
            result = SelectVariant(fourth, 28, 29);
            break;
        }
        result = 4;
        break;
    case 5:
    case 35:
        result = 5;
        break;
    case 6:
    case 28:
        result = 6;
        break;
    case 7:
        result = 7;
        break;
    case 8:
        result = 8;
        break;
    case 9:
        result = 9;
        break;
    case 10:
        result = 10;
        break;
    case 11:
    case 12:
        result = 11;
        break;
    case 13:
        result = 12;
        break;
    case 14:
    case 15:
        result = 13;
        break;
    case 16:
        result = 14;
        break;
    case 17:
        result = SelectVariant(second, 15, 16);
        break;
    case 18:
        result = 15;
        break;
    case 19:
        result = 17;
        break;
    case 20:
        result = 18;
        break;
    case 21:
        result = 19;
        break;
    case 22:
        result = 20;
        break;
    case 23:
        result = 21;
        break;
    case 24:
    case 25:
        result = 22;
        break;
    case 26:
        result = 23;
        break;
    case 27:
        result = 24;
        break;
    case 29:
    case 30:
        result = 25;
        break;
    case 31:
        result = SelectVariant(second, 26, 27);
        break;
    case 36:
        result = 26;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}
}
