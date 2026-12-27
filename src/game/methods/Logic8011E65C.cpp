#include "game/DialogueProfile.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/RoomGroup.h"
#ifdef AWL_HOST
#include "game/DialogueTables.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

inline DialogueProfile::~DialogueProfile() {}

#ifdef AWL_HOST
typedef RuntimeState ChildConversation;
#else
struct ChildConversation {
    u8 unknown00[0x3F1];
    u8 field3F1;
    u8 unknown3F2[0x564 - 0x3F2];
    s32 field564;
    u8 unknown568[12];
    u8 field574;
    u8 unknown575[2];
    u8 field577;
    s32 field578;
    s32 field57C;
    s32 field580;
    s32 field584;
    s32 field588;
};
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern ChildConversation* conversation;

bool HasPreferredResident(u32 threshold);
s32 PickPreferredResident(u32 threshold);
bool HasHighChildAbility();
bool HasHighChildInterest();
s32 SelectChildEventDialogue(s32* message, s32* reply);
bool IsActorAtFarm(s32 actor);
u32 GetChildScholarshipAbilityPercent();
s32 PickStrongChildAbility();
s32 PickStrongChildInterest();
#ifndef AWL_HOST
s32 SelectChildOtherResidentLineA(s32 actor, s32* message, s32* reply);
s32 SelectChildOtherResidentLineB(s32 actor, s32* message, s32* reply);
s32 SelectChildOtherResidentLineC(s32 actor, s32* message, s32* reply);
s32 SelectChildPreferredResidentLineA(s32 actor, s32* message, s32* reply);
s32 SelectChildPreferredResidentLineB(s32 actor, s32* message, s32* reply);
#endif
}

