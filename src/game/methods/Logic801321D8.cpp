#ifdef AWL_HOST
#include "game/SaveGame.h"

extern "C" {
void MarkGrassFieldClearing(void*);
extern void* gFieldManager;

void FinishFacilityUpgrade(UpgradeOrder* self) {
    switch (self->state) {
    case 0: gSaveGame->facility1 = true; break;
    case 1: gSaveGame->facility2 = true; break;
    case 2:
        gSaveGame->facility0 = true;
        MarkGrassFieldClearing(gFieldManager);
        break;
    case 3: gSaveGame->facility3 = true; break;
    }
    self->state = 5;
    self->count = 0;
    self->active = false;
}
}
#else
#include "game/Field.h"

extern "C" {
void MarkGrassFieldClearing(void*);
extern void* gSaveGame;
extern void* gFieldManager;

void FinishFacilityUpgrade(void* self) {
    void* save = gSaveGame;
    switch (Field<s32>(self, 8)) {
    case 0:
        Field<bool>(save, 0x299A5) = true;
        break;
    case 1:
        Field<bool>(save, 0x299A6) = true;
        break;
    case 2:
        Field<bool>(save, 0x299A4) = true;
        MarkGrassFieldClearing(gFieldManager);
        break;
    case 3:
        Field<bool>(save, 0x299A7) = true;
        break;
    }
    Field<s32>(self, 8) = 5;
    Field<s16>(self, 0xC) = 0;
    Field<bool>(self, 0xE) = false;
}
}
#endif
