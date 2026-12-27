#ifndef GAME_DIALOGUE_TABLES_H
#define GAME_DIALOGUE_TABLES_H

#include "dolphin/types.h"

struct EventDialogue {
    s32 flag;
    s32 actor;
    s32 topic;
};

struct ChildEvent {
    u32 flag;
    s32 group;
};

struct DialogueTimes {
    u8 startHour;
    u8 startMinute;
    // Five rules store a nonzero hour here, but the time check skips this pair.
    u8 field23[2];
    u8 endHour;
    u8 endMinute;
};

struct DialogueRule {
    s32 actor;
    s32 spouse;
    s32 locations[4];
    s32 rooms[2];
    u8 chapters; // Chapter 0 uses bit 5. Chapter 5 uses bit 0.
    DialogueTimes time;
    s32 condition;
    s32 topic;
};

enum { kChildDialogueActors = 32 };
typedef u16 ChildDialogueRow[kChildDialogueActors + 1];

extern "C" {
extern const s32 partnerActors[4];
extern const EventDialogue eventDialogue[41];
extern const ChildEvent childEvents[2];
extern const DialogueRule dialogueRules[138];
extern const s32 giftMenuItems[6];
extern const u8 topic72Replies[11];
extern const u8 topic72Messages[11];
extern const ChildDialogueRow childOtherLinesA[6];
extern const ChildDialogueRow childOtherLinesB[6];
extern const ChildDialogueRow childOtherLinesC[6];
extern const ChildDialogueRow childPreferredLinesA[6];
extern const ChildDialogueRow childPreferredLinesB[6];
extern const s32 childActorOrder[kChildDialogueActors];
#ifdef AWL_HOST
u16 SelectChildOtherResidentLineA(s32 actor, s32* message, s32* reply);
u16 SelectChildOtherResidentLineB(s32 actor, s32* message, s32* reply);
u16 SelectChildOtherResidentLineC(s32 actor, s32* message, s32* reply);
u16 SelectChildPreferredResidentLineA(s32 actor, s32* message, s32* reply);
u16 SelectChildPreferredResidentLineB(s32 actor, s32* message, s32* reply);
#endif
extern s32 dialogueActorOrder[37];
}

#endif
