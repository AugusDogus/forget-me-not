#include "game/Field.h"
#ifdef AWL_HOST
#include "game/ListMenu.h"
#include "game/MenuCounters.h"
#include "game/NumberPicker.h"
#include "game/Spinner.h"
#endif

extern "C" {

#ifdef AWL_HOST
extern MenuTextBuffer* menuYearLabels;
#else
extern u32 menuYearLabels;
#endif

void OnMenuGraphicsLoaded() {}

#ifdef AWL_HOST
void SetConsoleIconDepth(ConsoleIcon* self, f32 depth) {
    self->depth = depth;
    self->group.position.z = depth;
    self->animation.position.z = depth;
}

void SetConsoleIconVisible(ConsoleIcon* self, bool visible) { self->visible = visible; }
#else
void SetConsoleIconDepth(void* self, f32 first) {
    Field<f32>(self, 8) = first;
    Field<f32>(self, 0x20) = first;
    Field<f32>(self, 0x64) = first;
}

void SetConsoleIconVisible(void* self, u8 value) { Field<u8>(self, 0xC) = value; }
#endif

void OnConsoleSceneExit() {}

#ifdef AWL_HOST
void SetMenuLabelColors(MenuTextLabel* self, u32 first, u32 second) {
    self->SetColors(first, second);
}
#else
void SetMenuLabelColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x50) = first;
    Field<u32>(self, 0x58) = first;
    Field<u32>(self, 0x54) = second;
}
#endif

s32 GetClippedLabelHeight() { return 0x10; }

#ifdef AWL_HOST
f32 GetClippedLabelDepth(const ClippedLabel* self) { return self->labelDepth; }

void SetClippedLabelHorizontalBounds(ClippedLabel* self, s32 left, s32 right) {
    self->left = left;
    self->right = right;
}

void SetClippedLabelVerticalBounds(ClippedLabel* self, s32 top, s32 bottom) {
    self->top = top;
    self->bottom = bottom;
}

void SetMenuCaptionAmount(NamedLabel* self, u32 value) { self->number = value; }
#else
f32 GetClippedLabelDepth(const void* self) { return Field<f32>(self, 0x240); }

void SetClippedLabelHorizontalBounds(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x244) = first;
    Field<u32>(self, 0x248) = second;
}

void SetClippedLabelVerticalBounds(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x24C) = first;
    Field<u32>(self, 0x250) = second;
}

void SetMenuCaptionAmount(void* self, u32 value) { Field<u32>(self, 0x280) = value; }
#endif

#ifdef AWL_HOST
static void SetCounterColors(MenuRenderer& renderer, u32 foreground, u32 outline) {
    renderer.defaultColor = renderer.color = foreground;
    renderer.outline = outline;
}

void SetMenuSeasonLabelColors(CounterLabel* self, u32 first, u32 second) {
    SetCounterColors(self->renderer, first, second);
}

void SetMenuDayNumberColors(SplitLabel* self, u32 first, u32 second) {
    SetCounterColors(self->first.renderer, first, second);
}

void SetMenuDaySuffixColors(SplitLabel* self, u32 first, u32 second) {
    SetCounterColors(self->second.renderer, first, second);
}

void SetMoneyCounterColors(MoneyCounter* self, u32 first, u32 second) {
    SetCounterColors(self->renderer, first, second);
}

void SetNumberCounterColors(NumberCounter* self, u32 first, u32 second) {
    SetCounterColors(self->renderer, first, second);
}
#else
void SetMenuSeasonLabelColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x34) = first;
    Field<u32>(self, 0x3C) = first;
    Field<u32>(self, 0x38) = second;
}

void SetMenuDayNumberColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x34) = first;
    Field<u32>(self, 0x3C) = first;
    Field<u32>(self, 0x38) = second;
}

void SetMenuDaySuffixColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x94) = first;
    Field<u32>(self, 0x9C) = first;
    Field<u32>(self, 0x98) = second;
}

void SetMoneyCounterColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0xC4) = first;
    Field<u32>(self, 0xCC) = first;
    Field<u32>(self, 0xC8) = second;
}

void SetNumberCounterColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x28) = first;
    Field<u32>(self, 0x30) = first;
    Field<u32>(self, 0x2C) = second;
}
#endif

void SetMenuPanelTextColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x178) = first;
    Field<u32>(self, 0x180) = first;
    Field<u32>(self, 0x17C) = second;
}

#ifdef AWL_HOST
void SetNumberPickerTextColors(NumberPicker* self, u32 first, u32 second) {
    self->label.SetColors(first, second);
}

void EnableNumberPickerCentering(NumberPicker* self) { self->centered = true; }

u32 GetNumberPickerValue(const NumberPicker* self) { return self->current; }
#else
void SetNumberPickerTextColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x4CC) = first;
    Field<u32>(self, 0x4D4) = first;
    Field<u32>(self, 0x4D0) = second;
}

void EnableNumberPickerCentering(void* self) { Field<u8>(self, 0x535) = 1; }

u32 GetNumberPickerValue(const void* self) { return Field<u32>(self, 0x524); }
#endif

#ifdef AWL_HOST
void SetSpinnerTextColors(Spinner* self, u32 first, u32 second) {
    SetCounterColors(self->renderer, first, second);
}
#else
void SetSpinnerTextColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x18C) = first;
    Field<u32>(self, 0x194) = first;
    Field<u32>(self, 0x190) = second;
}
#endif

#ifdef AWL_HOST
void SetListMenuLabelColors(ListMenu* self, u32 first, u32 second) {
    self->label.SetColors(first, second);
}

void SetListMenuDetailColors(ListMenu* self, u32 first, u32 second) {
    self->detail.SetColors(first, second);
}

void SetListMenuSuffixColors(ListMenu* self, u32 first, u32 second) {
    self->suffix.SetColors(first, second);
}

u32 GetListMenuSelection(const ListMenu* self) { return self->selected; }
#else
void SetListMenuLabelColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x12C) = first;
    Field<u32>(self, 0x134) = first;
    Field<u32>(self, 0x130) = second;
}

void SetListMenuDetailColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x1C4) = first;
    Field<u32>(self, 0x1CC) = first;
    Field<u32>(self, 0x1C8) = second;
}

void SetListMenuSuffixColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x25C) = first;
    Field<u32>(self, 0x264) = first;
    Field<u32>(self, 0x260) = second;
}

u32 GetListMenuSelection(const void* self) { return Field<u32>(self, 0x2D4); }
#endif

#ifdef AWL_HOST
MenuTextBuffer* GetMenuYearLabels() { return menuYearLabels; }
#else
u32 GetMenuYearLabels() { return menuYearLabels; }
#endif

} // extern "C"
