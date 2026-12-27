#include "game/Field.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
extern void* gAnimalActors;
#ifndef AWL_HOST
extern u8* gSaveGame;
void* FindAnimalRecord(void* animals, s32 id);
#endif
extern s32 lbl_802C0450[37];
s32 GetAnimalIdForActor(void* table, s32 id);
}

#ifdef AWL_HOST
static inline s32 CarriedAnimalKind(SaveGame* save, s32 carried) {
    s32 id = GetAnimalIdForActor(gAnimalActors, carried);
    return FindAnimalRecord(&save->animals, id)->Variant();
}
#else
static inline s32 CarriedAnimalKind(u8* save, s32 carried) {
    s32 id = GetAnimalIdForActor(gAnimalActors, carried);
    return Field<s32>(FindAnimalRecord(save + 0x27E60, id), 4);
}
#endif

extern "C" u8 HasHeldItemAndCarriedActor() {
#ifdef AWL_HOST
    SaveGame* save = gSaveGame;
    if (save->player.item != 0) {
        s32 carried = save->player.carried;
#else
    u8* save = gSaveGame;
    if (Field<s32>(save, 0x11CC4) != 0) {
        s32 carried = Field<s32>(save, 0x11CC8);
#endif
        switch (carried) {
        case 2:
        case 56:
        case 57:
        case 58:
        case 59:
        case 60:
            return 1;
        case 48:
        case 49:
        case 50:
        case 51:
        case 52:
        case 53:
        case 54:
        case 55:
            switch (CarriedAnimalKind(save, carried)) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
                return 1;
            default:
                return 0;
            }
        default:
            return 0;
        }
    }
    return 0;
}

extern "C" s32 FindResidentDialogueAsset(s32 actor) {
    s32 index;
    s32 result = -1;
#ifdef AWL_HOST
    if (actor != gSaveGame->spouse) {
#else
    if (actor != Field<s32>(gSaveGame, 0x27E54)) {
#endif
        index = 1;
    } else {
        index = 5;
    }
    for (; index < 37; ++index) {
        if (actor == lbl_802C0450[index]) {
            result = index;
            break;
        }
    }
    return result;
}

extern "C" u8 HasHeldItemOrCarriedAnimal() {
#ifdef AWL_HOST
    SaveGame* save = gSaveGame;
    if (save->player.item == 0) {
        s32 carried = save->player.carried;
#else
    u8* save = gSaveGame;
    if (Field<s32>(save, 0x11CC4) == 0) {
        s32 carried = Field<s32>(save, 0x11CC8);
#endif
        switch (carried) {
        case 56:
        case 57:
        case 58:
        case 59:
        case 60:
            return 1;
        case 48:
        case 49:
        case 50:
        case 51:
        case 52:
        case 53:
        case 54:
        case 55:
            switch (CarriedAnimalKind(save, carried)) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
                return 1;
            case 5:
                break;
            }
            break;
        }
        return 0;
    }
    return 1;
}
