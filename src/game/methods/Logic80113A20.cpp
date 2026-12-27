#include "game/Clz.h"
#include "game/Dialogue.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "data/dialogue.h"
#include "game/EventInterpreter.h"
#include "game/SaveGame.h"
#endif

u8 showDialogueOverlay;
bool actorBlocked;
u8 dialogueMode;
u8 childDialogueBlocked;
u16 actionStep;
s16 lbl_8034934E;
s32 priceIndex;
u32 lbl_80349354;
f32 actionTimer;
s32 offerItem;
s32 heldItem;
s32 returnGift;
s32 dialogueEvent;

extern "C" {
#ifdef AWL_HOST
extern DialogueTopic residentDialogueTopics[kDialogueTopicCount];
const void* GetEventDialogueScript(EventManager* scripts, s32 asset);
#else
extern DialogueTopic residentDialogueTopics[];
extern void* gSaveGame;
extern u8* gEventManager;
const void* GetEventDialogueScript(void* scripts, s32 asset);
#endif
extern u32 lbl_802FBBE4[6];

s32 FindResidentDialogueAsset(s32 actor);
bool CanStartResidentDialogue(RoomActors*, s32 actor);
}

#ifndef AWL_HOST
static inline u8 IsPending(u32 offset, u32 bit) {
    return Field<PackedArray>(gSaveGame, offset).Get(bit) ? 1 : 0;
}

static inline bool CounterAbove(const s32& limit) {
    return Field<s16>(gSaveGame, 0x29C6C) > limit;
}
#endif

static inline void ResetDialogue() {
    childDialogueBlocked = 0;
    actionStep = 0;
    lbl_8034934E = 0;
    priceIndex = 0;
    lbl_802FBBE4[0] = 0;
    lbl_802FBBE4[1] = 0;
    lbl_802FBBE4[2] = 0;
    showDialogueOverlay = 0;
    offerItem = 0;
#ifdef AWL_HOST
    heldItem = gSaveGame->player.item;
#else
    heldItem = Field<s32>(gSaveGame, 0x11CC4);
#endif
    returnGift = 0;
    dialogueEvent = 406;
}

extern "C" void PrepareResidentDialogue(s32 actor, u8 mode) {
#ifdef AWL_HOST
    LimitedValue<s16>& dishes = gSaveGame->pendingDishes;
    if (actor == 25 && dishes.value > 0 && !gSaveGame->eventFlags.greetings.Test(1)) {
        gSaveGame->eventFlags.greetings.Set(1);
        dishes.Set(dishes.value - 1);
    }
    const void* packed = GetEventDialogueScript(gEventManager, FindResidentDialogueAsset(actor));
    awl::data::decodeDialogue(residentDialogueTopics, packed);
#else
    if (actor == 25 && CounterAbove(0) && !IsPending(0x12394, 1)) {
        Field<PriorityMask>(gSaveGame, 0x12394)[1].Set();
        s16& value = Field<s16>(gSaveGame, 0x29C6C);
        if (Field<s16>(gSaveGame, 0x29C70) < value) {
            --value;
        }
    }

    void* scripts = gEventManager;
    DecodeClz(residentDialogueTopics, GetEventDialogueScript(scripts, FindResidentDialogueAsset(actor)));
#endif
    bool blocked = !CanStartResidentDialogue(roomActors, actor);
    dialogueMode = mode;
    actorBlocked = blocked;
    ResetDialogue();
}

extern "C" {

s32 SelectResidentTopicLine(s32 actor, s32 topic, s32* bank, s32* message);
void AcceptSepiliaProposal(s32* bank, s32* message);
void AcceptMuumuuProposal(s32* bank, s32* message);
void AcceptNamiProposal(s32* bank, s32* message);
void DeclineSepiliaProposal(s32* bank, s32* message);
void DeclineMuumuuProposal(s32* bank, s32* message);
void DeclineNamiProposal(s32* bank, s32* message);
}

#ifdef AWL_HOST
static void AdvanceDialogueCounter() {
    LimitedValue<s16>& counter = gSaveGame->dialogueCounter;
    counter.Set(counter.value + 1);
    gSaveGame->eventFlags.pending.PackedArray::operator[](1).value = 0;
}
#else
static inline void ClearPending(const PriorityBit& bit) {
    const_cast<PriorityBit&>(bit).value = 0;
}

struct DialogueCounter {
    s16 value;
    s16 maximum;
    s16 minimum;

    void Add(const int& delta) {
        if (delta < 0) {
            if (minimum - delta <= value) {
                value += delta;
            } else {
                value = minimum;
            }
        } else {
            s16 current = value;
            if (delta <= maximum - current) {
                value = current + delta;
            } else {
                value = maximum;
            }
        }
    }
};
#endif

extern "C" void ResolveFirstDialogueReply(s32 actor, u32 selection, s32* bank, s32* message) {
    s32 topic = selection / 6;
    s32 index = selection % 6 % 3;
    if (topic == 72) {
        *bank = 28;
        *message = 150;
#ifdef AWL_HOST
        AdvanceDialogueCounter();
#else
        Field<DialogueCounter>(gSaveGame, 0x29C72).Add(1);
        ClearPending(Field<PriorityMask>(gSaveGame, 0x123B4)[1]);
#endif
        return;
    }
    u8 action = residentDialogueTopics[topic].initial[index].action[1];
    if (action >= 12 && action <= 46 && actorBlocked) {
        SelectResidentTopicLine(actor, 157, bank, message);
        return;
    }
    if (selection == 948) {
        switch (actor) {
        case 2:
            AcceptSepiliaProposal(bank, message);
            break;
        case 3:
            AcceptMuumuuProposal(bank, message);
            break;
        case 4:
        default:
            AcceptNamiProposal(bank, message);
            break;
        }
    } else {
        *bank = residentDialogueTopics[topic].initial[index].line[1].bank;
        if (residentDialogueTopics[topic].initial[index].line[1].id == 0xFFFF) {
            *message = 0;
        } else {
            *message = residentDialogueTopics[topic].initial[index].line[1].id;
        }
    }
}

extern "C" void ResolveSecondDialogueReply(s32 actor, u32 selection, s32* bank, s32* message) {
    s32 topic = selection / 6;
    s32 index = selection % 6 % 3;
    if (topic == 72) {
        u8 responses[] = {151, 153, 155, 157, 159, 161, 163, 165, 167, 169, 150};
        *bank = 28;
#ifdef AWL_HOST
        *message = responses[gSaveGame->dialogueCounter.value];
        AdvanceDialogueCounter();
#else
        *message = responses[Field<DialogueCounter>(gSaveGame, 0x29C72).value];
        Field<DialogueCounter>(gSaveGame, 0x29C72).Add(1);
        ClearPending(Field<PriorityMask>(gSaveGame, 0x123B4)[1]);
#endif
        return;
    }
    u8 action = residentDialogueTopics[topic].initial[index].action[2];
    if (action >= 12 && action <= 46 && actorBlocked) {
        SelectResidentTopicLine(actor, 157, bank, message);
        return;
    }
    if (selection == 948) {
        switch (actor) {
        case 2:
            DeclineSepiliaProposal(bank, message);
            break;
        case 3:
            DeclineMuumuuProposal(bank, message);
            break;
        case 4:
        default:
            DeclineNamiProposal(bank, message);
            break;
        }
    } else {
        *bank = residentDialogueTopics[topic].initial[index].line[2].bank;
        if (residentDialogueTopics[topic].initial[index].line[2].id == 0xFFFF) {
            *message = 0;
        } else {
            *message = residentDialogueTopics[topic].initial[index].line[2].id;
        }
    }
}
