#include "game/Field.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

s32 GetResidentLocationListIndex(s32 actor) {
    enum ActorVariant {
        Actor1Early = 1,
        Actor1Late = 2,
        Actor2Default = 3,
        Actor2Spouse = 4,
        Actor3Default = 5,
        Actor3Spouse = 6,
        Actor4Default = 7,
        Actor4Spouse = 8,
        Actor9Early = 13,
        Actor9Late = 14,
        Actor13Early = 18,
        Actor13Middle = 19,
        Actor13Late = 20,
        Actor16Early = 23,
        Actor16Late = 24,
        Actor17Early = 25,
        Actor17Late = 26,
        Actor31Early = 40,
        Actor31Late = 41,
    };

#ifdef AWL_HOST
    const bool spouse = actor == gSaveGame->spouse;
#else
    const bool spouse = actor == Field<s32>(gSaveGame, 0x27E54);
#endif
    const s32 chapter = gClock->Chapter();
    const bool second = chapter >= 1;
    const bool third = chapter >= 2;
    const bool fourth = chapter >= 3;

    switch (actor) {
    case 1:
        return third ? Actor1Late : Actor1Early;
    case 2:
        return spouse ? Actor2Spouse : Actor2Default;
    case 3:
        return spouse ? Actor3Spouse : Actor3Default;
    case 4:
        return spouse ? Actor4Spouse : Actor4Default;
    case 5:
        return 9;
    case 6:
        return 10;
    case 7:
        return 11;
    case 8:
        return 12;
    case 9:
        return third ? Actor9Late : Actor9Early;
    case 10:
        return 15;
    case 11:
        return 16;
    case 12:
        return 17;
    case 13:
        if (third) {
            return fourth ? Actor13Late : Actor13Middle;
        }
        return Actor13Early;
    case 14:
        return 21;
    case 15:
        return 22;
    case 16:
        return fourth ? Actor16Late : Actor16Early;
    case 17:
        return second ? Actor17Late : Actor17Early;
    case 18:
        return 27;
    case 19:
        return 28;
    case 20:
        return 29;
    case 21:
        return 30;
    case 22:
        return 31;
    case 23:
        return 32;
    case 24:
        return 33;
    case 25:
        return 34;
    case 26:
        return 35;
    case 27:
        return 36;
    case 28:
        return 37;
    case 29:
        return 38;
    case 30:
        return 39;
    case 31:
        return second ? Actor31Late : Actor31Early;
    case 35:
        return 42;
    case 36:
        return 43;
    default:
        return 0;
    }
}
}
