#include "game/Field.h"
#include "game/Task.h"
#include "wlp0/BoardDisplay.h"
#include "wlp0/states/ObjectSyoDrink.h"

#ifndef AWL_HOST
struct MiniActor {
    u8 data[0x70];
};

struct DrinkGuide : MiniActor, Task {
    s32 state;
};
#endif

extern "C" {
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
extern TaskManager* gTasksAlias;

s32 EnterDrinkGuideState(ObjectSyoDrink* self, s32 state) {
    self->state = state;
    return (self->*objectSyoDrinkTable1[self->state].enter)();
}

s32 UpdateDrinkGuide(ObjectSyoDrink* self, StateEvent* event) {
    s32 result = (self->*objectSyoDrinkTable1[self->state].handlers[0])(event);
#ifdef AWL_HOST
    gTasks->DrawQueue::Register(self, 0x2005);
#else
    RegisterDrawTask(*gTasksAlias, reinterpret_cast<DrinkGuide*>(self), 0x2005);
#endif
    return result;
}

s32 EnterBoardDisplayState(BoardPlay* self, s32 state) {
    self->state = state;
    return (self->*boardDisplayStates[self->state].enter)();
}

s32 UpdateBoardDisplay(BoardPlay* self, StateEvent* event) {
    UpdateBoardTurnTimer(self);
    s32 result = (self->*boardDisplayStates[self->state].handlers[0])(event);
#ifdef AWL_HOST
    gTasks->DrawQueue::Register(self, 0xC004);
#else
    RegisterDrawTask(*gTasksAlias, &Field<Task>(self, 0), 0xC004);
#endif
    return result;
}

s32 ResumeBoardDisplay(BoardPlay* self) {
    self->panel.enabled = true;
    self->cursor.enabled = true;
    self->grid.visible = true;
    self->overlay.enabled = false;
    return self->Idle();
}

static inline s32 UpdateBoardOverlay(BoardPlay* self) {
    if (self->timer < 60) {
        ++self->timer;
    } else {
        self->overlay.enabled = false;
        self->Idle();
    }
    return 0;
}

s32 UpdateBoardStartOverlay(BoardPlay* self, StateEvent*) {
    return UpdateBoardOverlay(self);
}

s32 UpdateBoardTimeoutOverlay(BoardPlay* self, StateEvent*) {
    return UpdateBoardOverlay(self);
}

s32 UpdateBoardCompletionOverlay(BoardPlay* self, StateEvent*) {
    return UpdateBoardOverlay(self);
}

s32 UpdateBoardTileBlink(BoardPlay* self, StateEvent*) {
    if (self->timer < 15) {
        ++self->timer;
    } else {
        self->timer = 0;
#ifdef AWL_HOST
        u32& flags = *self->grid.tiles[self->index].flags;
        if (self->phase == 0) {
            flags = self->flags | 8;
            self->phase = 1;
        } else if (!self->count) {
            self->Idle();
        } else {
            flags = 8;
            --self->count;
            self->phase = 0;
        }
#else
        u8* cell = &Field<u8>(self, self->index * sizeof(BoardCell));
        switch (self->phase) {
        case 0:
            *Field<BoardCell>(cell, 0x380).flags = self->flags | 8;
            self->phase = 1;
            break;
        case 1:
            if (!self->count) {
                self->Idle();
            } else {
                *Field<BoardCell>(cell, 0x380).flags = 8;
                --self->count;
                self->phase = 0;
            }
            break;
        }
#endif
    }
    return 0;
}
}
