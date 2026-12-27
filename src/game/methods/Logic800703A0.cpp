#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"

struct DialogAction {
    s32 type;
    void* vtable;
    Resident* resident;
    bool alternateAction;
    bool alternateDialog;
    s32 index;
    s32 state;
    GameTime next;

    s32 Kind() const {
        s32 kind = 26;
        if (index < 2) {
            kind = 25;
        }
        return kind;
    }

    s32 Sender() const {
        return Field<s32>(Field<void*>(resident, 0x14), 4);
    }
};

struct DialogEvent {
    s32 sender;
    s32 type;
    s32 command;
    s32 state;
    s32 actor;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    DialogEvent(s32 source, s32 kind)
        : sender(source), type(kind), command(0), state(0), actor(1), target(-1), index(-1),
          object(0), position(origin), angle(0.0f) {}

    virtual ~DialogEvent() {}
};

extern "C" {
s32 SendActorMessage(const DialogEvent&);
s32 StartResidentPartnerDialogue(Resident*, bool, s32);
s32 FindResidentRoomPartner(Resident*, bool, s32);

s32 AdvanceResidentPartnerDialogue(DialogAction* self) {
    GameTime now = *gClock;
    switch (self->state) {
    case 0:
        if (self->next <= now) {
            if (FindResidentRoomPartner(self->resident, self->alternateDialog, 0) == 0) {
                s32 result = SendActorMessage(DialogEvent(self->Sender(), self->Kind()));
                if (result == 0 && static_cast<u8>(StartResidentPartnerDialogue(
                                       self->resident, self->alternateDialog, self->index))) {
                    ++self->index;
                    self->state = 1;
                    return 1;
                }
                self->next.AddMinutes(1);
            } else {
                self->state = 3;
                return 1;
            }
        }
        break;
    case 1:
        break;
    case 2:
        SendActorMessage(DialogEvent(self->Sender(), 28));
        if (self->index == 3) {
            self->state = 3;
        } else {
            self->state = 0;
            self->next = now;
            self->next.AddMinutes(10);
        }
        return 1;
    }
    return 0;
}
}
