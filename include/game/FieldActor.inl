#ifndef GAME_FIELD_ACTOR_INL
#define GAME_FIELD_ACTOR_INL

#include "game/FieldActor.h"
#include "game/TaskCallbacks.inl"

inline s32 EventTarget::Receive(ItemMessage*) {
    return 0;
}

inline void ActorId::GetTarget(TargetId* target) {
    target->kind = -1;
    target->index = -1;
}

inline LinkedActor::~LinkedActor() {}

inline PositionedActor::~PositionedActor() {}

#endif
