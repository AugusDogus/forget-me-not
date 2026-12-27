#include "game/Field.h"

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

extern "C" {
u8 IsSheepWoolReady(const SheepData*);
s32 IsCowReadyToGrow(AnimalRecord*);
s32 AdvanceCowGrowthStage(s32*);
AnimalRecord* FindAnimalRecord(AnimalData*, s32);
SheepData* FindLivestockRecordById(AnimalData*, s32, s32);
AnimalRecord* FindCowRecordById(AnimalData*, s32);
extern ModelFlags* gRuntimeState;
extern u8* gSaveGame;

void UpdateBarnAnimalModelForms() {
    AnimalData* records;
    ModelFlags* flags;
    s32 id;
    u32 slot;
    AnimalRecord* animal;

    flags = gRuntimeState;
    records = &Field<AnimalData>(gSaveGame, 0x27E60);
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
            animal = FindCowRecordById(records, id);
            u8 ready = IsCowReadyToGrow(animal);
            if (ready) {
                AdvanceCowGrowthStage(&animal->kind);
                flags->changed[id] = 1;
            }
            break;
        }
        case 24: {
            SheepData* sheep = FindLivestockRecordById(records, 24, id);
            if (IsSheepWoolReady(sheep) && sheep->form != 2) {
                sheep->form = 2;
                flags->changed[id] = 1;
            }
            break;
        }
        }
    }
}
}
