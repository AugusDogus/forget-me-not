#include "game/Barn.h"
#include "game/Scene.h"
#include "game/MapWorld.h"
#include "game/ScreenEffect.h"
#include "game/FieldEvent.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SaveGame BarnSave;
#else
struct BarnSave {
    u8 field00[0x123D0];
    Barn barn;
    u8 field124A4[0x27E60 - 0x124A4];
    u8 livestock[0x29C78 - 0x27E60];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};
#endif

struct BarnPlacement {
    s32 room;
    Vec position;
    Vec direction;
    s32 flags;
};

static const Vec pasturePositions[8] = {
    {185.0f, 0.0f, 132.0f}, {190.0f, 0.0f, 130.0f},
    {184.0f, 0.0f, 146.0f}, {189.0f, 0.0f, 142.0f},
    {198.0f, 0.0f, 147.0f}, {203.0f, 0.0f, 146.0f},
    {203.0f, 0.0f, 139.0f}, {202.0f, 0.0f, 133.0f},
};

extern "C" {
#ifdef AWL_HOST
Barn* GetEventBarn(SaveGame*);
#else
extern BarnSave* gSaveGame;
#endif
extern SceneController* gSceneController;
extern void* gAnimalActors;
extern GXColor lbl_8034CD90;
s32 FindCalfId(void*);
s32 GetActorIdForAnimal(void*, s32);
void MoveAnimalToBarnStall(Barn*, s32);

static inline Barn* GetBarn(BarnSave* save) {
#ifdef AWL_HOST
    return GetEventBarn(save);
#else
    return &save->barn;
#endif
}

static inline void* GetActors() {
    return gAnimalActors;
}

static inline MapWorld* GetWorld() {
    return gMapWorld;
}

static inline s32 CurrentRoom() {
    return gSceneController->currentMode;
}

void RelocateBarnLivestock(FieldActor80* self) {
    BarnSave* save = gSaveGame;
    Barn* barn = GetBarn(save);
    void* actors = GetActors();
    MapWorld* map = GetWorld();
#ifdef AWL_HOST
    s32 excluded = FindCalfId(&save->animals);
#else
    s32 excluded = FindCalfId(save->livestock);
#endif
    s32 room = CurrentRoom();
    for (s32 id = 49; id <= 56; ++id) {
        u32 slot = barn->Find(id);
        if (slot == 0xFFFFFFFFu || excluded == id || save->rooms[id] == 8)
            continue;
        if (room == 1) {
            if (barn->Enabled(barn->Find(id)))
                continue;
            Vec point = pasturePositions[id - 49];
            point.y = map->GroundHeight(&point);
            BarnPlacement placement = {room, point, save->directions[id]};
            FieldEvent message(GetActorIdForAnimal(actors, id), 31, self->id, &placement);
            message.Send();
        } else {
            MoveAnimalToBarnStall(barn, id);
        }
    }
    gScreenEffects->fade.Start(lbl_8034CD90, 0.5f, false, false);
}
}
