#include "game/Directions.h"
#include "game/Field.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/states/ObjectFarm.h"

extern "C" {
bool IsDialogueWindowActive();
s32 GetNeighboringFarmPlotId(CropGroup*, s32, u32);

void DispatchPendingFarmEvents(ObjectFarm* self) {
    if (self->flags[1].value && !IsDialogueWindowActive()) {
        self->flags[1].value = 0;
        FieldEvent(1, 28, self->id).Send();
    }
    if (self->result) {
        --self->result;
        s32 id = GetNeighboringFarmPlotId(self->plot, self->field75, self->result);
        if (id) {
            FieldEvent(id, 51, self->id).Send();
        }
    }
}
}
#else
struct FarmEvent {
    s32 sender;
    s32 type;
    s32 flags;
    s32 state;
    s32 item;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    FarmEvent(s32 itemId, s32 eventType, s32 senderId)
        : sender(senderId), type(eventType), flags(0), state(0), item(itemId), target(-1),
          index(-1), object(0), position(origin), angle(0.0f) {}

    virtual ~FarmEvent() {}
};

extern "C" {
s32 SendActorMessage(FarmEvent*);
s32 GetNeighboringFarmPlotId(void*, s32, u32);
extern void* gDialogTask;
}

struct FarmActor {
    u8 prefix[0x14];
    u8* handle;
    u8 data[0x70 - 0x18];
    void* grid;
    u8 plot;
    u8 index;
    s8 phase;
    s8 action;
    u8 direction;
    u8 data2[0x8C - 0x79];
    PriorityMask flags;
};

extern "C" void DispatchPendingFarmEvents(FarmActor* self) {
    bool pending = self->flags[1].value != 0;
    if (pending && Field<s32>(gDialogTask, 0x48) == 0) {
        self->flags[1].value = 0;
        FarmEvent event(1, 28, Field<s32>(self->handle, 4));
        SendActorMessage(&event);
    }
    if (self->direction) {
        --self->direction;
        s32 id = GetNeighboringFarmPlotId(self->grid, self->index, self->direction);
        if (id) {
            FarmEvent event(id, 51, Field<s32>(self->handle, 4));
            SendActorMessage(&event);
        }
    }
}
#endif
