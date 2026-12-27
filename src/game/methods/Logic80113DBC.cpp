#include "game/Dialogue.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/RoomGroup.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#endif

struct ActorAction;

extern "C" {
extern DialogueTopic residentDialogueTopics[];
#ifndef AWL_HOST
extern u8* gEventManager;
extern void* gSaveGame;
extern void* gSceneController;
#endif
extern u8 showDialogueMoneyPanel;
extern u8 residentDialogueBlocked;
extern s32 residentDialogueEventId;

u8 HasResidentSeenTopicLine(ResidentSave* resident, s32 topic, s32 index);
void MarkResidentGreeted(ResidentSave*);
void MarkResidentTopicLineSeen(ResidentSave*, s32 topic, s32 index);
#ifndef AWL_HOST
void IncrementResidentTalkCount(ResidentSave*);
#endif
void SetResidentDialogueArguments(s32 actor, s32 topic);
s32 SelectResidentTopicLine(s32 actor, s32 topic, s32* bank, s32* message);
void ResetEventScene(void* script);
bool TryStartEventById(void* scripts, s32 event, s32 first, s32 second);
s32 ApplyResidentDialogueAction(s32 actor, s32 action, ActorAction* player, ActorAction* target);
}

static inline u32 RandomThreshold(const u32& low, const u32& high) {
    u32 start = low;
    return start + NextRandom() % (high - start + 1);
}

