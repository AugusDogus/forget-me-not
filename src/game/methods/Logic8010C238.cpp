#include "game/Field.h"
#include "game/Directions.h"
#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/AnimalActors.h"
#include "game/BirdRecord.h"
#include "game/FieldEvent.h"
#include "game/SavedPositions.h"

extern "C" {
extern const ActorRoomChange lbl_802BFEA4, lbl_802BFEC4;
void MoveAnimalToBarnStall(Barn*, s32);
BirdData* FindBirdRecordById(AnimalData*, s32, s32);
u8 IsGameTimeUnset(const GameTime*);
s32 ResolveEventActorId(s32);
void PlaceBirdAtCoopSpawn(AnimalActors*, s32);
s32 SendActorMessage(FieldEvent*);
void RequestRestrictedMapItemDespawn();
void RemoveMapItemsInRestrictedAreas(MapItemDataManager*);

void RestoreRoomAnimalPlacements(s32 location) {
    SaveGame* save = gSaveGame;
    for (s32 id = 49; id <= 56; ++id) {
        if (save->rooms[id] == location) {
            MoveAnimalToBarnStall(&save->barn, id);
        }
    }
    for (s32 id = 57; id <= 64; ++id) {
        if (save->rooms[id] != location) {
            continue;
        }
        const BirdData* bird = FindBirdRecordById(&save->animals, 1, id);
        if (bird && bird->variant == 1 && !IsGameTimeUnset(&bird->incubationTimer)) {
            continue;
        }
        PlaceBirdAtCoopSpawn(gAnimalActors, ResolveEventActorId(id));
    }
    if (save->rooms[39] == location) {
        FieldEvent placement(ResolveEventActorId(save->dogId), ActorRoomChange::Kind, 0, &lbl_802BFEA4);
        SendActorMessage(&placement);
    }
    if (save->rooms[43] == location) {
        FieldEvent placement(ResolveEventActorId(save->catId), ActorRoomChange::Kind, 0, &lbl_802BFEC4);
        SendActorMessage(&placement);
    }
    RequestRestrictedMapItemDespawn();
    RemoveMapItemsInRestrictedAreas(&save->mapItems);
}
}
#else
struct AnimalPlacement {
    s32 field00;
    s32 type;
    const void* point;
    s32 field0C;
    s32 actor;
    s32 field14;
    s32 field18;
    void* field1C;
    Vec position;
    f32 direction;

    AnimalPlacement(s32 id, const void* target)
        : field00(0), type(31), point(target), field0C(0), actor(id), field14(-1), field18(-1),
          field1C(0), position(origin), direction(0.0f) {}

    virtual ~AnimalPlacement() {}
};

struct AnimalSave {
    u8 field00[0x2A290];
    s32 location[65];

    s32 Location(s32 index) const {
        return location[index];
    }
};

extern "C" {
extern AnimalSave* gSaveGame;
extern void* gAnimalActors;
extern void* gMapItemObjects;
extern u8 lbl_802BFEA4[32];
extern u8 lbl_802BFEC4[32];
void MoveAnimalToBarnStall(void*, s32);
u8* FindBirdRecordById(void*, s32, int);
u8 IsGameTimeUnset(void*);
s32 ResolveEventActorId(s32 actor);
void PlaceBirdAtCoopSpawn(void*, s32);
s32 SendActorMessage(AnimalPlacement*);
void RequestRestrictedMapItemDespawn(void*);
void RemoveMapItemsInRestrictedAreas(void*);

static inline u8 HasAssignment(u8* record) {
    return IsGameTimeUnset(record + 0xA0) ? 0 : 1;
}

void RestoreRoomAnimalPlacements(s32 location) {
    AnimalSave* save;
    u8* animals;
    void* manager;
    u8* records;

    save = gSaveGame;
    records = &save->field00[0x123D0];
    animals = &save->field00[0x27E60];
    manager = gAnimalActors;

    for (int id = 49; id <= 56; ++id) {
        if (location == save->Location(id)) {
            MoveAnimalToBarnStall(records, id);
        }
    }
    for (int id = 57; id <= 64; ++id) {
        if (location == save->Location(id)) {
            u8* record = FindBirdRecordById(animals, 1, id);
            if (record && Field<s32>(record, 4) == 1 && HasAssignment(record)) {
                continue;
            }
            PlaceBirdAtCoopSpawn(manager, ResolveEventActorId(id));
        }
    }

    if (location == save->Location(39)) {
        AnimalPlacement placement(ResolveEventActorId(Field<s32>(save, 0x29A60)), lbl_802BFEA4);
        SendActorMessage(&placement);
    }
    if (location == save->Location(43)) {
        AnimalPlacement placement(ResolveEventActorId(Field<s32>(save, 0x29A64)), lbl_802BFEC4);
        SendActorMessage(&placement);
    }
    RequestRestrictedMapItemDespawn(gMapItemObjects);
    RemoveMapItemsInRestrictedAreas(&save->field00[0x27E58]);
}
}
#endif
