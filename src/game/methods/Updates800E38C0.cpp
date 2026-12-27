#include "game/Field.h"
#ifdef AWL_HOST
#include "game/MenuIcon.h"
#endif

extern "C" {
void ReleaseMenuIconGraphics(void*);
void ReleaseMenuIconModel(void*);
void ReleaseMenuIconCountText(void*);
#ifdef AWL_HOST
u32 CountMessageGlyphs(const u8*);

void CenterConsoleLabel(MenuTextLabel* self) {
    u32 width = self->width * CountMessageGlyphs(GetTextBufferData(&self->text));
    self->offset.x = -static_cast<s32>(width / 2);
    self->offset.y = -(self->height / 2);
}
#else
s32 GetTextBufferData(void*);
s32 CountMessageGlyphs(s32);

void CenterConsoleLabel(u8* self) {
    u32 value;

    value = Field<s32>(self, 0x1C) * CountMessageGlyphs(GetTextBufferData(self + 0x24));
    Field<f32>(self, 0x10) = (f32) - (s32)(value >> 1U);
    Field<f32>(self, 0x14) = (f32) - (s32)(Field<u32>(self, 0x20) >> 1U);
}

#endif

void ClearMenuIcon(void* self) {
    ReleaseMenuIconGraphics(self);
    ReleaseMenuIconModel(self);
    ReleaseMenuIconCountText(self);
#ifdef AWL_HOST
    MenuIcon* icon = static_cast<MenuIcon*>(self);
    icon->item = 0;
    icon->actor = -1;
    icon->count = 0;
#else
    Field<s32>(self, 0x1E8) = 0;
    Field<s32>(self, 0x1EC) = -1;
    Field<s32>(self, 0x1F0) = 0;
#endif
}
}
