#ifndef GAME_PLAYER_STATE_EVENT_H
#define GAME_PLAYER_STATE_EVENT_H

#include "game/FieldEvent.h"
#include "game/PlayerFields.h"

#ifdef AWL_HOST
typedef FieldStateEvent PlayerStateEvent;
#define PLAYER_EVENT_SENDER(event) static_cast<s32>((event)->field00)
#define PLAYER_ID(self) (Player(self).id)
#else
typedef FieldEvent PlayerStateEvent;
#define PLAYER_EVENT_SENDER(event) ((event)->sender)
#define PLAYER_ID(self) (Field<ActorId*>(self, 0x14)->id)
#endif

#endif
