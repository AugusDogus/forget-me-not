#include "game/Field.h"
#include "dolphin/mtx.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifdef AWL_HOST
Affection* GetSavedPartnerAffection(SaveGame* save, s32 index) { return &save->partnerAffection[index]; }
Vec* GetSavedActorDirection(SaveGame* save, s32 actor) { return &save->directions[actor]; }
Vec* GetSavedActorPosition(SaveGame* save, s32 actor) { return &save->positions[actor]; }
#else
void* GetSavedPartnerAffection(void* save, s32 index) {
    return static_cast<u8*>(save) + index * 0x20 + 0x14AF0;
}

Vec* GetSavedActorDirection(void* save, s32 actor) {
    return &Field<Vec>(static_cast<u8*>(save) + actor * sizeof(Vec), 0x29F84);
}

Vec* GetSavedActorPosition(void* save, s32 actor) {
    return &Field<Vec>(static_cast<u8*>(save) + actor * sizeof(Vec), 0x29C78);
}
#endif
}
