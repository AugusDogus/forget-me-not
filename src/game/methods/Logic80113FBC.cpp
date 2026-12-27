#include "game/CropItem.h"
#include "game/DialogueProfile.h"
#include "game/GameTime.h"
#include "game/RoomActors.h"
#include "game/RoomGroup.h"
#include "game/Rucksack.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

typedef SaveGame DialogueSave;
typedef RuntimeState DialogueRuntime;
typedef EventFlags DialogueFlags;
typedef PlayerStatus PlayerData;
typedef StatusLevel PlayerStat;

static inline SaveGame* EventSaveGame() { return gSaveGame; }
static inline RuntimeState* EventRuntimeState() { return gRuntimeState; }

extern "C" s32 GetPlayerSkillRemainder(const u16* points);
static inline u32 StatRemainder(const PlayerStat* stat) {
    return GetPlayerSkillRemainder(&stat->points);
}
#else
struct DialoguePrices {
    u32 low;
    u32 normal;
    u32 high;
    u32 reserved[3];
};

typedef void DialogueSave;
typedef void DialogueRuntime;
struct DialogueFlags;
struct PlayerData;
struct PlayerStat;
#endif
struct AnimalData;
struct AnimalRecord;

extern "C" {
#ifdef AWL_HOST
extern bool residentDialogueBlocked;
extern u32 dialoguePrices[3];
#else
extern u8 residentDialogueBlocked;
extern DialoguePrices offerPrices;
#endif
extern u8 lbl_8034934A;
extern s32 offerItem;

void* EventScenes();
s32 GetEventSceneMode(const void* map);
GameTime* EventClock();
#ifndef AWL_HOST
void* EventSaveGame();
void* EventRuntimeState();
#endif
void* EventAnimalActors();
Rucksack* GetEventRucksack(DialogueSave* save);
PlayerData* GetEventPlayerData(DialogueSave* save);
#ifndef AWL_HOST
s32 GetEventHeldItem(const PlayerData* player);
s32 ResidentGift(const ResidentSave* resident);
#endif
s32 GetEventCarriedActor(const PlayerData* player);
u8 IsEventFishingActive(const DialogueRuntime* state);
u8 HasPendingOffer(const DialogueRuntime* state);
void SetPendingOffer(DialogueRuntime* state, u8 value);
s32 SelectOfferItem(s32 actor, u8 mode);
s32 SelectDialogue(s32 actor, s32 topic, s32* message, s32* reply);
s32 SelectGreeting(s32 actor, s32 topic, s32* message, s32* reply);
u8 HasPreferredGiftInRucksack(s32 actor);
u32 RollDialogueThreshold(const u32& low, const u32& high);
u8 HasHeldItemAndCarriedActor();
s32 SelectResidentEventDialogue(s32 actor, s32* message, s32* reply);
s32 SelectResidentDialogueByRule(s32 actor, s32 other, s32* message, s32* reply);
s32 GetEventSpouseId(const DialogueSave* save);
s32 GetAnimalIdForActor(void* table, s32 id);
AnimalData* GetEventAnimalData(DialogueSave* save);
AnimalRecord* FindAnimalRecord(AnimalData* animals, s32 id);
s32 GetEventAnimalVariant(const AnimalRecord* record);
s32 SelectSepiliaProposalDialogue(s32* message, s32* reply);
s32 SelectMuumuuProposalDialogue(s32* message, s32* reply);
s32 SelectNamiProposalDialogue(s32* message, s32* reply);
s16 GetToolUseCount(PlayerData* player, s32 item);
DialogueFlags* GetSavedEventFlags(DialogueSave* save);
u8 HasPendingTopic(const DialogueFlags* flags, s32 index);
void ClearPendingTopic(DialogueFlags* flags, u32 index);
u8 TestGreetingAndLinkFlag(const DialogueFlags* flags, u32 index);
void SetGreetingAndLinkFlag(DialogueFlags* flags, u32 index);
const s16* GetDialogueResponseCounter(const DialogueSave* save);
u8 IsDialogueResponseCountBelow(const s16* value, const s32& limit);
u8 HasStatTopic(const ResidentSave* resident);
void ClearStatTopic(ResidentSave* resident);
#ifdef AWL_HOST
const PlayerStat* GetPlayerCookingSkill(const PlayerData* player);
const PlayerStat* GetPlayerFarmingSkill(const PlayerData* player);
const PlayerStat* GetPlayerRanchingSkill(const PlayerData* player);
u8 StatRank(const PlayerStat* stat);
#else
PlayerStat* GetPlayerCookingSkill(PlayerData* player);
PlayerStat* GetPlayerFarmingSkill(PlayerData* player);
PlayerStat* GetPlayerRanchingSkill(PlayerData* player);
u32 StatRank(const PlayerStat* stat);
u32 StatRemainder(const PlayerStat* stat);
#endif
}

