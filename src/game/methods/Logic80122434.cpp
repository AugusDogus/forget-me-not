#include "game/DialogueProfile.h"
#include "game/Field.h"
#include "game/Random.h"
#include "game/RoomActors.h"

inline DialogueProfile::~DialogueProfile() {}

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern "C" void* gSaveGame;
#endif

static inline u32 RandomThreshold(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

// The caller uses HasChildPreferredResident to confirm that at least one resident qualifies.
extern "C" s32 PickChildPreferredResident(u32 threshold) {
    s32 choices[39];
    s32 actor;
    u32 count = 0;
    for (actor = 2; actor < 39; ++actor) {
#ifdef AWL_HOST
        if (actor != gSaveGame->spouse &&
#else
        if (actor != Field<s32>(gSaveGame, 0x27E54) &&
#endif
            ResidentProfileValue(SavedResident(gSaveGame, kChildActor), actor) >= threshold) {
            choices[count++] = actor;
        }
    }
    return choices[RandomThreshold(1, count) - 1];
}

extern "C" bool UseHighChildGreetingResponse() {
    if (GreetingChance(DialogueProfile(kChildActor)) >= 75) {
        if ((DialogueProfile(kChildActor).Chance() -
             DialogueProfile(kChildActor).OtherChance() + 100) / 2 >= 75) {
            return (s32)RandomThreshold(0, 100) < 50;
        }
        return true;
    }
    return false;
}

extern "C" bool UseLowChildGreetingResponse() {
    if (GreetingChance(DialogueProfile(kChildActor)) <= 10) {
        if ((DialogueProfile(kChildActor).Chance() -
             DialogueProfile(kChildActor).OtherChance() + 100) / 2 <= 10) {
            return (s32)RandomThreshold(0, 100) < 50;
        }
        return true;
    }
    return false;
}

extern "C" bool UseModerateChildGreetingResponse() {
    if (GreetingChance(DialogueProfile(kChildActor)) >= 50) {
        if ((DialogueProfile(kChildActor).Chance() -
             DialogueProfile(kChildActor).OtherChance() + 100) / 2 >= 50) {
            return (s32)RandomThreshold(0, 100) < 50;
        }
        return true;
    }
    return false;
}
