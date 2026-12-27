#include "game/GameTime.h"

#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/LivestockRecord.h"
#include "game/SaveGame.h"
#else
struct AnimalRecord {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    GameTime birthday;
    GameTime created;

    virtual u8 Sick() const = 0;
    virtual u8 State() const = 0;
};
#endif

enum LivestockKind { MilkCow0 = 1, MilkCow1 = 7, MilkCow2 = 13, MilkCow3 = 19, Sheep = 24 };

extern "C" {
void QueueLivestockPalette(s32 slot, s32 kind, u8 alternate, s32 sheepForm, u8 extra);
u8 IsSheepWoolReady(const void*);
#ifdef AWL_HOST
bool HasPartialSheepWool(CompanionData*);
s32 ShouldUseCowCalvingModel(Livestock*);
#else
bool HasPartialSheepWool(u8*);
s32 ShouldUseCowCalvingModel(u8*);
AnimalRecord* FindAnimalRecord(void*, s32);
u8* FindLivestockRecordById(void*, s32, s32);
u8* FindCowRecordById(void*, s32);
extern u8* gSaveGame;
#endif

void QueueBarnAnimalPalettes() {
#ifdef AWL_HOST
    AnimalData* records = &gSaveGame->animals;
#else
    void* records = gSaveGame + 0x27E60;
#endif
    AnimalRecord* record;
    s32 id;
    s32 kind;
    // Only sheep consume this argument. Retail leaves it unset when a milk
    // cow is the first occupied slot. Give host builds a defined value.
#ifdef __MWERKS__
    s32 sheepForm;
#else
    s32 sheepForm = 1;
#endif
    u8 extra = 0;

    for (u32 slot = 0; slot < 8; ++slot) {
        id = slot + 0x31;
        record = FindAnimalRecord(records, id);
        if (!record) {
            continue;
        }
        kind = record->kind;
        switch (kind) {
        case Sheep: {
#ifdef AWL_HOST
            CompanionData* sheep = static_cast<CompanionData*>(record);
#else
            u8* sheep = FindLivestockRecordById(records, Sheep, id);
#endif
            if (HasPartialSheepWool(sheep)) {
                sheepForm = 1;
            } else if (IsSheepWoolReady(sheep)) {
                sheepForm = 2;
            } else {
                sheepForm = 0;
            }
            break;
        }
        case MilkCow0:
        case MilkCow1:
        case MilkCow2:
        case MilkCow3:
#ifdef AWL_HOST
            if (ShouldUseCowCalvingModel(static_cast<Livestock*>(record))) {
#else
            if (static_cast<u8>(ShouldUseCowCalvingModel(FindCowRecordById(records, id)))) {
#endif
                extra = 1;
            } else {
                extra = 0;
            }
            break;
        default:
            extra = 0;
            sheepForm = 1;
            break;
        }
        QueueLivestockPalette(id - 0x31, kind, record->State(), sheepForm, extra);
    }
}
}