#ifdef AWL_HOST
static inline void SetOfferPrices() {
    const u32 price = DialogueItem(offerItem).Price();
    dialoguePrices[0] = price * 90 / 100;
    dialoguePrices[1] = price;
    dialoguePrices[2] = price * 110 / 100;
}
#else
#define SetOfferPrices()                                                                           \
    do {                                                                                           \
        DialogueItem wanted(offerItem);                                                            \
        wanted = offerItem;                                                                        \
        offerPrices.normal = wanted.Price();                                                       \
        offerPrices.low = offerPrices.normal * 90 / 100;                                           \
        offerPrices.high = offerPrices.normal * 110 / 100;                                         \
    } while (0)
#endif

#define GREETING(id, flag)                                                                         \
    case id:                                                                                       \
        if (!TestGreetingAndLinkFlag(GetSavedEventFlags(EventSaveGame()), flag)) {                                      \
            result = SelectGreeting(actor, 0x49, message, reply);                                  \
            if (result != -1) {                                                                    \
                SetGreetingAndLinkFlag(GetSavedEventFlags(EventSaveGame()), flag);                                     \
            }                                                                                      \
        }                                                                                          \
        break

// Tied traits all qualify. Recheck the preference for each leading trait.
#define PREFERS_GIFT(actor, gift)                                                                  \
    ((DialogueItem(gift).Trait0() >= DialogueItem(gift).Trait1() &&                                \
      DialogueItem(gift).Trait0() >= DialogueItem(gift).Trait2() &&                                \
      GiftPreferences(actor).HasTrait(0) != 0) ||                                                  \
     (DialogueItem(gift).Trait1() >= DialogueItem(gift).Trait0() &&                                \
      DialogueItem(gift).Trait1() >= DialogueItem(gift).Trait2() &&                                \
      GiftPreferences(actor).HasTrait(1) != 0) ||                                                  \
     (DialogueItem(gift).Trait2() >= DialogueItem(gift).Trait0() &&                                \
      DialogueItem(gift).Trait2() >= DialogueItem(gift).Trait1() &&                                \
      GiftPreferences(actor).HasTrait(2) != 0))

#pragma push
#pragma dont_inline on

