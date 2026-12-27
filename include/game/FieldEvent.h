#ifndef GAME_FIELD_EVENT_H
#define GAME_FIELD_EVENT_H

#include "game/Directions.h"
#include "game/Field.h"
#include "game/FieldActor.h"

struct FieldEvent {
    s32 sender;
    s32 kind;
    uaddr data;
    s32 item;
    s32 target;
    s32 type;
    s32 group;
    s32 room;
    Vec position;
    f32 radius;

    FieldEvent(s32 id, s32 event, s32 from, const void* value = NULL)
        : sender(from), kind(event), data(reinterpret_cast<uaddr>(value)), item(0),
          target(id), type(-1), group(-1), room(0), position(origin), radius(0.0f) {}

    virtual ~FieldEvent() {}
    s32 Send();
};

#ifdef AWL_HOST
#include "game/State.h"

// FieldEvent has a native vptr. State handlers expect the sender and kind first.
struct FieldStateEvent : StateEvent {
    explicit FieldStateEvent(const FieldEvent& message) : data(message.data), item(message.item) {
        field00 = message.sender;
        kind = message.kind;
    }

    uaddr data;
    s32 item;
};

static inline s32 NotifyFieldChange(const ActorId* self) {
    return FieldEvent(1, 28, self->id).Send();
}
#else
static inline s32 NotifyFieldChange(void* self) {
    return FieldEvent(1, 28, Field<ActorId*>(self, 0x14)->id).Send();
}
#endif

#endif
