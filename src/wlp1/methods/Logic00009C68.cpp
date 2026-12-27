#include "game/Field.h"
#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp1/CookingMenu.h"

extern "C" {
void PositionCookingCategoryCursor(CookingMenu*);
s32 ConfirmCookingCategory(CookingMenu*);
void CancelCookingCategorySelection(CookingMenu*);

s32 HandleCookingCategoryInput(CookingMenu* self, u32 repeat, u32 pressed) {
    if (self->step != 0) {
        return 1;
    }
    if ((repeat & 0x10000) || (repeat & 8)) {
        if (self->index > 0) {
            --self->index;
        }
        PlaySoundEffect(self->sound, 1, NULL);
    }
    if ((repeat & 0x20000) || (repeat & 4)) {
        if (self->index + 1 < self->total) {
            ++self->index;
        }
        PlaySoundEffect(self->sound, 1, NULL);
    }
    if (pressed & 0x100) {
        ConfirmCookingCategory(self);
        PlaySoundEffect(self->sound, 3, NULL);
        return 0;
    }
    if (pressed & 0x200) {
        CancelCookingCategorySelection(self);
        PlaySoundEffect(self->sound, 2, NULL);
        return 0;
    }
    PositionCookingCategoryCursor(self);
    return 0;
}
}
#else

extern "C" {
void PositionCookingCategoryCursor(void*);
void ConfirmCookingCategory(void*);
void CancelCookingCategorySelection(void*);
s32 PlaySoundEffect(u8*, s32, s32);

s32 HandleCookingCategoryInput(void* self, u32 repeat, u32 pressed) {
    if (Field<s32>(self, 0x5ED8) != 0) {
        return 1;
    }
    if ((repeat & 0x10000) || (repeat & 8)) {
        --Field<s32>(self, 0x5EF0);
        if (Field<s32>(self, 0x5EF0) < 0) {
            Field<s32>(self, 0x5EF0) = 0;
        }
        PlaySoundEffect(Field<u8*>(self, 0x5484), 1, 0);
    }
    if ((repeat & 0x20000) || (repeat & 4)) {
        ++Field<s32>(self, 0x5EF0);
        if (Field<s32>(self, 0x5EF0) >= Field<s32>(self, 0x5EF4)) {
            Field<s32>(self, 0x5EF0) = Field<s32>(self, 0x5EF4) - 1;
        }
        PlaySoundEffect(Field<u8*>(self, 0x5484), 1, 0);
    }
    if (pressed & 0x100) {
        ConfirmCookingCategory(self);
        PlaySoundEffect(Field<u8*>(self, 0x5484), 3, 0);
        return 0;
    }
    if (pressed & 0x200) {
        CancelCookingCategorySelection(self);
        PlaySoundEffect(Field<u8*>(self, 0x5484), 2, 0);
        return 0;
    }
    PositionCookingCategoryCursor(self);
    return 0;
}
}
#endif
