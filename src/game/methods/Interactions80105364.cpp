#include "game/Field.h"

struct ChoiceMenu;

extern "C" f32 CalculateChoiceMenuWidth(ChoiceMenu*, u32 columns) {
    return static_cast<f32>(columns * 24 + 48);
}

extern "C" f32 CalculateChoiceMenuHeight(ChoiceMenu*, u32 rows) {
    return static_cast<f32>(rows * 32);
}

#include "game/FieldActor.h"

struct EventScene;

struct EventSave {
    u8 field00[0x29C78];
    Vec positions[65];
    Vec headings[65];
};

extern "C" {
PositionedActor* FindEventSceneActor(EventScene*, s32);
extern EventSave* gSaveGame;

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
        return &gSaveGame->headings[id];
    }
    return &actor->direction;
}
}