extern "C" s32 SelectResidentConversation(s32 actor, s32* message, s32* reply) {
    s32 groupId = RoomInfo(GetEventSceneMode(EventScenes())).Group();
    RoomGroup group(groupId);
#ifdef AWL_HOST
    s32 item = gSaveGame->player.item;
    s32 gift = SavedResident(gSaveGame, actor)->previousItem;
#else
    s32 item = GetEventHeldItem(GetEventPlayerData(EventSaveGame()));
    s32 gift = ResidentGift(SavedResident(EventSaveGame(), actor));
#endif
    s32 result;

    // Resolve a purchase offer before trying the usual event and item dialogue.
    if (IsEventFishingActive(EventRuntimeState()) && !residentDialogueBlocked) {
        if (HasPendingOffer(EventRuntimeState())) {
            if (!item && GetEventRucksack(EventSaveGame())->Empty()) {
                goto unavailable;
            }
            offerItem = SelectOfferItem(actor, 1);
            if (!offerItem) {
                goto unavailable;
            }
            if (offerItem == 0x51F) {
                goto declined;
            }
            SetPendingOffer(EventRuntimeState(), 0);
            SetOfferPrices();
            result = SelectDialogue(actor, 3, message, reply);
        } else if (HasPreferredGiftInRucksack(actor)) {
            if (!lbl_8034934A) {
                offerItem = SelectOfferItem(actor, 1);
                if (!offerItem) {
                    goto unavailable;
                }
                if (offerItem == 0x51F) {
                    goto declined;
                }
                SetOfferPrices();
                result = SelectDialogue(actor, 3, message, reply);
            } else {
                SetPendingOffer(EventRuntimeState(), 1);
                result = SelectDialogue(actor, 0, message, reply);
            }
        } else if (ResidentProfileValue(SavedResident(EventSaveGame(), actor), 0) >= RollDialogueThreshold(1, 100)) {
            if (!item && !HasHeldItemAndCarriedActor() && GetEventRucksack(EventSaveGame())->Empty()) {
                goto unavailable;
            }
            offerItem = SelectOfferItem(actor, 2);
            if (offerItem) {
                if (offerItem == 0x51F) {
                    goto declined;
                }
                SetOfferPrices();
                result = SelectDialogue(actor, 3, message, reply);
            } else {
            unavailable:
                result = SelectDialogue(actor, 1, message, reply);
            }
        } else {
        declined:
            result = SelectDialogue(actor, 2, message, reply);
        }
    } else {
        result = SelectResidentEventDialogue(actor, message, reply);
        if (result == -1 &&
            (result = SelectResidentDialogueByRule(actor, GetEventSpouseId(EventSaveGame()), message, reply)) == -1) {
            if (!item) {
                s32 carried = GetEventCarriedActor(GetEventPlayerData(EventSaveGame()));
                switch (carried) {
                case 2:
                    switch (GetEventSpouseId(EventSaveGame())) {
                    case 2:
                        result = SelectDialogue(actor, 0x13, message, reply);
                        break;
                    case 3:
                        result = SelectDialogue(actor, 0x14, message, reply);
                        break;
                    case 4:
                        result = SelectDialogue(actor, 0x15, message, reply);
                        break;
                    default:
                        result = SelectDialogue(actor, 0x16, message, reply);
                        break;
                    }
                    break;
                case 56:
                case 57:
                    result = SelectDialogue(actor, 0x16, message, reply);
                    break;
                case 58:
                case 59:
                case 60:
                    result = SelectDialogue(actor, 0x17, message, reply);
                    break;
                case 48:
                case 49:
                case 50:
                case 51:
                case 52:
                case 53:
                case 54:
                case 55:
                    switch (GetEventAnimalVariant(FindAnimalRecord(GetEventAnimalData(EventSaveGame()),
                                                    GetAnimalIdForActor(EventAnimalActors(), carried)))) {
                    case 0:
                    case 1:
                        result = SelectDialogue(actor, 0x18, message, reply);
                        break;
                    case 2:
                        result = SelectDialogue(actor, 0x19, message, reply);
                        break;
                    case 3:
                        result = SelectDialogue(actor, 0x1A, message, reply);
                        break;
                    case 4:
                        result = SelectDialogue(actor, 0x1B, message, reply);
                        break;
                    }
                    break;
                }
            } else if (GiftPreferences(actor).FirstList(item) != 0) {
                result = SelectDialogue(actor, 0xF, message, reply);
            } else if (GiftPreferences(actor).ThirdList(item) != 0) {
                result = SelectDialogue(actor, 0x10, message, reply);
            } else if (GiftPreferences(actor).SecondList(item) != 0) {
                result = SelectDialogue(actor, 0x11, message, reply);
            } else if (GiftPreferences(actor).FourthList(item) != 0) {
                result = SelectDialogue(actor, 0x12, message, reply);
            } else if (item == 0x51F) {
                switch (actor) {
                case 2:
                    return SelectSepiliaProposalDialogue(message, reply);
                case 3:
                    return SelectMuumuuProposalDialogue(message, reply);
                case 4:
                    return SelectNamiProposalDialogue(message, reply);
                default:
                    result = SelectDialogue(actor, 0x47, message, reply);
                    break;
                }
            } else if (DialogueItem(item).HasFlag(17)) {
                result = SelectDialogue(actor, 0x1C, message, reply);
            } else if (DialogueItem(item).HasFlag(2)) {
                result = SelectDialogue(actor, 0x1D, message, reply);
            } else if (DialogueItem(item).HasFlag(3)) {
                result = SelectDialogue(actor, 0x1E, message, reply);
            } else if (DialogueItem(item).HasFlag(4)) {
                result = SelectDialogue(actor, 0x1F, message, reply);
            } else if (DialogueItem(item).HasFlag(5)) {
                result = SelectDialogue(actor, 0x20, message, reply);
            } else if (DialogueItem(item).HasFlag(23)) {
                result = SelectDialogue(actor, 0x21, message, reply);
            } else if (DialogueItem(item).HasFlag(7)) {
                result = SelectDialogue(actor, 0x22, message, reply);
            } else if (DialogueItem(item).HasFlag(8)) {
                result = SelectDialogue(actor, 0x23, message, reply);
            } else if (DialogueItem(item).HasFlag(1)) {
                result = SelectDialogue(actor, 0x24, message, reply);
            } else if (DialogueItem(item).HasFlag(10)) {
                if (item == 0x4E1) {
                    result = SelectDialogue(actor, 0x25, message, reply);
                } else if (item == 0x4E2) {
                    result = SelectDialogue(actor, 0x26, message, reply);
                } else if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 2000) {
                    result = SelectDialogue(actor, 0x27, message, reply);
                } else if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 7000) {
                    result = SelectDialogue(actor, 0x28, message, reply);
                } else {
                    result = SelectDialogue(actor, 0x29, message, reply);
                }
            } else if (DialogueItem(item).HasFlag(11)) {
                if (item == 0x4E8) {
                    result = SelectDialogue(actor, 0x2A, message, reply);
                } else if (item == 0x4E9) {
                    result = SelectDialogue(actor, 0x2B, message, reply);
                } else if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 2000) {
                    result = SelectDialogue(actor, 0x2C, message, reply);
                } else if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 7000) {
                    result = SelectDialogue(actor, 0x2D, message, reply);
                } else {
                    result = SelectDialogue(actor, 0x2E, message, reply);
                }
            } else if (DialogueItem(item).HasFlag(12)) {
                if (item == 0x4EF) {
                    result = SelectDialogue(actor, 0x2F, message, reply);
                } else if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 2000) {
                    result = SelectDialogue(actor, 0x30, message, reply);
                } else if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 7000) {
                    result = SelectDialogue(actor, 0x31, message, reply);
                } else {
                    result = SelectDialogue(actor, 0x32, message, reply);
                }
            } else if (item == 0x4F6 || item == 0x4F7) {
                if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 2000) {
                    result = SelectDialogue(actor, 0x33, message, reply);
                } else if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 7000) {
                    result = SelectDialogue(actor, 0x34, message, reply);
                } else {
                    result = SelectDialogue(actor, 0x35, message, reply);
                }
            } else if (DialogueItem(item).HasFlag(14)) {
                // This branch checks the category against an item ID in the original game.
                if (DialogueItem(item).Category() == 0x4FA) {
                    result = SelectDialogue(actor, 0x36, message, reply);
                } else if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 2000) {
                    result = SelectDialogue(actor, 0x37, message, reply);
                } else if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 7000) {
                    result = SelectDialogue(actor, 0x38, message, reply);
                } else {
                    result = SelectDialogue(actor, 0x39, message, reply);
                }
            } else if (DialogueItem(item).HasFlag(9)) {
                if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 2000) {
                    result = SelectDialogue(actor, 0x3A, message, reply);
                } else if (GetToolUseCount(GetEventPlayerData(EventSaveGame()), item) < 7000) {
                    result = SelectDialogue(actor, 0x3B, message, reply);
                } else {
                    result = SelectDialogue(actor, 0x3C, message, reply);
                }
            } else if (DialogueItem(item).HasFlag(21)) {
                result = SelectDialogue(actor, 0x3D, message, reply);
            } else if (DialogueItem(item).HasFlag(20)) {
                result = SelectDialogue(actor, 0x3E, message, reply);
            } else if (DialogueItem(item).HasFlag(16)) {
                result = SelectDialogue(actor, 0x3F, message, reply);
            } else if (DialogueItem(item).HasFlag(19)) {
                result = SelectDialogue(actor, 0x40, message, reply);
            } else if (DialogueItem(item).HasFlag(18)) {
                switch (item) {
                case 0x469:
                    result = SelectDialogue(actor, 0x41, message, reply);
                    break;
                case 0x46A:
                    result = SelectDialogue(actor, 0x42, message, reply);
                    break;
                case 0x46B:
                    result = SelectDialogue(actor, 0x43, message, reply);
                    break;
                case 0x46C:
                    result = SelectDialogue(actor, 0x44, message, reply);
                    break;
                case 0x46D:
                    result = SelectDialogue(actor, 0x45, message, reply);
                    break;
                case 0x46E:
                    result = SelectDialogue(actor, 0x46, message, reply);
                    break;
                default:
                    result = SelectDialogue(actor, 0x47, message, reply);
                    break;
                }
            } else if (DialogueProfile(actor).Chance() < RollDialogueThreshold(1, 100)) {
                result = SelectDialogue(actor, 0x47, message, reply);
            }
        }
    }

    // Consume pending conversations before using room and season fallbacks.
    if (result == -1) {
        if (actor == 25 && HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 1)) {
            if (IsDialogueResponseCountBelow(GetDialogueResponseCounter(EventSaveGame()), 10)) {
                result = SelectDialogue(actor, 0x48, message, reply);
            }
            ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 1);
        }

        if (result == -1) {
            switch (actor) {
                GREETING(0, 2);
                GREETING(1, 3);
                GREETING(2, 32);
                GREETING(3, 27);
                GREETING(4, 24);
                GREETING(5, 21);
                GREETING(6, 28);
                GREETING(7, 4);
                GREETING(8, 5);
                GREETING(9, 6);
                GREETING(10, 7);
                GREETING(11, 8);
                GREETING(12, 9);
                GREETING(13, 10);
                GREETING(14, 11);
                GREETING(15, 12);
                GREETING(16, 13);
                GREETING(17, 14);
                GREETING(18, 15);
                GREETING(19, 16);
                GREETING(20, 17);
                GREETING(21, 18);
                GREETING(22, 19);
                GREETING(23, 20);
                GREETING(24, 22);
                GREETING(25, 23);
                GREETING(26, 25);
                GREETING(27, 26);
                GREETING(28, 29);
                GREETING(29, 30);
                GREETING(30, 31);
                GREETING(31, 33);
                GREETING(32, 36);
                GREETING(33, 37);
                GREETING(34, 38);
                GREETING(35, 35);
                GREETING(36, 34);
            default:
                // The fallback tests the same flag as actor zero, with the polarity reversed.
                if (TestGreetingAndLinkFlag(GetSavedEventFlags(EventSaveGame()), 2)) {
                    result = SelectGreeting(actor, 0x49, message, reply);
                    if (result != -1) {
                        SetGreetingAndLinkFlag(GetSavedEventFlags(EventSaveGame()), 2);
                    }
                }
                break;
            }
        }

        if (result == -1) {
            if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 2) && actor == 31) {
                result = SelectDialogue(actor, 0x4A, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 2);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 3) && actor == 4) {
                result = SelectDialogue(actor, 0x4A, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 3);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 4) && actor == 12) {
                result = SelectDialogue(actor, 0x4A, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 4);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 5) && actor == 14) {
                result = SelectDialogue(actor, 0x4A, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 5);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 6) && actor == 10) {
                result = SelectDialogue(actor, 0x4A, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 6);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 7) && actor == 20) {
                result = SelectDialogue(actor, 0x4A, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 7);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 8) && actor == 15) {
                result = SelectDialogue(actor, 0x4A, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 8);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 9) && actor == 24) {
                result = SelectDialogue(actor, 0x4A, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 9);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 10)) {
                result = SelectDialogue(actor, 0x4B, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 10);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 11)) {
                result = SelectDialogue(actor, 0x4C, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 11);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 12)) {
                result = SelectDialogue(actor, 0x4D, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 12);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 13)) {
                result = SelectDialogue(actor, 0x4E, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 13);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 14)) {
                result = SelectDialogue(actor, 0x4F, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 14);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 15)) {
                result = SelectDialogue(actor, 0x50, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 15);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 16)) {
                result = SelectDialogue(actor, 0x51, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 16);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 17)) {
                result = SelectDialogue(actor, 0x52, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 17);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 18)) {
                result = SelectDialogue(actor, 0x53, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 18);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 19)) {
                result = SelectDialogue(actor, 0x54, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 19);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 20)) {
                result = SelectDialogue(actor, 0x55, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 20);
            } else if (HasPendingTopic(GetSavedEventFlags(EventSaveGame()), 21)) {
                result = SelectDialogue(actor, 0x56, message, reply);
                ClearPendingTopic(GetSavedEventFlags(EventSaveGame()), 21);
            } else if (gift) {
                if (GiftPreferences(actor).FirstList(item) != 0) {
                    result = SelectDialogue(actor, 0x57, message, reply);
                } else if (GiftPreferences(actor).SecondList(item) != 0) {
                    result = SelectDialogue(actor, 0x58, message, reply);
                } else if (ResidentProfileValue(SavedResident(EventSaveGame(), actor), 0) >=
                           RollDialogueThreshold(1, 60)) {
                    if (DialogueItem(gift).HasFlag(2)) {
                        if (PREFERS_GIFT(actor, gift)) {
                            switch (CropItem(gift).Quality()) {
                            case 0:
                                result = SelectDialogue(actor, 0x59, message, reply);
                                break;
                            case 1:
                                result = SelectDialogue(actor, 0x5A, message, reply);
                                break;
                            case 2:
                                result = SelectDialogue(actor, 0x5B, message, reply);
                                break;
                            default:
                                result = SelectDialogue(actor, 0x59, message, reply);
                                break;
                            }
                        } else {
                            result = SelectDialogue(actor, 0x5C, message, reply);
                        }
                    } else if (DialogueItem(gift).HasFlag(3)) {
                        switch (gift) {
                        case 6:
                            result = SelectDialogue(actor, 0x5D, message, reply);
                            break;
                        case 7:
                            result = SelectDialogue(actor, 0x5E, message, reply);
                            break;
                        case 8:
                            result = SelectDialogue(actor, 0x5F, message, reply);
                            break;
                        case 9:
                            result = SelectDialogue(actor, 0x60, message, reply);
                            break;
                        case 10:
                            result = SelectDialogue(actor, 0x61, message, reply);
                            break;
                        case 11:
                            result = SelectDialogue(actor, 0x62, message, reply);
                            break;
                        case 12:
                            result = SelectDialogue(actor, 0x63, message, reply);
                            break;
                        case 13:
                            result = SelectDialogue(actor, 0x64, message, reply);
                            break;
                        case 14:
                            result = SelectDialogue(actor, 0x65, message, reply);
                            break;
                        case 15:
                            result = SelectDialogue(actor, 0x66, message, reply);
                            break;
                        case 16:
                            result = SelectDialogue(actor, 0x67, message, reply);
                            break;
                        case 17:
                            result = SelectDialogue(actor, 0x68, message, reply);
                            break;
                        case 18:
                            result = SelectDialogue(actor, 0x69, message, reply);
                            break;
                        case 19:
                            result = SelectDialogue(actor, 0x6A, message, reply);
                            break;
                        case 20:
                            result = SelectDialogue(actor, 0x6B, message, reply);
                            break;
                        case 21:
                            result = SelectDialogue(actor, 0x6C, message, reply);
                            break;
                        case 22:
                            result = SelectDialogue(actor, 0x6D, message, reply);
                            break;
                        case 23:
                            result = SelectDialogue(actor, 0x6E, message, reply);
                            break;
                        case 24:
                            result = SelectDialogue(actor, 0x6F, message, reply);
                            break;
                        default:
                            result = SelectDialogue(actor, 0x5E, message, reply);
                            break;
                        }
                    } else if (DialogueItem(gift).HasFlag(4)) {
                        switch (gift) {
                        case 0x50C:
                            result = SelectDialogue(actor, 0x70, message, reply);
                            break;
                        case 0x50E:
                        case 0x50F:
                            result = SelectDialogue(actor, 0x71, message, reply);
                            break;
                        case 0x50D:
                            result = SelectDialogue(actor, 0x72, message, reply);
                            break;
                        default:
                            result = SelectDialogue(actor, 0x73, message, reply);
                            break;
                        }
                    } else if (DialogueItem(gift).HasFlag(5)) {
                        switch (gift) {
                        case 0x506:
                            result = SelectDialogue(actor, 0x74, message, reply);
                            break;
                        case 0x508:
                        case 0x509:
                            result = SelectDialogue(actor, 0x75, message, reply);
                            break;
                        case 0x507:
                            result = SelectDialogue(actor, 0x76, message, reply);
                            break;
                        default:
                            result = SelectDialogue(actor, 0x77, message, reply);
                            break;
                        }
                    } else if (DialogueItem(gift).HasFlag(6)) {
                        if (PREFERS_GIFT(actor, gift)) {
                            result = SelectDialogue(actor, 0x78, message, reply);
                        } else {
                            result = SelectDialogue(actor, 0x79, message, reply);
                        }
                    } else if (DialogueItem(gift).HasFlag(7)) {
                        if (PREFERS_GIFT(actor, gift)) {
                            result = SelectDialogue(actor, 0x7A, message, reply);
                        } else {
                            result = SelectDialogue(actor, 0x7B, message, reply);
                        }
                    } else if (DialogueItem(gift).HasFlag(8)) {
                        if (PREFERS_GIFT(actor, gift)) {
                            result = SelectDialogue(actor, 0x7C, message, reply);
                        } else {
                            result = SelectDialogue(actor, 0x7D, message, reply);
                        }
                    } else {
                        result = SelectDialogue(actor, 0x7E, message, reply);
                    }
                }
            } else if (ResidentProfileValue(SavedResident(EventSaveGame(), actor), 0) >= RollDialogueThreshold(1, 80) &&
                       HasStatTopic(SavedResident(EventSaveGame(), actor))) {
                // Rank wins first. The remainder breaks ties within a rank.
                u32 highest = 0;
                u32 third = StatRank(GetPlayerCookingSkill(GetEventPlayerData(EventSaveGame())));
                u32 second = StatRank(GetPlayerFarmingSkill(GetEventPlayerData(EventSaveGame())));
                u32 first = StatRank(GetPlayerRanchingSkill(GetEventPlayerData(EventSaveGame())));
                if (highest <= third) {
                    highest = StatRank(GetPlayerCookingSkill(GetEventPlayerData(EventSaveGame())));
                }
                if (highest <= second) {
                    highest = StatRank(GetPlayerFarmingSkill(GetEventPlayerData(EventSaveGame())));
                }
                if (highest <= first) {
                    highest = StatRank(GetPlayerRanchingSkill(GetEventPlayerData(EventSaveGame())));
                }
                third = third * 1000 + StatRemainder(GetPlayerCookingSkill(GetEventPlayerData(EventSaveGame())));
                second = second * 1000 + StatRemainder(GetPlayerFarmingSkill(GetEventPlayerData(EventSaveGame())));
                first = first * 1000 + StatRemainder(GetPlayerRanchingSkill(GetEventPlayerData(EventSaveGame())));

                if (highest >= 5) {
                    if (first >= third && first >= second) {
                        result = SelectDialogue(actor, 0x7F, message, reply);
                    } else if (second >= third && second >= first) {
                        result = SelectDialogue(actor, 0x80, message, reply);
                    } else {
                        result = SelectDialogue(actor, 0x81, message, reply);
                    }
                } else if (highest >= 4) {
                    if (first >= third && first >= second) {
                        result = SelectDialogue(actor, 0x82, message, reply);
                    } else if (second >= third && second >= first) {
                        result = SelectDialogue(actor, 0x83, message, reply);
                    } else {
                        result = SelectDialogue(actor, 0x84, message, reply);
                    }
                } else if (highest >= 3) {
                    if (first >= third && first >= second) {
                        result = SelectDialogue(actor, 0x85, message, reply);
                    } else if (second >= third && second >= first) {
                        result = SelectDialogue(actor, 0x86, message, reply);
                    } else {
                        result = SelectDialogue(actor, 0x87, message, reply);
                    }
                }
                ClearStatTopic(SavedResident(EventSaveGame(), actor));
            }
        }
    }

    if (result == -1) {
        if (ResidentProfileValue(SavedResident(EventSaveGame(), actor), 0) >= RollDialogueThreshold(70, 100)) {
            if (group.HasMember(actor)) {
                result = SelectDialogue(actor, 0x88, message, reply);
            } else if (groupId == 13) {
                result = SelectDialogue(actor, 0x89, message, reply);
            }
        } else {
            if (group.HasMember(actor)) {
                result = SelectDialogue(actor, 0x8A, message, reply);
            } else if (groupId == 13) {
                result = SelectDialogue(actor, 0x8B, message, reply);
            }
        }
    }
    if (result == -1) {
        switch ((s32)EventClock()->Season()) {
        case 0:
            result = SelectDialogue(actor, 0x8C, message, reply);
            break;
        case 1:
            result = SelectDialogue(actor, 0x8D, message, reply);
            break;
        case 2:
            result = SelectDialogue(actor, 0x8E, message, reply);
            break;
        case 3:
        default:
            result = SelectDialogue(actor, 0x8F, message, reply);
            break;
        }
    }
    return result;
}

#pragma pop

#undef PREFERS_GIFT
#undef GREETING
#undef SetOfferPrices
