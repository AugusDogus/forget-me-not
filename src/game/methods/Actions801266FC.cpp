#include "game/Field.h"
#include "game/RoomActors.h"

extern "C" {
ResidentSave* FindSavedResident(void*, s32);
extern void* gSaveGame;

s32 GetEventResidentAffinity(s32 actor) {
#ifdef AWL_HOST
    return FindSavedResident(gSaveGame, actor)->mood;
#else
    return Field<u8>(FindSavedResident(gSaveGame, actor), 7);
#endif
}

bool MatchesEventResidentSchedule(u32 actor, u32 expected) {
#ifdef AWL_HOST
    return expected == FindSavedResident(gSaveGame, actor)->dailySchedule;
#else
    return expected == Field<u8>(FindSavedResident(gSaveGame, actor), 0x24);
#endif
}
}
