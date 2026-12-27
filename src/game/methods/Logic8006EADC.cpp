#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/ResidentChild.h"
#include "game/RuntimeState.h"
#endif

struct Class_802A8E0C {
    explicit Class_802A8E0C(s32 id);

    virtual ~Class_802A8E0C() {}

    u32 Value() const;
    s32 id;
    const void* entry;
};

struct Event {
    s32 sender;
    s32 type;
};

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

extern "C" {
extern u32 lbl_80346E40, lbl_80346E44;
extern u32 lbl_80346E48, lbl_80346E4C;
extern u32 lbl_80346E50, lbl_80346E54;
extern void* gDialogTask;
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
void TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
extern const s32 lbl_8024F3BC[2][3];
#ifndef AWL_HOST
extern void* gRuntimeState;
s32 GetHeldChildStickUpCount(Resident*);
s32 GetHeldChildYButtonCount(Resident*);
s32 GetHeldChildXButtonCount(Resident*);
s32 SetHeldChildStickUpCount(Resident*, s32);
s32 SetHeldChildYButtonCount(Resident*, s32);
s32 SetHeldChildXButtonCount(Resident*, s32);
#endif

static inline s32 ChooseGroup() {
    return Class_802A8E0C(1).Value() < Roll(lbl_80346E48, lbl_80346E4C) ? 1 : 0;
}

static inline void* GetManager() {
    return gDialogTask;
}

#ifdef AWL_HOST
static inline void ShowOption(HeldChildReaction* self, s32 group) {
    void* manager = GetManager();
    self->state = 2;
#else
static inline void ShowOption(void* self, s32 group) {
    void* manager = GetManager();
    Field<s32>(self, 0x10) = 2;
#endif
    gClock->running = false;
    u32 index = Roll(lbl_80346E50, lbl_80346E54);
    TryOpenDialogueWindow(manager, 0, 48, lbl_8024F3BC[group][index], -1, 112, 0, 0);
}

#ifdef AWL_HOST
s32 HandleHeldChildReactionEvent(HeldChildReaction* self, const FieldStateEvent& event) {
    if (self->state != 0 || event.kind != 28) return 3;
    switch (self->option) {
    case 4:
        if (Roll(lbl_80346E40, lbl_80346E44) < 80)
            ShowOption(self, ChooseGroup());
        else
            self->state = 3;
        return 0;
    case 2:
        ++roomActors->xButtonCount;
        if (gRuntimeState->field584 < 99999) ++gRuntimeState->field584;
        break;
    case 1:
        ++roomActors->yButtonCount;
        break;
    case 3:
        ++roomActors->stickUpCount;
        // Both increments are gated by the X count in the original.
        if (gRuntimeState->field584 < 99999) ++gRuntimeState->field588;
        break;
    default:
        return 0;
    }
    self->state = 1;
    return 0;
}
#else
s32 HandleHeldChildReactionEvent(void* self, const Event* event) {
    s32 group;
    if (Field<s32>(self, 0x10) == 0) {
        switch (event->type) {
        case 28:
            switch (Field<s32>(self, 0xC)) {
            case 4: {
                if (static_cast<s32>(Roll(lbl_80346E40, lbl_80346E44)) < 80) {
                    group = ChooseGroup();
                    ShowOption(self, group);
                } else {
                    Field<s32>(self, 0x10) = 3;
                }
                break;
            }
            case 2: {
                s32 count = GetHeldChildXButtonCount(Field<Resident*>(self, 8));
                SetHeldChildXButtonCount(Field<Resident*>(self, 8), count + 1);
                void* stats = gRuntimeState;
                if (Field<s32>(stats, 0x584) < 99999) {
                    ++Field<s32>(stats, 0x584);
                }
                Field<s32>(self, 0x10) = 1;
                break;
            }
            case 1: {
                s32 count = GetHeldChildYButtonCount(Field<Resident*>(self, 8));
                SetHeldChildYButtonCount(Field<Resident*>(self, 8), count + 1);
                Field<s32>(self, 0x10) = 1;
                break;
            }
            case 3: {
                s32 count = GetHeldChildStickUpCount(Field<Resident*>(self, 8));
                SetHeldChildStickUpCount(Field<Resident*>(self, 8), count + 1);
                void* stats = gRuntimeState;
                if (Field<s32>(stats, 0x584) < 99999) {
                    ++Field<s32>(stats, 0x588);
                }
                Field<s32>(self, 0x10) = 1;
                break;
            }
            }
            return 0;
        }
    }
    return 3;
}
#endif
}
