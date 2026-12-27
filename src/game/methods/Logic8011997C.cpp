#include "game/DialogueProfile.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

inline DialogueProfile::~DialogueProfile() {}
inline GiftPreferences::~GiftPreferences() {}

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
extern void* gRuntimeState;
u32 GetChildSkillAbility(const void* stats, s32 index);
#endif
u32 GetChildArtInterestPercent();
u32 GetChildScholarshipInterestPercent();
void MarkGreeted(ResidentSave* resident);
}

static inline u32 RandomThreshold(const u32& low, const u32& high) {
    u32 start = low;
    return start + NextRandom() % (high - start + 1);
}

#ifdef AWL_HOST
static inline s32 ChildMode() { return SavedResident(gSaveGame, kChildActor)->taskType; }
static inline u8 ChildMood() { return SavedResident(gSaveGame, kChildActor)->mood; }
static inline u8 HasRoomEvent() { return gRuntimeState->field576; }
static inline u32 MusicAbility() { return GetChildSkillAbility(&gSaveGame->childStats, ChildStats::Music); }
#else
static inline s32 ChildMode() {
    return (s32)Field<u8>(SavedResident(gSaveGame, kChildActor), 6);
}

static inline u8 HasRoomEvent() {
    return Field<u8>(gRuntimeState, 0x576);
}
#define ChildMood() Field<u8>(SavedResident(gSaveGame, kChildActor), 7)
#define MusicAbility() GetChildSkillAbility(&Field<u8>(gSaveGame, 0x14A68), 3)
#endif

#define TRAIT_MESSAGE(yes, no)                                                                     \
    do {                                                                                           \
        if (trait >= RandomThreshold(45, 55)) {                                                    \
            result = SelectChildMessage(yes, message, reply);                                      \
        } else {                                                                                   \
            result = SelectChildMessage(no, message, reply);                                       \
        }                                                                                          \
    } while (0)

