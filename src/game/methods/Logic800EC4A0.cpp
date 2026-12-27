#include "game/Field.h"
#include "game/Agc.h"
#include "game/Task.h"

extern "C" void SetMenuTabPosition(void* self, const f32* position) {
    Field<f32>(self, 0x8) = position[0];
    Field<f32>(self, 0xC) = position[1];

    f32 y = Field<f32>(self, 0xC);
    Field<f32>(self, 0x20) = Field<f32>(self, 0x8);
    Field<f32>(self, 0x24) = y;
}

extern "C" void FinishAgcResourceDraw(Agc*);

struct MenuIcon;

struct MenuIconDraw : DrawTask {
    MenuIcon* icon;
};

struct MenuIcon {
    u8 header[8];
    Vec position;
    Agc* resource;
    AgcGroup group;
    u32 root;
    u32 index;
    u8 selected;
    MenuIconDraw task;

    void Draw() {
        resource->ResetTexture();
        group.Select(root, selected == 0 ? index : index + 1);
        group.Draw();
        FinishAgcResourceDraw(resource);
    }
};

extern "C" void DrawSelectableMenuIcon(MenuIcon* self) {
    self->Draw();
}

extern "C" s32 DrawMenuTab(MenuIconDraw* task, u32) {
    task->icon->Draw();
    return 0;
}

extern "C" {
s32 PlaySoundEffect(u8*, s32, s32);
extern u8* gSoundManager;

static inline void MoveSelection(void* self, s32 delta) {
    s32& index = Field<s32>(self, 0x20);
    index += delta;
    if (index < 0) {
        index = 0;
    }
    if (index >= Field<s32>(self, 0x1C)) {
        index = Field<s32>(self, 0x1C) - 1;
    }
}

s32 HandleSpinnerInput(void* self, u32 repeat, u32 pressed) {
    s32 result = 0;
    if (Field<u8>(self, 0x1B8) == 1) {
        if (pressed & 0x100) {
            result = 3;
            Field<u8>(self, 0x1B8) = 0;
            PlaySoundEffect(gSoundManager, 3, 0);
        } else if (pressed & 0x200) {
            result = 4;
            Field<u8>(self, 0x1B8) = 0;
            PlaySoundEffect(gSoundManager, 2, 0);
        } else {
            if ((repeat & 0x10000) || (repeat & 8)) {
                MoveSelection(self, 1);
                result = 2;
            } else if ((repeat & 0x20000) || (repeat & 4)) {
                MoveSelection(self, -1);
                result = 2;
            } else {
                result = 1;
            }
            if (result == 2) {
                PlaySoundEffect(gSoundManager, 1, 0);
            }
        }
    }
    return result;
}

u32 GetTextBufferData(const void*);
void DrawOutlinedText(void*, u32, s32, s32, s32);

s32 DrawSpinnerSelection(void* self) {
    u8* menu = Field<u8*>(self, 0x18);
    if (Field<u8>(menu, 0x1B8)) {
        Field<f32>(menu, 0x178) = Field<f32>(menu, 0x10);
        f32 y = Field<f32>(menu, 0xC);
        Field<f32>(menu, 0x170) = Field<f32>(menu, 8);
        Field<f32>(menu, 0x174) = y;

        u8* entry = Field<u8*>(menu, 0x18) + Field<s32>(menu, 0x20) * 0xC;
        DrawOutlinedText(menu + 0x16C, GetTextBufferData(entry), 0, 0, 0);
    }
    return 0;
}

void CloseAgcWindowImmediately(u8*);
void UpdateAgcWindowTransition(void*);

static inline void MoveCursor(void* self, s32 delta) {
    s32& index = Field<s32>(self, 0x2D4);
    index += delta;
    if (index < 0) {
        index = 0;
    }
    if (index >= Field<s32>(self, 0x2D0)) {
        index = Field<s32>(self, 0x2D0) - 1;
    }
}

static inline void CloseMenu(u8* self, s32 sound) {
    PlaySoundEffect(gSoundManager, sound, 0);
    if (Field<s32>(self, 0x28) == 2) {
        CloseAgcWindowImmediately(self + 8);
    }
    Field<u8>(self, 0x2D8) = 0;
}

s32 HandleListMenuInput(u8* self, u32 repeat, u32 pressed) {
    s32 result = 0;
    if (Field<u8>(self, 0x2D8) && Field<u8>(self, 0x2D9) && Field<s32>(self, 0x2D0) > 0) {
        result = 1;
        if (!Field<u8>(self, 0x2DD)) {
            if (pressed & 0x100) {
                CloseMenu(self, 3);
                return 3;
            }
            if (pressed & 0x200) {
                CloseMenu(self, 2);
                return 4;
            }

            if ((repeat & 0x10000) || (repeat & 8)) {
                MoveCursor(self, -1);
                result = 2;
            } else if ((repeat & 0x20000) || (repeat & 4)) {
                MoveCursor(self, 1);
                result = 2;
            }
            if (result == 2) {
                PlaySoundEffect(gSoundManager, 1, 0);
            }
        }
        UpdateAgcWindowTransition(self + 8);
    }
    return result;
}
}
