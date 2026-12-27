#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"

struct ActionArgs {
    s32 type;
    u8 data[0x14];

    ActionArgs() : type(0) {}
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
void ApplyResidentMotionMode(void*, void*, s32);

s32 TryFinishChildInteractionDialogue(u8* self) {
    if (Field<s32>(self, 0xC) == 1) {
        ApplyResidentMotionMode(Field<void*>(self, 8), self + 0x10, 0);
        ActionArgs args;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(0, resident + 0x2D8, resident, &args);
        return 1;
    }
    return 0;
}
}

struct Event {
    s32 sender;
    s32 type;
};

struct EventParameters {
    s32 first;
    s32 second;
};

extern "C" {
extern void* gEventManager;
void ChooseChildInteractionDialogue(EventParameters*, void*);
bool TryStartEventById(void*, s32, s32, s32);

s32 HandleChildInteractionDialogueEvent(void* self, const Event* event) {
    if (Field<s32>(self, 0xC) == 0 && event->type == 28 && event->sender == 1) {
        void* manager = gEventManager;
        EventParameters args;
        ChooseChildInteractionDialogue(&args, self);
        if (TryStartEventById(manager, 404, args.first, args.second)) {
            Field<s32>(self, 0xC) = 1;
            return 0;
        }
    }
    return 3;
}
}

extern "C" {
extern void* gRuntimeState;
s32 SetChildCarryTicks(Resident*, s32);
}

struct Class_802A93A0 : ResidentAction {
    virtual ~Class_802A93A0();
    bool Handle(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A93A0::~Class_802A93A0() {
    Field<s32>(gRuntimeState, 0x580) = -1;
    SetChildCarryTicks(resident, 0);
}
