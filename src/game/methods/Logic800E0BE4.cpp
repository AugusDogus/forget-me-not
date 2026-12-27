#include "game/Field.h"
#include "game/Agc.h"
#include "game/Virtual.h"

extern "C" void SetConsoleIconPosition(void* self, const f32* position) {
    f32 y = position[1];
    Field<f32>(self, 0x18) = position[0];
    Field<f32>(self, 0x1C) = y;

    y = position[1];
    Field<f32>(self, 0x5C) = position[0];
    Field<f32>(self, 0x60) = y;
}

extern "C" {
extern AgcKey consoleIconKeys[];

u8 GetConsoleIconGroupIndex(const void* self) {
    return consoleIconKeys[Field<s32>(self, 4)].group;
}
}

extern "C" void SetUniformConsoleIconScale(Method2<0, 0x1C, void, f32, f32>* self, f32 scale) {
    self->Invoke(scale, scale);
}

extern "C" {
extern void* gShadowManager;
void ReleaseShadowResources(void*);

void ReleaseMenuShadows() {
    ReleaseShadowResources(gShadowManager);
}

void PopSoundArchiveGroup(s32);
extern u8* gSoundManager;
extern s32 menuSoundGroupCount;

void PopMenuSoundGroups() {
    for (s32 i = 0; i < menuSoundGroupCount; ++i) {
        PopSoundArchiveGroup(Field<s32>(gSoundManager, 0x50));
    }
    menuSoundGroupCount = 0;
}
}

extern "C" void SetConsoleItemDepth(void* self, f32 z) {
    typedef Method1<0, 0x14, void, f32> Child;
    Field<f32>(self, 0x114) = z;
    if (Field<void*>(self, 0x108) != NULL) {
        Field<f32>(self, 0x18) = Field<f32>(self, 0x114);
        Field<f32>(self, 0x5C) = Field<f32>(self, 0x114);
    }

    Child* upper = Field<Child*>(self, 0x10C);
    if (upper != NULL) {
        upper->Invoke(5.0f + Field<f32>(self, 0x114));
    }
    Child* lower = Field<Child*>(self, 0x110);
    if (lower != NULL) {
        lower->Invoke(-5.0f + Field<f32>(self, 0x114));
    }
}

extern "C" void SetMenuLabelPosition(void* self, const f32* position) {
    Field<f32>(self, 0x8) = position[0];
    Field<f32>(self, 0xC) = position[1];

    f32 y = Field<f32>(self, 0xC);
    Field<f32>(self, 0x34) = Field<f32>(self, 0x8);
    Field<f32>(self, 0x38) = y;
}

extern "C" {
u32 GetTextBufferData(const void*);
void DrawOutlinedText(void*, u32, s32, s32, s32);

void DrawMenuLabel(u8* self) {
    f32 x = Field<f32>(self, 8) + Field<f32>(self, 0x10);
    f32 y = Field<f32>(self, 0xC) + Field<f32>(self, 0x14);
    Field<f32>(self, 0x34) = x;
    Field<f32>(self, 0x38) = y;
    DrawOutlinedText(self + 0x30, GetTextBufferData(self + 0x24), 0, 0, 0);
}
}

extern "C" void SetClippedLabelDepth(u8* self, f32 z) {
    typedef Method1<0, 0x14, void, f32> Child;
    Field<f32>(self, 0x114) = z;
    if (Field<void*>(self, 0x108) != NULL) {
        Field<f32>(self, 0x18) = Field<f32>(self, 0x114);
        Field<f32>(self, 0x5C) = Field<f32>(self, 0x114);
    }

    Child* upper = Field<Child*>(self, 0x10C);
    if (upper != NULL) {
        upper->Invoke(5.0f + Field<f32>(self, 0x114));
    }
    Child* lower = Field<Child*>(self, 0x110);
    if (lower != NULL) {
        lower->Invoke(-5.0f + Field<f32>(self, 0x114));
    }

    Field<f32>(self, 0x240) = z;
    Field<Method1<4, 0x10, void, f32> >(self, 0x160).Invoke(-5.0f + Field<f32>(self, 0x240));
}

extern "C" void SetMenuSeasonLabelPosition(void* self, const f32* position) {
    Field<f32>(self, 0x60) = position[0];
    Field<f32>(self, 0x64) = position[1];

    f32 y = Field<f32>(self, 0x64);
    Field<f32>(self, 0x18) = Field<f32>(self, 0x60);
    Field<f32>(self, 0x1C) = y;
}

extern "C" void SetIconElementPosition(void* self, const f32* position) {
    Field<f32>(self, 0x15C) = position[0];
    Field<f32>(self, 0x160) = position[1];
    Field<Method0<4, 8, void> >(self, 8).Invoke();
}

extern "C" void SetMoneyCounterPosition(void* self, const f32* position) {
    Field<f32>(self, 0xF0) = position[0];
    Field<f32>(self, 0xF4) = position[1];
    Field<Method0<0, 0xC, void> >(self, 8).Invoke();

    f32 y = position[1];
    Field<f32>(self, 0xA8) = position[0];
    Field<f32>(self, 0xAC) = y;
}

extern "C" void SetNumberCounterPosition(void* self, const f32* position) {
    Field<f32>(self, 0x58) = position[0];
    Field<f32>(self, 0x5C) = position[1];

    f32 y = position[1];
    Field<f32>(self, 0xC) = position[0];
    Field<f32>(self, 0x10) = y;

    Method0<4, 8, void>* child = Field<Method0<4, 8, void>*>(self, 0x54);
    if (child != NULL) {
        child->Invoke();
    }
}
