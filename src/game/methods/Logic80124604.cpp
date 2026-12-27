#include "game/Dialogue.h"
#include "game/Random.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/SaveGame.h"
typedef Cast::Actor ActorAction;
#else
struct ActorAction;
struct SaveGame;

struct EventInterpreter {
    u8 data[0x4480];
};

struct EventManager {
    u8 field00[0x60];
    EventInterpreter script;
};
#endif

extern "C" {
extern DialogueTopic residentDialogueTopics[];
#ifdef AWL_HOST
extern bool residentDialogueBlocked;
bool HasChildSeenTopicLine(ResidentSave* resident, s32 topic, s32 index);
#else
extern EventManager* gEventManager;
extern SaveGame* gSaveGame;
extern u8 residentDialogueBlocked;
u8 HasChildSeenTopicLine(ResidentSave* resident, s32 topic, s32 index);
void IncrementResidentTalkCount(ResidentSave*);
#endif
extern s32 residentDialogueEventId;
void MarkChildTopicLineSeen(ResidentSave*, s32 topic, s32 index);
void OnChildDialogueTopicSelected(s32 topic);
void ResetEventScene(EventInterpreter* script);
bool TryStartEventById(EventManager* manager, s32 event, s32 first, s32 second);
s32 ApplyChildDialogueAction(u32 action, ActorAction* player, ActorAction* target);
}

static inline u32 RandomThreshold(const u32& low, const u32& high) {
    u32 start = low;
    return start + NextRandom() % (high - start + 1);
}

extern "C" s32 SelectChildMessage(s32 topic, s32* bank, s32* message) {
    s32 index;
    s32 initialCount;
    s32 repeatCount;
    s32 result;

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
            if (!HasChildSeenTopicLine(SavedResident(gSaveGame, 1), topic, index)) {
                break;
            }
        }
    } else {
        index = 0;
    }

    if (index < initialCount) {
        MarkChildTopicLineSeen(SavedResident(gSaveGame, 1), topic, index);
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
        IncrementResidentTalkCount(SavedResident(gSaveGame, 1));
        OnChildDialogueTopicSelected(topic);
    } else {
        *bank = 42;
        *message = 0;
    }
    return result;
}

static inline void SelectReply(u32 selection, s32* bank, s32* message, s32 option) {
    s32 topic = selection / 6;
    const DialogueEntry* entries = residentDialogueTopics[topic].initial;
    s32 index = selection % 6 % 3;
    u32 action = entries[index].action[option];
    if (action >= 12 && action <= 46 && residentDialogueBlocked) {
        SelectChildMessage(406, bank, message);
        return;
    }
    *bank = residentDialogueTopics[topic].initial[index].line[option].bank;
    if (residentDialogueTopics[topic].initial[index].line[option].id == 0xFFFF) {
        *message = -1;
    } else {
        *message = residentDialogueTopics[topic].initial[index].line[option].id;
    }
}

extern "C" void SelectFirstChildReply(u32 selection, s32* bank, s32* message) {
    SelectReply(selection, bank, message, 1);
}

extern "C" void SelectSecondChildReply(u32 selection, s32* bank, s32* message) {
    SelectReply(selection, bank, message, 2);
}

extern "C" void SelectThirdChildReply(u32 selection, s32* bank, s32* message) {
    SelectReply(selection, bank, message, 3);
}

static inline void RunDialogueEvent() {
    ResetEventScene(&gEventManager->script);
    TryStartEventById(gEventManager, residentDialogueEventId, 0, 0);
}

extern "C" s32 RunChildDialogueLineAction(u32 selection, ActorAction* player, ActorAction* target) {
    s32 result = -1;
    s32 topic = selection / 6;
    s32 index = selection % 6 % 3;
    if (residentDialogueEventId != 406) {
        RunDialogueEvent();
    } else if (selection % 6 / 3 == 0) {
        result = ApplyChildDialogueAction(residentDialogueTopics[topic].initial[index].action[0], player, target);
    } else {
        result = ApplyChildDialogueAction(residentDialogueTopics[topic].repeat[index].action, player, target);
    }
    return result;
}

static inline s32 RunDialogueAction(u32 selection, ActorAction* player, ActorAction* target, s32 option) {
    s32 result = -1;
    s32 topic = selection / 6;
    s32 index = selection % 6 % 3;
    if (residentDialogueEventId != 406) {
        RunDialogueEvent();
    } else {
        // All three replies check the first action before dispatching the chosen action.
        u8 action = residentDialogueTopics[topic].initial[index].action[1];
        if (action >= 12 && action <= 46 && residentDialogueBlocked) {
            result = 0;
        } else {
            result = ApplyChildDialogueAction(residentDialogueTopics[topic].initial[index].action[option], player, target);
        }
    }
    return result;
}

extern "C" s32 RunFirstChildReplyAction(u32 selection, ActorAction* player, ActorAction* target) {
    return RunDialogueAction(selection, player, target, 1);
}

extern "C" s32 RunSecondChildReplyAction(u32 selection, ActorAction* player, ActorAction* target) {
    return RunDialogueAction(selection, player, target, 2);
}

extern "C" s32 RunThirdChildReplyAction(u32 selection, ActorAction* player, ActorAction* target) {
    return RunDialogueAction(selection, player, target, 3);
}
