#include "game/Field.h"
#include "game/Virtual.h"
#include "dolphin/types.h"

extern "C" bool CanStartEventActorMovement(const void* self) {
    switch (Field<s32>(self, 0x214)) {
    case 0:
    case 1:
        return true;
    default:
        return false;
    }
}

extern "C" void EnterEventActorIdle(Method2<0x10, 0x88, void, s32, f32>* self) {
    bool enabled = true;
    if (!Field<u8>(self, 0xF1)) {
        self->Invoke(0, 1.0f);
        enabled = false;
    }
    Field<bool>(Field<void*>(self, 0xD4), 0x15C) = enabled;
}

extern "C" void EnterEventActorTurn(Method2<0x10, 0x88, void, s32, f32>* self) {
    bool enabled = true;
    if (!Field<u8>(self, 0xF1)) {
        self->Invoke(0, 1.0f);
        enabled = false;
    }
    Field<bool>(Field<void*>(self, 0xD4), 0x15C) = enabled;
}

struct SlotSettings {
    u8 data[0x4C];
    s32 slots[4];
    s32 selection;
};

extern "C" {
void UpdateCommandSlotIcon(SlotSettings*, s32, s32);
void UpdateSelectedCommandIcon(SlotSettings*, s32);

void RefreshCommandSlotIcons(SlotSettings* self) {
    for (s32 i = 0; i < 4; ++i) {
        UpdateCommandSlotIcon(self, i, self->slots[i]);
    }
    UpdateSelectedCommandIcon(self, self->selection);
}

void RefreshShortcutMenu(void*);
bool IsShortcutMenuClosed(void*);
void PlaySoundEffect(void*, s32, s32);
extern void* gSoundManager;

bool TryOpenShortcutMenu(void* self) {
    if (IsShortcutMenuClosed(self)) {
        RefreshShortcutMenu(self);
        Field<u8>(self, 0xECC) = 1;
        Field<f32>(self, 0xEC0) = 0.0f;
        Field<f32>(self, 0xEC4) = -480.0f;
        PlaySoundEffect(gSoundManager, 3, 0);
    } else {
        return false;
    }
    return true;
}
}

extern "C" s32 SelectLivestockGuideMotion(const void* self, s32 fallback, s32 first, s32 other) {
    switch (Field<s32>(self, 0x18)) {
    case 0:
        break;
    case 1:
        fallback = first;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        fallback = other;
        break;
    }
    return fallback;
}