extern "C" s32 SelectResidentTimeGreeting(s32 actor, s32* bank, s32* message) {
    s32 result = -1;
#ifdef AWL_HOST
    s32 groupId = RoomInfo(gSceneController->currentMode).Group();
    RoomGroup group(groupId);
    if (!SavedResident(gSaveGame, actor)->greeted) {
#else
    s32 groupId = RoomInfo(Field<s32>(gSceneController, 0x68)).Group();
    RoomGroup group(groupId);
    if (!Field<u8>(SavedResident(gSaveGame, actor), 0xD)) {
#endif
        if (group.HasMember(actor)) {
            if (gClock->Hour() < 4) {
                result = SelectResidentTopicLine(actor, 11, bank, message);
            } else {
                result = SelectResidentTopicLine(actor, 12, bank, message);
            }
        } else if (groupId != 0) {
            if (gClock->Hour() < 4) {
                result = SelectResidentTopicLine(actor, 13, bank, message);
            } else {
                result = SelectResidentTopicLine(actor, 14, bank, message);
            }
        } else if (gClock->Hour() < 4) {
            result = SelectResidentTopicLine(actor, 10, bank, message);
        } else if (gClock->Hour() < 12) {
            result = SelectResidentTopicLine(actor, 7, bank, message);
        } else if (gClock->Hour() < 18) {
            result = SelectResidentTopicLine(actor, 8, bank, message);
        } else {
            result = SelectResidentTopicLine(actor, 9, bank, message);
        }
        MarkResidentGreeted(SavedResident(gSaveGame, actor));
    }
    return result;
}

static inline void RunDialogueEvent() {
#ifdef AWL_HOST
    ResetEventScene(&gEventManager->script);
#else
    ResetEventScene(gEventManager + 0x60);
#endif
    TryStartEventById(gEventManager, residentDialogueEventId, 0, 0);
}

extern "C" s32 RunResidentDialogueLineAction(s32 actor, u32 selection, ActorAction* player, ActorAction* target) {
    s32 result = -1;
    s32 topic = selection / 6;
    s32 index = selection % 6 % 3;
    if (residentDialogueEventId != 406) {
        RunDialogueEvent();
    } else if (selection % 6 / 3 == 0) {
        result = ApplyResidentDialogueAction(actor, residentDialogueTopics[topic].initial[index].action[0], player, target);
    } else {
        result = ApplyResidentDialogueAction(actor, residentDialogueTopics[topic].repeat[index].action, player, target);
    }
    return result;
}

static inline s32 RunDialogueAction(s32 actor, u32 selection, ActorAction* player, ActorAction* target,
                                    s32 option) {
    s32 result = -1;
    s32 topic = selection / 6;
    s32 index = selection % 6 % 3;
    if (residentDialogueEventId != 406) {
        RunDialogueEvent();
    } else {
        u8 action = residentDialogueTopics[topic].initial[index].action[option];
        if (action >= 12 && action <= 46 && residentDialogueBlocked) {
            result = 0;
        } else {
            result = ApplyResidentDialogueAction(actor, action, player, target);
        }
    }
    return result;
}

extern "C" s32 RunFirstDialogueReplyAction(s32 actor, u32 selection, ActorAction* player, ActorAction* target) {
    return RunDialogueAction(actor, selection, player, target, 1);
}

extern "C" s32 RunSecondDialogueReplyAction(s32 actor, u32 selection, ActorAction* player, ActorAction* target) {
    return RunDialogueAction(actor, selection, player, target, 2);
}

extern "C" s32 RunThirdDialogueReplyAction(s32 actor, u32 selection, ActorAction* player, ActorAction* target) {
    return RunDialogueAction(actor, selection, player, target, 3);
}

extern "C" s32 SelectResidentTopicLine(s32 actor, s32 topic, s32* bank, s32* message) {
    s32 index;
    s32 initialCount;
    s32 repeatCount;
    s32 result;
    if (topic == 72) {
        u8 responses[] = {149, 152, 154, 156, 158, 160, 162, 164, 166, 168, 150};
        result = 432;
        *bank = 28;
#ifdef AWL_HOST
        *message = responses[gSaveGame->dialogueCounter.value];
#else
        *message = responses[Field<s16>(gSaveGame, 0x29C72)];
#endif
    } else {
        // The first three lines play once each. Pick repeats at random after that.
        initialCount = 0;
        for (s32 i = repeatCount = 0; i < 3; ++i) {
            if (residentDialogueTopics[topic].initial[i].line[0].id != 0xFFFF) {
                ++initialCount;
            }
            if (residentDialogueTopics[topic].repeat[i].line.id != 0xFFFF) {
                ++repeatCount;
            }
        }

        if (initialCount > 0) {
            for (index = 0; index < initialCount; ++index) {
                if (!HasResidentSeenTopicLine(SavedResident(gSaveGame, actor), topic, index)) {
                    break;
                }
            }
        } else {
            index = 0;
        }

        if (index < initialCount) {
            MarkResidentTopicLineSeen(SavedResident(gSaveGame, actor), topic, index);
            result = index + topic * 6;
            *bank = residentDialogueTopics[topic].initial[index].line[0].bank;
            if (residentDialogueTopics[topic].initial[index].line[0].id == 0xFFFF) {
                *message = -1;
            } else {
                *message = residentDialogueTopics[topic].initial[index].line[0].id;
            }
        } else if (repeatCount < 1) {
            result = -1;
        } else {
            s32 base = topic * 6;
            s32 choice = RandomThreshold(1, repeatCount) - 1;
            result = base + choice;
            result += 3;
            *bank = residentDialogueTopics[topic].repeat[choice].line.bank;
            if (residentDialogueTopics[topic].repeat[choice].line.id == 0xFFFF) {
                *message = -1;
            } else {
                *message = residentDialogueTopics[topic].repeat[choice].line.id;
            }
        }

        if (*bank >= 70 || *message == -1) {
            *bank = 42;
            result = -1;
            *message = 0;
        }
        if (result != -1) {
            IncrementResidentTalkCount(SavedResident(gSaveGame, actor));
            SetResidentDialogueArguments(actor, topic);
            s32 variant = result % 6;
            if (topic < 3) {
                showDialogueMoneyPanel = 1;
            } else if (topic == 3 && variant < 3) {
                showDialogueMoneyPanel = 1;
            }
        } else {
            *bank = 42;
            *message = 0;
        }
    }
    return result;
}