static inline u32 RandomThreshold(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

#define TRAIT_MESSAGE(yes, no)                                                                     \
    do {                                                                                           \
        if (trait >= RandomThreshold(45, 55)) {                                                    \
            result = SelectChildMessage(yes, message, reply);                                      \
        } else {                                                                                   \
            result = SelectChildMessage(no, message, reply);                                       \
        }                                                                                          \
    } while (0)

static inline s32 CurrentActor() {
    s32 actor = conversation->field564;
    return actor;
}

static inline s32 OtherActor() {
    return conversation->field578;
}

static inline u8 HasOtherActor() {
    return conversation->field578 != -1;
}

static inline u8 HasFirstTopic() {
    return conversation->field57C >= 0;
}

static inline u8 HasSecondTopic() {
    return conversation->field580 >= 0;
}

static inline s32 ResidentRoom(s32 actor) {
#ifdef AWL_HOST
    return gSaveGame->rooms[actor];
#else
    return Field<s32[]>(gSaveGame, 0x2A290)[actor];
#endif
}

static inline void* SaveData() {
    return gSaveGame;
}

extern "C" s32 SelectChildConversationTopic(s32* message, s32* reply) {
    s32 spouse;
    u32 affinity;

    enum ResidentId { Child = kChildActor };

    ResidentId child = Child;

#ifdef AWL_HOST
    spouse = gSaveGame->spouse;
    affinity = SavedResident(gSaveGame, Child)->mood;
#else
    spouse = Field<s32>(gSaveGame, 0x27E54);
    affinity = Field<u8>(SavedResident(gSaveGame, Child), 7);
#endif
    u32 trait = (DialogueProfile(Child).Chance() - DialogueProfile(Child).OtherChance() + 100) / 2;
    s32 result;

    if (childDialogueBlocked) {
        return -1;
    }
    if (conversation->field3F1) {
        if (trait >= RandomThreshold(45, 55)) {
            if (affinity >= RandomThreshold(20, 30)) {
                result = SelectChildMessage(276, message, reply);
            } else {
                result = SelectChildMessage(277, message, reply);
            }
        } else if (affinity >= RandomThreshold(20, 30)) {
            result = SelectChildMessage(278, message, reply);
        } else {
            result = SelectChildMessage(279, message, reply);
        }
        goto done;
    }

    if (SelectChildEventDialogue(message, reply) == -1) {
        if (HasOtherActor() & 0xFF) {
            if (spouse == conversation->field578) {
#ifdef AWL_HOST
                const ResidentRecord* parent = SavedResident(gSaveGame, spouse);
                if (parent->mood >= RandomThreshold(0, 50)) {
                    if (parent->energy < RandomThreshold(70000, 100000)) {
#else
                if (Field<u8>(SavedResident(gSaveGame, spouse), 7) >= RandomThreshold(0, 50)) {
                    if (Field<u32>(SavedResident(gSaveGame, spouse), 8) <
                        RandomThreshold(70000, 100000)) {
#endif
                        TRAIT_MESSAGE(280, 281);
                    } else {
                        TRAIT_MESSAGE(282, 283);
                    }
                    goto done;
                } else if (affinity >= RandomThreshold(80, 100)) {
                    if (trait >= RandomThreshold(60, 70)) {
                        result = SelectChildOtherResidentLineA(conversation->field578, message, reply);
                    } else {
                        result = SelectChildOtherResidentLineB(conversation->field578, message, reply);
                    }
                    goto done;
                } else if (ResidentProfileValue(SavedResident(gSaveGame, Child), OtherActor()) >=
                           RandomThreshold(65, 100)) {
                    result = SelectChildOtherResidentLineC(conversation->field578, message, reply);
                    goto done;
                }
            } else if (affinity >= RandomThreshold(80, 100)) {
                if (trait >= RandomThreshold(60, 70)) {
                    result = SelectChildOtherResidentLineA(conversation->field578, message, reply);
                } else {
                    result = SelectChildOtherResidentLineB(conversation->field578, message, reply);
                }
                goto done;
            } else if (ResidentProfileValue(SavedResident(gSaveGame, Child), OtherActor()) >=
                       RandomThreshold(65, 100)) {
                result = SelectChildOtherResidentLineC(conversation->field578, message, reply);
                goto done;
            }
        } else if (conversation->field577) {
            TRAIT_MESSAGE(299, 300);
            goto done;
        } else if (HasFirstTopic() & 0xFF) {
            if ((u32)conversation->field57C >= 45 && affinity < RandomThreshold(20, 100)) {
                result = SelectChildMessage(284, message, reply);
            } else if (trait >= RandomThreshold(30, 100)) {
                const u32& low = 0;
                const u32& high = 3;
                u32 minimum = low;
                u32 offset = NextRandom() % (high - minimum + 1);
                if (conversation->field588 >= static_cast<s32>(minimum + offset)) {
                    TRAIT_MESSAGE(286, 287);
                } else {
                    result = SelectChildMessage(285, message, reply);
                }
            } else {
                const u32& low = 0;
                const u32& high = 3;
                u32 minimum = low;
                u32 offset = NextRandom() % (high - minimum + 1);
                if (conversation->field584 >= static_cast<s32>(minimum + offset)) {
                    TRAIT_MESSAGE(286, 287);
                } else {
                    result = SelectChildMessage(288, message, reply);
                }
            }
            goto done;
        } else if (HasSecondTopic() & 0xFF) {
            if ((u32)conversation->field580 >= 45 && affinity < RandomThreshold(25, 100)) {
                result = SelectChildMessage(289, message, reply);
            } else if (affinity >= RandomThreshold(10, 30)) {
                s32 actor = conversation->field564;
                if (actor == 36) {
                    result = SelectChildMessage(292, message, reply);
                } else if (conversation->field574) {
                    result = SelectChildMessage(293, message, reply);
                } else if (CurrentActor() == 2 || CurrentActor() == 3 || CurrentActor() == 1) {
                    result = SelectChildMessage(294, message, reply);
                } else if (CurrentActor() == 4 || CurrentActor() == 5 || CurrentActor() == 6 ||
                           CurrentActor() == 7 || CurrentActor() == 8 || CurrentActor() == 9 ||
                           CurrentActor() == 10 || CurrentActor() == 11 || CurrentActor() == 12) {
                    result = SelectChildMessage(295, message, reply);
                } else if (CurrentActor() == 20 || CurrentActor() == 21 || CurrentActor() == 22) {
                    result = SelectChildMessage(296, message, reply);
                } else if (trait >= RandomThreshold(60, 70)) {
                    result = SelectChildMessage(297, message, reply);
                } else {
                    result = SelectChildMessage(298, message, reply);
                }
            } else if (trait >= RandomThreshold(60, 70)) {
                result = SelectChildMessage(290, message, reply);
            } else {
                result = SelectChildMessage(291, message, reply);
            }
            goto done;
        }
    }

    if (IsActorAtFarm(Child) ? (ResidentProfileValue(SavedResident(SaveData(), Child), 0) +
                              DialogueProfile(Child).Chance()) /
                                     2 >=
                                 RandomThreshold(0, 100)
                           : ResidentProfileValue(SavedResident(SaveData(), Child), 0) +
                                     DialogueProfile(Child).Chance() >=
                                 RandomThreshold(30, 100)) {
        if (HasHighChildAbility() && (s32)RandomThreshold(0, 100) <= 80) {
            switch (PickStrongChildAbility()) {
            case 0:
                if (GetChildScholarshipAbilityPercent() >= RandomThreshold(60, 80)) {
                    TRAIT_MESSAGE(344, 345);
                } else {
                    TRAIT_MESSAGE(346, 347);
                }
                goto done;
            case 1:
                if (GetChildScholarshipAbilityPercent() >= RandomThreshold(60, 80)) {
                    TRAIT_MESSAGE(348, 349);
                } else {
                    TRAIT_MESSAGE(350, 351);
                }
                goto done;
            case 2:
                if (GetChildScholarshipAbilityPercent() >= RandomThreshold(60, 80)) {
                    TRAIT_MESSAGE(360, 361);
                } else {
                    TRAIT_MESSAGE(362, 363);
                }
                goto done;
            case 3:
                if (GetChildScholarshipAbilityPercent() >= RandomThreshold(60, 80)) {
                    TRAIT_MESSAGE(352, 353);
                } else {
                    TRAIT_MESSAGE(354, 355);
                }
                goto done;
            case 4:
                if (GetChildScholarshipAbilityPercent() >= RandomThreshold(60, 80)) {
                    TRAIT_MESSAGE(356, 357);
                } else {
                    TRAIT_MESSAGE(358, 359);
                }
                goto done;
            }
        }

        if (HasHighChildInterest() && (s32)RandomThreshold(0, 100) <= 80) {
            switch (PickStrongChildInterest()) {
            case 0:
                TRAIT_MESSAGE(364, 365);
                break;
            case 1:
                TRAIT_MESSAGE(366, 367);
                break;
            case 2:
                TRAIT_MESSAGE(372, 373);
                break;
            case 3:
                TRAIT_MESSAGE(368, 369);
                break;
            case 4:
                TRAIT_MESSAGE(370, 371);
                break;
            default:
                TRAIT_MESSAGE(374, 375);
                break;
            }
        } else if (trait >= 75 || GreetingChance(DialogueProfile(Child)) >= 75) {
            if (UseHighChildGreetingResponse()) {
                TRAIT_MESSAGE(376, 377);
            } else {
                result = SelectChildMessage(378, message, reply);
            }
        } else if (trait <= 10 || GreetingChance(DialogueProfile(Child)) <= 10) {
            if (UseLowChildGreetingResponse()) {
                TRAIT_MESSAGE(379, 380);
            } else {
                result = SelectChildMessage(381, message, reply);
            }
        } else if (trait >= 50 || GreetingChance(DialogueProfile(Child)) >= 50) {
            if (UseModerateChildGreetingResponse()) {
                TRAIT_MESSAGE(382, 383);
            } else {
                result = SelectChildMessage(384, message, reply);
            }
        } else {
            result = SelectChildMessage(385, message, reply);
        }
        goto done;
    }

    if (affinity >= RandomThreshold(0, 25) && (s32)RandomThreshold(0, 100) <= 40) {
        if (gWeather->State() == 3 || gWeather->State() == 5) {
            result = SelectChildMessage(386, message, reply);
            goto done;
        } else if (gWeather->State() == 4) {
            result = SelectChildMessage(387, message, reply);
            goto done;
        } else if (gWeather->State() == 0 || gWeather->State() == 1) {
            if (gClock->Hour() >= 11 && gClock->Hour() < 15) {
                if (gClock->Season() == 0 || gClock->Season() == 2) {
                    result = SelectChildMessage(388, message, reply);
                } else if (gClock->Season() == 1) {
                    result = SelectChildMessage(389, message, reply);
                } else {
                    result = SelectChildMessage(390, message, reply);
                }
                goto done;
            } else if (gClock->Hour() >= 20 || gClock->Hour() < 3) {
                if (gClock->Season() == 0 || gClock->Season() == 2) {
                    result = SelectChildMessage(391, message, reply);
                } else if (gClock->Season() == 1) {
                    result = SelectChildMessage(392, message, reply);
                } else {
                    result = SelectChildMessage(393, message, reply);
                }
                goto done;
            }
        }
    }

    if (HasPreferredResident(70) && (s32)RandomThreshold(0, 100) <= 70) {
        if (trait >= RandomThreshold(20, 30)) {
            result = SelectChildPreferredResidentLineA(PickPreferredResident(70), message, reply);
        } else {
            result = SelectChildPreferredResidentLineB(PickPreferredResident(70), message, reply);
        }
    } else if ((s32)RandomThreshold(0, 100) <= 60) {
        if (RoomGroup(1).Contains(ResidentRoom(child)) != 0) {
            if (ResidentProfileValue(SavedResident(gSaveGame, Child), spouse) >=
                RandomThreshold(50, 100)) {
                switch (spouse) {
                case 2:
                    result = SelectChildMessage(394, message, reply);
                    break;
                case 3:
                    result = SelectChildMessage(395, message, reply);
                    break;
                case 4:
                default:
                    result = SelectChildMessage(396, message, reply);
                    break;
                }
            } else {
                result = SelectChildMessage(397, message, reply);
            }
        } else if (roomActors->AtLocation(Child, 141)) {
            result = SelectChildMessage(398, message, reply);
        } else if (roomActors->AtLocation(Child, 147)) {
            result = SelectChildMessage(399, message, reply);
        } else {
            result = SelectChildMessage(400, message, reply);
        }
    } else {
        result = SelectChildMessage(400, message, reply);
    }

done:
    if (result == -1) {
        *message = 42;
        *reply = 0;
    }
    return result;
}

#undef TRAIT_MESSAGE
