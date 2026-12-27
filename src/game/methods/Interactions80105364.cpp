#include "game/Field.h"

struct ChoiceMenu;

extern "C" f32 CalculateChoiceMenuWidth(ChoiceMenu*, u32 columns) {
    return static_cast<f32>(columns * 24 + 48);
}

extern "C" f32 CalculateChoiceMenuHeight(ChoiceMenu*, u32 rows) {
    return static_cast<f32>(rows * 32);
}

#include "game/FieldActor.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "sdk/pets.h"
#endif

struct EventScene;

#ifndef AWL_HOST
struct EventSave {
    u8 field00[0x29C78];
    Vec positions[65];
    Vec headings[65];
};
#endif

extern "C" {
PositionedActor* FindEventSceneActor(EventScene*, s32);
#ifdef AWL_HOST
PlayerStatus* GetEventPlayerData(SaveGame* self) { return &self->player; }

s32 GetEventCarriedActor(const PlayerStatus* self) { return self->carried; }

s32 GetEventHeldItem(const PlayerStatus* self) { return self->item; }

ActorModel* GetEventCarriedModel(void*) { return AwlGetCarriedPetModel(); }
#else
extern EventSave* gSaveGame;
#endif

Vec* GetEventSceneActorPosition(EventScene* scene, s32 id) {
    PositionedActor* actor = FindEventSceneActor(scene, id);
    if (actor == NULL) {
        return &gSaveGame->positions[id];
    }
    return &actor->position;
}

Vec* GetEventSceneActorFacing(EventScene* scene, s32 id) {
    PositionedActor* actor = FindEventSceneActor(scene, id);
    if (actor == NULL) {
#ifdef AWL_HOST
        return &gSaveGame->directions[id];
#else
        return &gSaveGame->headings[id];
#endif
    }
    return &actor->direction;
}
}
