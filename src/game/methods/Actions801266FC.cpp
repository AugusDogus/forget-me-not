#include "game/Field.h"
#include "game/RoomActors.h"

extern "C" {
ResidentSave* FindSavedResident(void*, s32);
extern void* gSaveGame;

s32 GetEventResidentAffinity(s32 actor) {
    return Field<u8>(FindSavedResident(gSaveGame, actor), 7);
}

bool MatchesEventResidentSchedule(u32 actor, u32 expected) {
    return expected == Field<u8>(FindSavedResident(gSaveGame, actor), 0x24);
}
}
