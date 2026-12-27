#include "game/Field.h"

#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/LivestockRecord.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

typedef CompanionData SheepData;
typedef RuntimeState ModelFlags;
#else
struct AnimalData;

struct AnimalRecord {
    s32 kind;
};

struct SheepData {
    u8 field00[0x164];
    s32 form;
};

struct ModelFlags {
    u8 field00[0x55B];
    u8 changed[65];
};
#endif

extern "C" {
u8 IsSheepWoolReady(const SheepData*);
#ifdef AWL_HOST
s32 IsCowReadyToGrow(Livestock*);
u32 AdvanceCowGrowthStage(Livestock*);
#else
s32 IsCowReadyToGrow(AnimalRecord*);
s32 AdvanceCowGrowthStage(s32*);
AnimalRecord* FindAnimalRecord(AnimalData*, s32);
SheepData* FindLivestockRecordById(AnimalData*, s32, s32);
AnimalRecord* FindCowRecordById(AnimalData*, s32);
extern ModelFlags* gRuntimeState;
extern u8* gSaveGame;
#endif

void UpdateBarnAnimalModelForms() {
    AnimalData* records;
    ModelFlags* flags;
    s32 id;
    u32 slot;

    flags = gRuntimeState;
#ifdef AWL_HOST
    records = &gSaveGame->animals;
#else
    AnimalRecord* animal;
    records = &Field<AnimalData>(gSaveGame, 0x27E60);
#endif
    for (slot = 0; slot < 8; ++slot) {
        id = slot + 0x31;
        AnimalRecord* record = FindAnimalRecord(records, id);
        if (!record) {
            continue;
        }
        switch (record->kind) {
        case 2:
        case 3:
        case 8:
        case 9:
        case 14:
        case 15:
        case 20:
        case 21: {
#ifdef AWL_HOST
            Livestock* animal = static_cast<Livestock*>(record);
            if (IsCowReadyToGrow(animal)) {
                AdvanceCowGrowthStage(animal);
                flags->modelChanged[slot] = 1;
            }
#else
            animal = FindCowRecordById(records, id);
            u8 ready = IsCowReadyToGrow(animal);
            if (ready) {
                AdvanceCowGrowthStage(&animal->kind);
                flags->changed[id] = 1;
            }
#endif
            break;
        }
        case 24: {
#ifdef AWL_HOST
            SheepData* sheep = static_cast<SheepData*>(record);
#else
            SheepData* sheep = FindLivestockRecordById(records, 24, id);
#endif
            if (IsSheepWoolReady(sheep) && sheep->form != 2) {
                sheep->form = 2;
#ifdef AWL_HOST
                flags->modelChanged[slot] = 1;
#else
                flags->changed[id] = 1;
#endif
            }
            break;
        }
        }
    }
}
}
