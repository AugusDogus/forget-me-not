#include "game/ConsoleIcon.h"
#ifdef AWL_HOST
#include "game/ConsoleItem.h"
#else
#include "game/Field.h"
#endif

MenuIconKey menuIconKeys[] = {
    {0, 0, 1},  {1, 0, 1},  {2, 0, 1},  {3, 0, 1},  {4, 0, 1},  {5, 0, 1},
    {6, 0, 0},  {6, 1, 0},  {6, 2, 0},  {6, 3, 0},  {7, 0, 1},  {8, 0, 1},
    {9, 0, 0},  {9, 1, 0},  {10, 0, 1}, {11, 0, 0}, {11, 1, 0}, {11, 2, 0},
    {11, 3, 0}, {12, 0, 0}, {12, 1, 0}, {12, 2, 0}, {13, 0, 0}, {14, 0, 0},
    {14, 1, 0}, {15, 0, 0},
};

extern "C" {
extern Agc* activeMenu;
extern void* gShadowManager;
extern void* gAnimalActors;
void FinishAgcResourceDraw(Agc*);
void PrepareShadowPasses(void*, Mtx, const Vec*, const Vec*, f32);
s32 GetAnimalIdForActor(void*, s32);
s32 ResolveActorSlot(s32);
}

void ConsoleIcon::GetOffset(Point* position) {
    AgcFrame frame(group, 0);
    position->x = frame->x;
    position->y = frame->y;
}

void ConsoleIcon::SetScale(f32 x, f32 y) {
    Vec scale = {x, y, 1.0f};
    group.scale.x = scale.x;
    group.scale.y = scale.y;
    group.scale.z = scale.z;
    Vec animatedScale = {x, y, 1.0f};
    animation.scale.x = animatedScale.x;
    animation.scale.y = animatedScale.y;
    animation.scale.z = animatedScale.z;
}

void ConsoleIcon::Draw() {
    u32 animated = menuIconKeys[id].animated;
    if (animated) {
        animation.Update();
    }
    if (visible) {
        activeMenu->ResetTexture();
        if (animated) {
            animation.Draw();
        } else {
            group.Draw();
        }
        FinishAgcResourceDraw(activeMenu);
    }
}

extern "C" {
s32 PrepareMenuShadows() {
    Mtx matrix;
    Vec direction = {0.2f, -1.0f, -1.0f};
    Vec up = {0.0f, 1.0f, 0.0f};
    PrepareShadowPasses(gShadowManager, matrix, &direction, &up, 0.5f);
    return 0;
}

s32 GetMenuActorPreviewIndex(s32 id) {
    switch (id) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 56:
        return 39;
    case 57:
        return 40;
    case 58:
        return 41;
    case 59:
        return 42;
    case 60:
        return 43;
    }
    s32 index = GetAnimalIdForActor(gAnimalActors, id);
    if (index == -1) {
        index = ResolveActorSlot(id);
    }
    return index;
}

static inline void AdvanceAngle(f32& angle, f32 step) {
    angle += step;
    if (angle >= 6.2831855f) {
        angle -= 6.2831855f;
    }
    if (angle <= -6.2831855f) {
        angle += 6.2831855f;
    }
}

#ifdef AWL_HOST
void UpdateConsoleItemSpinZ(ConsoleItem* self) {
    AdvanceAngle(self->rotation.z, self->angularStep.z);
}

void UpdateConsoleItemSpinY(ConsoleItem* self) {
    AdvanceAngle(self->rotation.y, self->angularStep.y);
}
#else
void UpdateConsoleItemSpinZ(void* self) {
    AdvanceAngle(Field<f32>(self, 0xbc), Field<f32>(self, 0xc8));
}

void UpdateConsoleItemSpinY(void* self) {
    AdvanceAngle(Field<f32>(self, 0xb8), Field<f32>(self, 0xc4));
}
#endif
}

static Agc primary;
static Agc secondary;