extern "C" s32 SelectChildGreeting(s32* message, s32* reply) {
    u32 affinity;
    s32 result;
    u32 trait;

    result = -1;
    affinity = ChildMood();
    trait = (DialogueProfile(kChildActor).Chance() -
             DialogueProfile(kChildActor).OtherChance() + 100) / 2;

    if (HasRoomEvent() || ChildMode() == 1) {
        switch (roomActors->FirstCondition()) {
        case 1:
            if (HasRoomEvent()) {
                result = SelectChildMessage(301, message, reply);
            } else if (affinity <= RandomThreshold(20, 30)) {
                TRAIT_MESSAGE(302, 303);
            } else if (GetChildArtInterestPercent() >= RandomThreshold(60, 70)) {
                TRAIT_MESSAGE(304, 305);
            } else {
                TRAIT_MESSAGE(306, 307);
            }
            goto done;
        case 2:
            if (HasRoomEvent()) {
                result = SelectChildMessage(308, message, reply);
            } else if (affinity <= RandomThreshold(20, 30)) {
                TRAIT_MESSAGE(309, 310);
            } else {
                TRAIT_MESSAGE(311, 312);
            }
            goto done;
        case 4:
            if (HasRoomEvent()) {
                result = SelectChildMessage(313, message, reply);
            } else if (affinity <= RandomThreshold(20, 30)) {
                TRAIT_MESSAGE(314, 315);
            } else if (GetChildArtInterestPercent() >= RandomThreshold(60, 70)) {
                TRAIT_MESSAGE(316, 317);
            } else {
                TRAIT_MESSAGE(318, 319);
            }
            goto done;
        case 3:
            if (HasRoomEvent()) {
                result = SelectChildMessage(320, message, reply);
            } else if (affinity <= RandomThreshold(20, 30)) {
                TRAIT_MESSAGE(321, 322);
            } else if (GetChildScholarshipInterestPercent() >= RandomThreshold(60, 70)) {
                TRAIT_MESSAGE(323, 324);
            } else {
                TRAIT_MESSAGE(325, 326);
            }
            goto done;
        case 5:
            if (HasRoomEvent()) {
                result = SelectChildMessage(334, message, reply);
            } else if (affinity <= RandomThreshold(20, 30)) {
                TRAIT_MESSAGE(335, 336);
            } else if (GetChildScholarshipInterestPercent() >= RandomThreshold(60, 70)) {
                TRAIT_MESSAGE(337, 338);
            } else {
                TRAIT_MESSAGE(339, 340);
            }
            goto done;
        case 6:
            if (MusicAbility() >= RandomThreshold(750, 850)) {
                result = SelectChildMessage(341, message, reply);
            } else if (MusicAbility() >= RandomThreshold(250, 350)) {
                result = SelectChildMessage(342, message, reply);
            } else {
                result = SelectChildMessage(343, message, reply);
            }
            goto done;
        case 7:
            if (HasRoomEvent()) {
                result = SelectChildMessage(327, message, reply);
            } else if (affinity <= RandomThreshold(20, 30)) {
                TRAIT_MESSAGE(328, 329);
            } else if (ResidentProfileValue(SavedResident(gSaveGame, kChildActor), 0) >=
                       RandomThreshold(50, 100)) {
                TRAIT_MESSAGE(330, 331);
            } else {
                TRAIT_MESSAGE(332, 333);
            }
            goto done;
        default:
            if (ChildMode() == 1) {
                TRAIT_MESSAGE(407, 408);
            }
            break;
        }
    }

    // Special room responses skip this greeting. The default room can still select one.
#ifdef AWL_HOST
    if (!SavedResident(gSaveGame, kChildActor)->greeted) {
#else
    if (!Field<u8>(SavedResident(gSaveGame, kChildActor), 13)) {
#endif
        if (gClock->Hour() >= 4 && gClock->Hour() < 12) {
            if (GreetingChance(DialogueProfile(kChildActor)) >= RandomThreshold(30, 50)) {
                if (!gClock->Season() && !gClock->Day()) {
                    result = SelectChildMessage(0, message, reply);
                } else {
                    result = SelectChildMessage(1, message, reply);
                }
            } else if ((s32)RandomThreshold(0, 100) <= 40) {
                if (!gClock->Season() && !gClock->Day()) {
                    result = SelectChildMessage(0, message, reply);
                } else {
                    result = SelectChildMessage(1, message, reply);
                }
            } else {
                result = SelectChildMessage(2, message, reply);
            }
        } else {
            result = SelectChildMessage(2, message, reply);
        }
        MarkGreeted(SavedResident(gSaveGame, kChildActor));
    }

done:
    return result;
}

#undef TRAIT_MESSAGE

extern "C" s32 SelectChildShopOrGiftDialogue(s32* message, s32* reply) {
    s32 item;
    u32 affinity;
    s32 result;
    u32 trait;
    result = -1;
#ifdef AWL_HOST
    item = gSaveGame->player.item;
#else
    item = Field<s32>(gSaveGame, 0x11CC4);
#endif
    affinity = ChildMood();
    trait = (DialogueProfile(kChildActor).Chance() -
             DialogueProfile(kChildActor).OtherChance() + 100) / 2;
    childDialogueBlocked = 0;

    // Repeated checks take independent random draws, including the higher threshold after a miss.
#ifdef AWL_HOST
    if (gRuntimeState->field3F1) {
#else
    if (Field<u8>(gRuntimeState, 0x3F1)) {
#endif
        if (trait >= RandomThreshold(80, 90)) {
            if (affinity >= RandomThreshold(75, 85)) {
                result = SelectChildMessage(3, message, reply);
            } else if (affinity >= RandomThreshold(20, 30)) {
                result = SelectChildMessage(4, message, reply);
            } else if (trait >= RandomThreshold(0, 30)) {
                if (affinity >= RandomThreshold(20, 30)) {
                    result = SelectChildMessage(5, message, reply);
                } else if (affinity >= RandomThreshold(75, 85)) {
                    result = SelectChildMessage(6, message, reply);
                } else {
                    result = SelectChildMessage(7, message, reply);
                }
            } else if (trait >= RandomThreshold(20, 30)) {
                if (affinity >= RandomThreshold(20, 30)) {
                    result = SelectChildMessage(5, message, reply);
                } else if (affinity >= RandomThreshold(75, 85)) {
                    result = SelectChildMessage(6, message, reply);
                } else {
                    result = SelectChildMessage(7, message, reply);
                }
            } else if (affinity >= RandomThreshold(20, 30)) {
                result = SelectChildMessage(7, message, reply);
            } else {
                result = SelectChildMessage(8, message, reply);
            }
        } else if (trait >= RandomThreshold(20, 30)) {
            if (affinity >= RandomThreshold(20, 30)) {
                result = SelectChildMessage(5, message, reply);
            } else if (affinity >= RandomThreshold(75, 85)) {
                result = SelectChildMessage(6, message, reply);
            } else {
                result = SelectChildMessage(7, message, reply);
            }
        } else if (affinity >= RandomThreshold(20, 30)) {
            result = SelectChildMessage(7, message, reply);
        } else {
            result = SelectChildMessage(8, message, reply);
        }
    } else if (item) {
        if (GiftPreferences(kChildActor).FirstList(item) != 0 ||
            GiftPreferences(kChildActor).ThirdList(item) != 0) {
            if (trait >= RandomThreshold(45, 55)) {
                result = SelectChildMessage(9, message, reply);
            } else {
                result = SelectChildMessage(10, message, reply);
            }
        } else if (GiftPreferences(kChildActor).SecondList(item) != 0 ||
                   GiftPreferences(kChildActor).FourthList(item) != 0) {
            if (trait >= RandomThreshold(45, 55)) {
                result = SelectChildMessage(11, message, reply);
            } else {
                result = SelectChildMessage(12, message, reply);
            }
            if (result != -1) {
                childDialogueBlocked = 1;
            }
        }
    }
    return result;
}

extern "C" s32 SelectChildAffinityDialogue(s32* message, s32* reply) {
    const u32 affinity = ChildMood();
    const u32 trait = (DialogueProfile(kChildActor).Chance() -
                       DialogueProfile(kChildActor).OtherChance() + 100) / 2;
    if (childDialogueBlocked) {
        return -1;
    }

    if (affinity >= RandomThreshold(20, 30)) {
        if (trait >= RandomThreshold(45, 55)) {
            return SelectChildMessage(272, message, reply);
        }
        return SelectChildMessage(273, message, reply);
    }
    if (trait >= RandomThreshold(45, 55)) {
        return SelectChildMessage(274, message, reply);
    }
    return SelectChildMessage(275, message, reply);
}
