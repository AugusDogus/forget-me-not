#include "game/Field.h"
#include "game/Agc.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/IconElement.h"
#include "game/MenuCounters.h"
#include "sdk/boot.h"

extern "C" void SetConsoleIconPosition(ConsoleIcon* self, const Point* position) {
    self->group.SetPosition(position->x, position->y);
    self->animation.SetPosition(position->x, position->y);
}

extern "C" u8 GetConsoleIconGroupIndex(const ConsoleIcon* self) {
    return menuIconKeys[self->id].group;
}

extern "C" void SetUniformConsoleIconScale(ConsoleIcon* self, f32 scale) {
    self->SetScale(scale, scale);
}
#else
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
#endif

extern "C" {
extern void* gShadowManager;
void ReleaseShadowResources(void*);

void ReleaseMenuShadows() {
    ReleaseShadowResources(gShadowManager);
}

#ifdef AWL_HOST
u16 PopSoundArchiveGroup(void*);
#else
void PopSoundArchiveGroup(s32);
#endif
extern u8* gSoundManager;
extern s32 menuSoundGroupCount;

void PopMenuSoundGroups() {
    for (s32 i = 0; i < menuSoundGroupCount; ++i) {
#ifdef AWL_HOST
        PopSoundArchiveGroup(AwlGetSoundArchives(gSoundManager));
#else
        PopSoundArchiveGroup(Field<s32>(gSoundManager, 0x50));
#endif
    }
    menuSoundGroupCount = 0;
}
}

#ifdef AWL_HOST
extern "C" void SetConsoleItemDepth(ConsoleItem* self, f32 z) {
    self->depth = z;
    if (self->icon) {
        self->group.position.z = z;
        self->animation.position.z = z;
    }
    if (self->first) self->first->SetDepth(z + 5.0f);
    if (self->second) self->second->SetDepth(z - 5.0f);
}

extern "C" void SetMenuLabelPosition(MenuTextLabel* self, const Point* position) {
    self->position = *position;
    self->renderer.SetPosition(position->x, position->y);
}

void MenuTextLabel::GetPosition(Point* output) {
    *output = position;
}

void MenuTextLabel::Render() {
    Draw();
}

extern "C" s32 DrawOutlinedText(MenuRenderer*, const u8*, u32, u32, u32);

extern "C" void DrawMenuLabel(MenuTextLabel* self) {
    self->renderer.SetPosition(self->position.x + self->offset.x, self->position.y + self->offset.y);
    DrawOutlinedText(&self->renderer, GetTextBufferData(&self->text), 0, 0, 0);
}
#else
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
#endif

#ifdef AWL_HOST
extern "C" void SetClippedLabelDepth(ClippedLabel* self, f32 z) {
    SetConsoleItemDepth(self, z);
    self->labelDepth = z;
    self->label.SetDepth(z - 5.0f);
}
#else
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
#endif

extern "C" void SetMenuSeasonLabelPosition(void* self, const f32* position) {
    Field<f32>(self, 0x60) = position[0];
    Field<f32>(self, 0x64) = position[1];

    f32 y = Field<f32>(self, 0x64);
    Field<f32>(self, 0x18) = Field<f32>(self, 0x60);
    Field<f32>(self, 0x1C) = y;
}

#ifdef AWL_HOST
extern "C" void SetIconElementPosition(IconElement* self, const Point* position) {
    self->SetPosition(position);
}
#else
extern "C" void SetIconElementPosition(void* self, const f32* position) {
    Field<f32>(self, 0x15C) = position[0];
    Field<f32>(self, 0x160) = position[1];
    Field<Method0<4, 8, void> >(self, 8).Invoke();
}
#endif

#ifdef AWL_HOST
extern "C" void SetMoneyCounterPosition(MoneyCounter* self, const Point* position) {
    self->MoneyCounter::SetPosition(position);
}
#else
extern "C" void SetMoneyCounterPosition(void* self, const f32* position) {
    Field<f32>(self, 0xF0) = position[0];
    Field<f32>(self, 0xF4) = position[1];
    Field<Method0<0, 0xC, void> >(self, 8).Invoke();

    f32 y = position[1];
    Field<f32>(self, 0xA8) = position[0];
    Field<f32>(self, 0xAC) = y;
}
#endif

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
