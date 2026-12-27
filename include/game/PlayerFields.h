#ifndef GAME_PLAYER_FIELDS_H
#define GAME_PLAYER_FIELDS_H

#include "game/Field.h"

// Player callbacks recovered from different translation units view the same
// object. Preserve their exact console loads while using named host members.
#ifdef AWL_HOST
#include "game/PlayerActor.h"
inline PlayerActor& Player(void* self) {
    return *static_cast<PlayerActor*>(self);
}

inline PlayerActor& Player(ObjectSyosakuState* self) {
    return *static_cast<PlayerActor*>(self);
}

#define PLAYER_FIELD(self, member, type, offset) (Player(self).member)
#define PLAYER_PLAYBACK(self) (&Player(self).display->playback)
#else
#define PLAYER_FIELD(self, member, type, offset) Field<type>(self, offset)
#define PLAYER_PLAYBACK(self) (Field<u8*>(self, 0xBC) + 0x54)
#endif

#endif
