#include "game/Directions.h"
#include "game/RoomActors.h"

struct ActorPositions {
    u8 unknown[0x29C78];
    Vec positions[34];
};

extern "C" {
f32 GetCharacterEyeHeight(s32);
extern ActorPositions* gSaveGame;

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
