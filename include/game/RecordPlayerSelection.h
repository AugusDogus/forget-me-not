#ifndef GAME_RECORD_PLAYER_SELECTION_H
#define GAME_RECORD_PLAYER_SELECTION_H

#include "game/SaveRecord.h"
#include "dolphin/types.h"

struct RecordPlayerSelection : SaveRecord {
    RecordPlayerSelection();
    virtual ~RecordPlayerSelection() {}
    virtual void Transfer(void*);

    s32 recordIndex;
    bool enabled;
};

#endif
