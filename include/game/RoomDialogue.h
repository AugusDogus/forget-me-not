#ifndef GAME_ROOM_DIALOGUE_H
#define GAME_ROOM_DIALOGUE_H

#include "dolphin/types.h"

namespace RoomDialogue {

enum { EntryCount = 48, VariantCount = 93, OptionCount = 3, NoEntry = 49 };

struct Range {
    s16 firstMessage;
    s16 first;
    s16 count;
};

// The same actions are used for the line itself and for each selectable answer.
enum Action {
    AddScore,
    UseOption,
    ShowVariant,
    ChooseEntry,
    EnterState10,
    EnterState21,
    End = 7
};

struct Response {
    s16 action;
    s16 value;
};

struct Variant {
    Response options[OptionCount];
    Response response;
    s16 group;
    s16 number;
    s16 field14;
};

} // namespace RoomDialogue

extern const RoomDialogue::Range roomDialogueRanges[RoomDialogue::EntryCount];
extern const RoomDialogue::Variant roomDialogueVariants[RoomDialogue::VariantCount];

#endif
