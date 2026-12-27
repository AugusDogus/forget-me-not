#include "game/CharacterProfile.h"
#include "game/ChildStats.h"
#include "game/ResidentRecord.h"
#include "game/DialogueProfile.h"
#include "game/Field.h"
#include "game/Ingredients.h"
#include "game/Item.h"
#include "game/RoomActors.h"

struct PlayerData;
struct AnimalData;
struct AnimalRecord;

extern "C" {
s16 GetToolUseCount(const PlayerData* player, s32 item);
u8 WasSpecialItemCollected(const void* data, s32 item);
AnimalRecord* FindAnimalRecord(AnimalData* animals, s32 id);
u8 HasSickLivestock(const AnimalData* animals);
u8 HasSickBird(const AnimalData* animals);
s32 GetAnimalIdForActor(void* table, s32 id);
void* EventAnimalActors();
void* EventSaveGame();
void* GetEventFacilityInventory(void* data);
PlayerData* GetEventPlayerData(void* save);
AnimalData* GetEventAnimalData(void* save);
s32 GetEventAnimalVariant(const AnimalRecord* record);
s32 GetEventCarriedActor(const PlayerData* player);
u32 GetChildAthleticsAbilityPercent();
u32 GetChildScholarshipAbilityPercent();
u32 GetChildRanchingInterestPercent();
u32 GetChildFarmingInterestPercent();
u32 GetChildAthleticsInterestPercent();
u32 GetChildMusicInterestPercent();
u32 GetChildArtInterestPercent();
u32 GetChildScholarshipInterestPercent();
#ifdef AWL_HOST
u8 ResidentAffinity(const ResidentSave* resident);
#else
u32 ResidentAffinity(const ResidentSave* resident);
#endif
ChildStats* GetChildStats(void* save);
s32 GetSavedCatId(const void* data);
s32 GetSavedDogId(const void* data);
u32 RandomThreshold(const u32& low, const u32& high);
bool HasReservedChildItemReply(s32 item);
bool IsChildDialogueItem(s32 item);

extern s32 shownItem;
}

static inline s16 ToolUsage(s32 item) {
    return GetToolUseCount(GetEventPlayerData(EventSaveGame()), item);
}

// Each test draws its own threshold. Select a response only on the chosen branch.
#define RESPOND_BY_TRAIT(low, high, yes, no)                                                       \
    do {                                                                                           \
        if (trait >= RandomThreshold(low, high)) {                                                 \
            result = SelectChildMessage(yes, message, reply);                                      \
        } else {                                                                                   \
            result = SelectChildMessage(no, message, reply);                                       \
        }                                                                                          \
    } while (0)

