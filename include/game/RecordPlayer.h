#ifndef GAME_RECORD_PLAYER_H
#define GAME_RECORD_PLAYER_H

#include "game/RecordPlayerSelection.h"

struct RecordPlayer {
    RecordPlayerSelection* selection;
    u16 archive;
    u8* buffer;
};

extern "C" {
extern RecordPlayer* gRecordPlayer;
RecordPlayer* ConstructRecordPlayer(RecordPlayer*, RecordPlayerSelection*);
RecordPlayer* DestroyRecordPlayer(RecordPlayer*, s16);
}

#endif
