#include "game/Directions.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SaveGame ActorPositions;
#else
struct ActorPositions {
    u8 unknown[0x29C78];
    Vec positions[34];
};
#endif

extern "C" {
f32 GetCharacterEyeHeight(s32);
#ifndef AWL_HOST
extern ActorPositions* gSaveGame;
#endif

void GetResidentLookAtPoint(void*, Vec* point, s32 actor) {
    ActorPositions* save = gSaveGame;
    RoomActors* actors = roomActors;
    *point = origin;
    if (actor == 26 && actors->Check26_15()) {
        point->y = 0.32f;
    } else if ((actor == 8 && actors->Check8_14()) || (actor == 20 && actors->Check20_12()) ||
               (actor == 14 && actors->Check14_14()) || (actor == 17 && actors->Check17_14())) {
        point->y = 0.62f;
    } else {
        point->y = GetCharacterEyeHeight(actor) - 0.18f;
    }
    PSVECAdd(&save->positions[actor], point, point);
}
}
