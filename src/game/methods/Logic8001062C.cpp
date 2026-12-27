#include "game/FrameEvents.h"
#include "game/Field.h"
#include "dolphin/types.h"
#include "game/ScreenEffect.h"

extern "C" void GetNextAlarmTime(const void* alarm, GameTime* time) {
    *time = *gClock;
    u32 hour = time->Hour();
    u32 minute = time->Minute();
    u32 now = hour * 60 + minute;
    u32 next = Field<u8>(alarm, 4) * 60 + Field<u8>(alarm, 5);
    if (next + 720 <= now) {
        next += 1440;
    } else if (next <= now) {
        next += 720;
    }
    next -= now;
    time->AddMinutes(next);
}

extern "C" {
void AppendActorToAreaList(void*, void*);

void AttachActorToArea(u8* self, void* item) {
    s32 index = Field<s32>(Field<void*>(item, 0x14), 0xC);
    Field<u8*>(item, 0x18) = self;
    AppendActorToAreaList(self + index * 0x2C, item);
}
}

struct ModelEntry {
    u16 field00;
    u8 model;
    u8 alternate;
    u16 texture[2];
};

extern "C" {
void ConfigureItemModel(u32*, s32, u16, u16, s32, s32);
extern s32 lbl_80349000;
extern s32 lbl_80349004;

void SetItemSymbolModel(const ModelEntry* const* self, u32* out) {
    const ModelEntry* data = *self;
    ConfigureItemModel(out, data->model, data->texture[0], data->texture[1], lbl_80349000, lbl_80349004);
}

s32 GetGiftItemGroup(void** self) {
    u8 flags = Field<u8>(*self, 1);
    if (flags & 1) {
        return 0;
    }
    if (flags & 4) {
        return 2;
    }
    if (flags & 8) {
        return 3;
    }
    if (flags & 0x10) {
        return 4;
    }
    if (flags & 2) {
        return 1;
    }
    if (flags & 0x20) {
        return 5;
    }
    s32 result = 0;
    if (flags & 0x40) {
        result = 6;
    }
    return result;
}
}

struct FadeState {
    typedef void (FadeState::*Action)();
    s32 field0;
    s32 phase;
    Action action;
    void Idle();
};

extern "C" {
extern void* gRuntimeState;

void WaitForSceneFade(FadeState* self) {
    if (!gScreenEffects->fade.IsFading()) {
        if (!Field<bool>(gRuntimeState, 0x49)) {
            gClock->running = true;
        }
        self->action = &FadeState::Idle;
    }
}

void UpdateSceneClockAndWeather(FadeState*, s32);

void EndWorldSceneFrame(FadeState* self, s32 events) {
    UpdateSceneClockAndWeather(self, events);
    (self->*self->action)();
}
}
