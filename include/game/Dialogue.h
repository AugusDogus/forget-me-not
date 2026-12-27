#ifndef GAME_DIALOGUE_H
#define GAME_DIALOGUE_H

#include "dolphin/types.h"

struct DialogueLine {
    u16 bank;
    u16 id;
};

struct DialogueEntry {
    DialogueLine line[4];
    u8 action[4];
};

struct DialogueRepeat {
    DialogueLine line;
    u8 action;
    u8 field05;
};

struct DialogueTopic {
    DialogueEntry initial[3];
    DialogueRepeat repeat[3];
};

enum { kDialogueTopicCount = 409 };

#endif