extern "C" s32 SelectChildItemOrAnimalReaction(s32* message, s32* reply) {
    const s32 childId = kChildActor;
    s32 result = -1;
    s32 item = shownItem;
    const u32 affinity = ResidentAffinity(SavedResident(EventSaveGame(), childId));
    const u32 trait =
        (DialogueProfile(childId).Chance() - DialogueProfile(childId).OtherChance() + 100) / 2;
    if (childDialogueBlocked) {
        return -1;
    }

    if (item == NoItem) {
        // When the player is carrying an animal, use its slot or saved record.
        s32 carried = GetEventCarriedActor(GetEventPlayerData(EventSaveGame()));
        switch (carried) {
        case 56:
        case 57:
            if (ResidentProfileValue(SavedResident(EventSaveGame(), childId),
                                     GetSavedDogId(EventSaveGame())) >= RandomThreshold(5, 15)) {
                if (GetChildRanchingInterestPercent() >= RandomThreshold(70, 80)) {
                    if (GetChildScholarshipAbilityPercent() >= RandomThreshold(70, 80)) {
                        RESPOND_BY_TRAIT(60, 70, 16, 17);
                    } else {
                        result = SelectChildMessage(18, message, reply);
                    }
                } else {
                    RESPOND_BY_TRAIT(45, 55, 19, 20);
                }
            } else if (trait >= RandomThreshold(45, 55)) {
                if (affinity < RandomThreshold(20, 30)) {
                    result = SelectChildMessage(13, message, reply);
                } else {
                    result = SelectChildMessage(14, message, reply);
                }
            } else {
                result = SelectChildMessage(15, message, reply);
            }
            break;
        case 58:
        case 59:
        case 60:
            if (ResidentProfileValue(SavedResident(EventSaveGame(), childId),
                                     GetSavedCatId(EventSaveGame())) >= RandomThreshold(5, 15)) {
                if (GetChildRanchingInterestPercent() >= RandomThreshold(70, 80)) {
                    if (GetChildScholarshipAbilityPercent() >= RandomThreshold(70, 80)) {
                        RESPOND_BY_TRAIT(60, 70, 24, 25);
                    } else {
                        result = SelectChildMessage(26, message, reply);
                    }
                } else {
                    RESPOND_BY_TRAIT(45, 55, 19, 20);
                }
            } else if (trait >= RandomThreshold(45, 55)) {
                if (affinity < RandomThreshold(20, 30)) {
                    result = SelectChildMessage(21, message, reply);
                } else {
                    result = SelectChildMessage(22, message, reply);
                }
            } else {
                result = SelectChildMessage(23, message, reply);
            }
            break;
        case 48:
        case 49:
        case 50:
        case 51:
        case 52:
        case 53:
        case 54:
        case 55: {
            s32 id = GetAnimalIdForActor(EventAnimalActors(), carried);
            AnimalRecord* record = FindAnimalRecord(GetEventAnimalData(EventSaveGame()), id);
            switch (GetEventAnimalVariant(record)) {
            case 0:
            case 1:
                if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), carried + 9) >=
                    RandomThreshold(5, 15)) {
                    if (GetChildRanchingInterestPercent() >= RandomThreshold(70, 80)) {
                        if (GetChildScholarshipAbilityPercent() >= RandomThreshold(70, 80)) {
                            RESPOND_BY_TRAIT(60, 70, 33, 34);
                        } else {
                            result = SelectChildMessage(35, message, reply);
                        }
                    } else {
                        RESPOND_BY_TRAIT(45, 55, 19, 20);
                    }
                } else if (trait >= RandomThreshold(45, 55)) {
                    if (affinity >= RandomThreshold(20, 30)) {
                        result = SelectChildMessage(30, message, reply);
                    } else {
                        result = SelectChildMessage(31, message, reply);
                    }
                } else {
                    result = SelectChildMessage(32, message, reply);
                }
                break;
            case 2:
            case 4:
                if (trait >= RandomThreshold(50, 65)) {
                    if (affinity < RandomThreshold(20, 30)) {
                        result = SelectChildMessage(27, message, reply);
                    } else {
                        result = SelectChildMessage(28, message, reply);
                    }
                } else if (affinity < RandomThreshold(20, 30)) {
                    result = SelectChildMessage(28, message, reply);
                } else {
                    result = SelectChildMessage(29, message, reply);
                }
                break;
            case 3:
                if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), carried + 9) >=
                    RandomThreshold(5, 15)) {
                    if (GetChildRanchingInterestPercent() >= RandomThreshold(70, 80)) {
                        if (GetChildScholarshipAbilityPercent() >= RandomThreshold(70, 80)) {
                            RESPOND_BY_TRAIT(60, 70, 39, 40);
                        } else {
                            result = SelectChildMessage(41, message, reply);
                        }
                    } else {
                        RESPOND_BY_TRAIT(45, 55, 19, 20);
                    }
                } else if (trait >= RandomThreshold(45, 55)) {
                    if (affinity < RandomThreshold(20, 30)) {
                        result = SelectChildMessage(36, message, reply);
                    } else {
                        result = SelectChildMessage(37, message, reply);
                    }
                } else {
                    result = SelectChildMessage(38, message, reply);
                }
                break;
            case 5:
                break;
            }
            break;
        }
        }
    } else if (DialogueItem(item).HasFlag(17)) {
        if (GetChildStats(EventSaveGame())->FarmingInterest() >= RandomThreshold(20, 30)) {
            RESPOND_BY_TRAIT(45, 55, 42, 43);
        } else {
            RESPOND_BY_TRAIT(45, 55, 44, 45);
        }
    } else if (DialogueItem(item).HasFlag(2)) {
        switch (item) {
        case 166:
        case 167:
        case 168:
        case 169:
        case 170:
        case 171:
        case 172:
        case 173:
        case 174:
        case 175:
        case 176:
        case 177:
            RESPOND_BY_TRAIT(45, 55, 46, 47);
            break;
        case 178:
        case 179:
        case 180:
        case 181:
        case 182:
        case 183:
            RESPOND_BY_TRAIT(45, 55, 48, 49);
            break;
        case 187:
        case 188:
        case 189:
            RESPOND_BY_TRAIT(45, 55, 50, 51);
            break;
        case 190:
        case 191:
        case 192:
        case 193:
        case 194:
        case 195:
        case 196:
        case 197:
        case 198:
        case 199:
        case 200:
        case 201:
            RESPOND_BY_TRAIT(45, 55, 52, 53);
            break;
        case 202:
        case 203:
        case 204:
            RESPOND_BY_TRAIT(45, 55, 54, 55);
            break;
        case 139:
        case 140:
        case 141:
        case 142:
        case 143:
        case 144:
        case 145:
        case 146:
        case 147:
        case 148:
        case 149:
        case 150:
        case 151:
        case 152:
        case 153:
        case 154:
        case 155:
        case 156:
        case 157:
        case 158:
        case 159:
        case 160:
        case 161:
        case 162:
        case 163:
        case 164:
        case 165:
        case 184:
        case 185:
        case 186:
        case 205:
        case 206:
        case 207:
        case 208:
        case 209:
        case 210:
            RESPOND_BY_TRAIT(45, 55, 56, 57);
            break;
        default:
            if (GetChildFarmingInterestPercent() >= RandomThreshold(70, 80)) {
                if (GetChildScholarshipInterestPercent() >= RandomThreshold(70, 80)) {
                    RESPOND_BY_TRAIT(60, 70, 59, 58);
                } else {
                    result = SelectChildMessage(60, message, reply);
                }
            } else {
                RESPOND_BY_TRAIT(45, 55, 61, 62);
            }
            break;
        }
    } else if (DialogueItem(item).HasFlag(3)) {
        if (GetChildRanchingInterestPercent() >= RandomThreshold(20, 30)) {
            if (GetChildScholarshipInterestPercent() >= RandomThreshold(70, 80)) {
                RESPOND_BY_TRAIT(60, 70, 63, 64);
            } else {
                result = SelectChildMessage(65, message, reply);
            }
        } else {
            RESPOND_BY_TRAIT(45, 55, 66, 67);
        }
    } else if (DialogueItem(item).HasFlag(4)) {
        if (GetChildRanchingInterestPercent() >= RandomThreshold(70, 80)) {
            RESPOND_BY_TRAIT(45, 55, 71, 72);
        } else if (GetChildScholarshipAbilityPercent() >= RandomThreshold(70, 80)) {
            RESPOND_BY_TRAIT(60, 70, 68, 69);
        } else {
            result = SelectChildMessage(70, message, reply);
        }
    } else if (DialogueItem(item).HasFlag(5)) {
        if (GetChildRanchingInterestPercent() >= RandomThreshold(70, 80)) {
            RESPOND_BY_TRAIT(45, 55, 76, 77);
        } else if (GetChildScholarshipAbilityPercent() >= RandomThreshold(70, 80)) {
            RESPOND_BY_TRAIT(70, 80, 73, 74);
        } else {
            result = SelectChildMessage(75, message, reply);
        }
    } else if (DialogueItem(item).HasFlag(23)) {
        if (GetChildRanchingInterestPercent() >= RandomThreshold(70, 80)) {
            RESPOND_BY_TRAIT(45, 55, 81, 82);
        } else if (GetChildScholarshipAbilityPercent() >= RandomThreshold(70, 80)) {
            RESPOND_BY_TRAIT(60, 70, 78, 79);
        } else {
            result = SelectChildMessage(80, message, reply);
        }
    } else if (DialogueItem(item).HasFlag(7)) {
        if (item == 1135 || item == 1137 || item == 1139 || item == 1141 || item == 1143 ||
            item == 1145 || item == 1147 || item == 1149) {
            if (trait >= RandomThreshold(60, 70)) {
                if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                    RandomThreshold(50, 70)) {
                    result = SelectChildMessage(83, message, reply);
                } else {
                    result = SelectChildMessage(84, message, reply);
                }
            } else if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                       RandomThreshold(50, 70)) {
                result = SelectChildMessage(85, message, reply);
            } else {
                result = SelectChildMessage(86, message, reply);
            }
        } else {
            RESPOND_BY_TRAIT(60, 70, 87, 88);
        }
    } else if (DialogueItem(item).HasFlag(8)) {
        RESPOND_BY_TRAIT(45, 55, 89, 90);
    } else if (DialogueItem(item).HasFlag(1)) {
        if (HasReservedChildItemReply(item)) {
            if (trait >= RandomThreshold(60, 70)) {
                if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                    RandomThreshold(50, 70)) {
                    result = SelectChildMessage(91, message, reply);
                } else {
                    result = SelectChildMessage(92, message, reply);
                }
            } else if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                       RandomThreshold(50, 70)) {
                result = SelectChildMessage(93, message, reply);
            } else {
                result = SelectChildMessage(94, message, reply);
            }
        } else if (IsDish(item)) {
            if (trait >= RandomThreshold(60, 70)) {
                if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                    RandomThreshold(50, 70)) {
                    result = SelectChildMessage(95, message, reply);
                } else {
                    result = SelectChildMessage(96, message, reply);
                }
            } else if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                       RandomThreshold(50, 70)) {
                result = SelectChildMessage(97, message, reply);
            } else {
                result = SelectChildMessage(98, message, reply);
            }
        } else if (IsChildDialogueItem(item)) {
            if (trait >= RandomThreshold(60, 70)) {
                if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                    RandomThreshold(50, 70)) {
                    result = SelectChildMessage(99, message, reply);
                } else {
                    result = SelectChildMessage(100, message, reply);
                }
            } else if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                       RandomThreshold(50, 70)) {
                result = SelectChildMessage(101, message, reply);
            } else {
                result = SelectChildMessage(102, message, reply);
            }
        } else {
            RESPOND_BY_TRAIT(60, 70, 103, 104);
        }
    } else if (DialogueItem(item).HasFlag(10)) {
        if (GetChildFarmingInterestPercent() >= RandomThreshold(60, 70)) {
            if (item == 1249) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                    RESPOND_BY_TRAIT(60, 70, 111, 112);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 113, 114);
                }
            } else if (item == 1250) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                    RESPOND_BY_TRAIT(60, 70, 115, 116);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 113, 114);
                }
            } else if (ToolUsage(item) < 2000) {
                result = SelectChildMessage(105, message, reply);
            } else if (ToolUsage(item) >= 2000 && ToolUsage(item) < 7000) {
                result = SelectChildMessage(106, message, reply);
            } else {
                result = SelectChildMessage(107, message, reply);
            }
        } else if (item == 1249 || item == 1250) {
            result = SelectChildMessage(117, message, reply);
        } else if (ToolUsage(item) >= 7000) {
            result = SelectChildMessage(118, message, reply);
        } else {
            result = SelectChildMessage(119, message, reply);
        }
    } else if (DialogueItem(item).HasFlag(11)) {
        if (GetChildFarmingInterestPercent() >= RandomThreshold(60, 70)) {
            if (item == 1256) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                    RESPOND_BY_TRAIT(60, 70, 120, 121);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 122, 123);
                }
            } else if (item == 1257) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(60, 70)) {
                    RESPOND_BY_TRAIT(60, 70, 124, 125);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 122, 123);
                }
            } else if (ToolUsage(item) < 2000) {
                result = SelectChildMessage(108, message, reply);
            } else if (ToolUsage(item) >= 2000 && ToolUsage(item) < 7000) {
                result = SelectChildMessage(109, message, reply);
            } else {
                result = SelectChildMessage(110, message, reply);
            }
        } else if (item == 1256 || item == 1257) {
            result = SelectChildMessage(126, message, reply);
        } else if (ToolUsage(item) >= 7000) {
            result = SelectChildMessage(127, message, reply);
        } else {
            result = SelectChildMessage(128, message, reply);
        }
    } else if (DialogueItem(item).HasFlag(12)) {
        if (GetChildFarmingInterestPercent() >= RandomThreshold(20, 30)) {
            if (item == 1263) {
                RESPOND_BY_TRAIT(60, 70, 129, 130);
            } else if (ToolUsage(item) < 2000) {
                result = SelectChildMessage(132, message, reply);
            } else if (ToolUsage(item) >= 2000 && ToolUsage(item) < 7000) {
                result = SelectChildMessage(131, message, reply);
            } else {
                result = SelectChildMessage(133, message, reply);
            }
        } else if (item == 1263) {
            result = SelectChildMessage(134, message, reply);
        } else if (ToolUsage(item) >= 7000) {
            result = SelectChildMessage(135, message, reply);
        } else {
            result = SelectChildMessage(136, message, reply);
        }
    } else if (DialogueItem(item).HasFlag(13)) {
        if (GetChildRanchingInterestPercent() >= RandomThreshold(60, 70)) {
            if (item == 1270 || item == 1271) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                    RESPOND_BY_TRAIT(60, 70, 137, 138);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 139, 140);
                }
            } else if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                RESPOND_BY_TRAIT(60, 70, 141, 142);
            } else {
                RESPOND_BY_TRAIT(60, 70, 143, 144);
            }
        } else if (ToolUsage(item) >= 7000) {
            result = SelectChildMessage(145, message, reply);
        } else {
            result = SelectChildMessage(146, message, reply);
        }
    } else if (DialogueItem(item).HasFlag(14)) {
        if (GetChildRanchingInterestPercent() >= RandomThreshold(60, 70)) {
            // The original compares the category to the tool ID here.
            if (DialogueItem(item).Category() == 1274) {
                RESPOND_BY_TRAIT(60, 70, 147, 148);
            } else if (item == 1276 || item == 1277) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(60, 70)) {
                    RESPOND_BY_TRAIT(60, 70, 149, 150);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 151, 152);
                }
            } else {
                RESPOND_BY_TRAIT(60, 70, 153, 154);
            }
        } else {
            u32 threshold = RandomThreshold(40, 50);
            const ResidentRecord& child =
                Field<ResidentRecord>(SavedResident(EventSaveGame(), childId), 0);
            if (child.ProfileAt(46) >= threshold) {
                RESPOND_BY_TRAIT(60, 70, 155, 156);
            } else if (ToolUsage(item) >= 7000) {
                result = SelectChildMessage(157, message, reply);
            } else {
                result = SelectChildMessage(158, message, reply);
            }
        }
    } else if (item == 1266 || item == 1267) {
        if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
            RandomThreshold(40, 80)) {
            if (GetChildAthleticsAbilityPercent() >= RandomThreshold(60, 70)) {
                RESPOND_BY_TRAIT(45, 55, 159, 160);
            } else {
                RESPOND_BY_TRAIT(45, 55, 161, 162);
            }
        } else if (item == 1266) {
            if (ToolUsage(item) >= 7000) {
                result = SelectChildMessage(163, message, reply);
            } else {
                result = SelectChildMessage(164, message, reply);
            }
        } else if (ToolUsage(item) >= 7000) {
            result = SelectChildMessage(165, message, reply);
        } else {
            result = SelectChildMessage(166, message, reply);
        }
    } else if (item == 2 || item == 3) {
        RESPOND_BY_TRAIT(45, 55, 167, 168);
    } else if (item == 1) {
        if (GetChildFarmingInterestPercent() >= RandomThreshold(60, 70)) {
            if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                RESPOND_BY_TRAIT(60, 70, 169, 170);
            } else {
                RESPOND_BY_TRAIT(60, 70, 171, 172);
            }
        } else {
            RESPOND_BY_TRAIT(45, 55, 173, 174);
        }
    } else if (item == 4) {
        if (GetChildRanchingInterestPercent() >= RandomThreshold(60, 70)) {
            if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(60, 70)) {
                RESPOND_BY_TRAIT(60, 70, 175, 176);
            } else {
                RESPOND_BY_TRAIT(60, 70, 177, 178);
            }
        } else {
            RESPOND_BY_TRAIT(45, 55, 179, 180);
        }
    } else if (item == 5) {
        if (GetChildRanchingInterestPercent() >= RandomThreshold(60, 70)) {
            if (HasSickLivestock(GetEventAnimalData(EventSaveGame())) ||
                HasSickBird(GetEventAnimalData(EventSaveGame()))) {
                result = SelectChildMessage(181, message, reply);
            } else if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(60, 70)) {
                RESPOND_BY_TRAIT(60, 70, 182, 183);
            } else {
                RESPOND_BY_TRAIT(60, 70, 184, 185);
            }
        } else {
            RESPOND_BY_TRAIT(45, 55, 186, 187);
        }
    } else if (DialogueItem(item).HasFlag(15)) {
        if (ToolUsage(item) >= 7000) {
            result = SelectChildMessage(188, message, reply);
        } else {
            result = SelectChildMessage(189, message, reply);
        }
    } else if (item == 1113) {
        if (WasSpecialItemCollected(GetEventFacilityInventory(EventSaveGame()), item)) {
            if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                RandomThreshold(10, 30)) {
                RESPOND_BY_TRAIT(45, 55, 194, 195);
            } else if (affinity >= RandomThreshold(20, 30)) {
                RESPOND_BY_TRAIT(60, 70, 190, 191);
            } else {
                RESPOND_BY_TRAIT(60, 70, 192, 193);
            }
        } else {
            RESPOND_BY_TRAIT(45, 55, 194, 195);
        }
    } else if ((u32)item - 1114 <= 2 || item == 1117) {
        if (WasSpecialItemCollected(GetEventFacilityInventory(EventSaveGame()), item)) {
            if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                RandomThreshold(10, 30)) {
                RESPOND_BY_TRAIT(45, 55, 196, 197);
            } else if (affinity >= RandomThreshold(20, 30)) {
                // Both branches use the same groups, but testing affinity consumes a draw.
                RESPOND_BY_TRAIT(60, 70, 198, 199);
            } else {
                RESPOND_BY_TRAIT(60, 70, 198, 199);
            }
        } else {
            RESPOND_BY_TRAIT(45, 55, 200, 201);
        }
    } else if (item == 1128) {
        if (WasSpecialItemCollected(GetEventFacilityInventory(EventSaveGame()), item) &&
            ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                RandomThreshold(10, 30)) {
            if (affinity >= RandomThreshold(20, 30)) {
                RESPOND_BY_TRAIT(60, 70, 190, 191);
            } else {
                RESPOND_BY_TRAIT(60, 70, 192, 193);
            }
        } else {
            RESPOND_BY_TRAIT(45, 55, 202, 203);
        }
    } else if (item == 1126 || item == 1127) {
        if (WasSpecialItemCollected(GetEventFacilityInventory(EventSaveGame()), item) &&
            ResidentProfileValue(SavedResident(EventSaveGame(), childId), 0) >=
                RandomThreshold(10, 30)) {
            if (affinity >= RandomThreshold(20, 30)) {
                RESPOND_BY_TRAIT(60, 70, 204, 205);
            } else {
                RESPOND_BY_TRAIT(60, 70, 206, 207);
            }
        } else {
            RESPOND_BY_TRAIT(45, 55, 208, 209);
        }
    } else if (DialogueItem(item).HasFlag(21)) {
        if (GetChildArtInterestPercent() >= GetChildScholarshipInterestPercent()) {
            if (GetChildArtInterestPercent() >= RandomThreshold(60, 70)) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                    RESPOND_BY_TRAIT(60, 70, 210, 211);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 212, 213);
                }
            } else {
                RESPOND_BY_TRAIT(45, 55, 218, 219);
            }
        } else if (GetChildArtInterestPercent() <= GetChildScholarshipInterestPercent()) {
            if (GetChildScholarshipInterestPercent() >= RandomThreshold(60, 70)) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                    // This trait check uses the same range as the preceding stat check.
                    RESPOND_BY_TRAIT(600, 700, 214, 215);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 216, 217);
                }
            } else {
                RESPOND_BY_TRAIT(45, 55, 218, 219);
            }
        } else {
            RESPOND_BY_TRAIT(45, 55, 218, 219);
        }
    } else if (DialogueItem(item).HasFlag(20)) {
        if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
            RESPOND_BY_TRAIT(60, 70, 220, 221);
        } else {
            RESPOND_BY_TRAIT(60, 70, 222, 223);
        }
    } else if (DialogueItem(item).HasFlag(16)) {
        if (GetChildScholarshipAbilityPercent() >= RandomThreshold(60, 70)) {
            if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                RESPOND_BY_TRAIT(60, 70, 224, 225);
            } else {
                RESPOND_BY_TRAIT(60, 70, 226, 227);
            }
        } else {
            RESPOND_BY_TRAIT(60, 70, 228, 229);
        }
    } else if (DialogueItem(item).HasFlag(19)) {
        if (GetChildMusicInterestPercent() >= RandomThreshold(60, 70)) {
            if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                RESPOND_BY_TRAIT(60, 70, 230, 231);
            } else {
                RESPOND_BY_TRAIT(60, 70, 232, 233);
            }
        } else {
            RESPOND_BY_TRAIT(60, 70, 234, 235);
        }
    } else if (DialogueItem(item).HasFlag(18)) {
        switch (item) {
        case 1129:
            if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 25) >= 70) {
                RESPOND_BY_TRAIT(60, 70, 236, 237);
            } else {
                RESPOND_BY_TRAIT(60, 70, 238, 239);
            }
            break;
        case 1130:
            if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 20) >= 70) {
                RESPOND_BY_TRAIT(60, 70, 240, 241);
            } else if (GetChildMusicInterestPercent() >= RandomThreshold(60, 70)) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                    RESPOND_BY_TRAIT(60, 70, 230, 231);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 232, 233);
                }
            } else {
                RESPOND_BY_TRAIT(60, 70, 242, 243);
            }
            break;
        case 1131:
            if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 11) >= 70) {
                RESPOND_BY_TRAIT(60, 70, 244, 245);
            } else if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 13) >= 70) {
                RESPOND_BY_TRAIT(60, 70, 246, 247);
            } else if (GetChildAthleticsInterestPercent() >= RandomThreshold(60, 70)) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                    RESPOND_BY_TRAIT(60, 70, 248, 249);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 250, 251);
                }
            } else {
                RESPOND_BY_TRAIT(45, 55, 252, 253);
            }
            break;
        case 1132:
            if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 28) >= 70) {
                RESPOND_BY_TRAIT(60, 70, 254, 255);
            } else if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 26) >= 70) {
                RESPOND_BY_TRAIT(60, 70, 256, 257);
            } else {
                RESPOND_BY_TRAIT(45, 55, 258, 259);
            }
            break;
        case 1133:
            if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 9) >= 70) {
                RESPOND_BY_TRAIT(60, 70, 260, 261);
            } else if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 20) >= 70) {
                RESPOND_BY_TRAIT(60, 70, 262, 263);
            } else if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 27) >= 70) {
                RESPOND_BY_TRAIT(60, 70, 264, 265);
            } else if (GetChildMusicInterestPercent() >= RandomThreshold(60, 70)) {
                if (GetChildStats(EventSaveGame())->ScholarshipAbility() >= RandomThreshold(600, 700)) {
                    RESPOND_BY_TRAIT(60, 70, 230, 231);
                } else {
                    RESPOND_BY_TRAIT(60, 70, 232, 233);
                }
            } else {
                RESPOND_BY_TRAIT(45, 55, 266, 267);
            }
            break;
        case 1134:
            if (ResidentProfileValue(SavedResident(EventSaveGame(), childId), 22) >= 70 ||
                ResidentProfileValue(SavedResident(EventSaveGame(), childId), 23) >= 70) {
                RESPOND_BY_TRAIT(60, 70, 268, 269);
            } else {
                RESPOND_BY_TRAIT(45, 55, 270, 271);
            }
            break;
        }
    }
    return result;
}

#undef RESPOND_BY_TRAIT
