#include "game/Field.h"

extern "C" {

extern u32 menuYearLabels;

void OnMenuGraphicsLoaded() {}

void SetConsoleIconDepth(void* self, f32 first) {
    Field<f32>(self, 8) = first;
    Field<f32>(self, 0x20) = first;
    Field<f32>(self, 0x64) = first;
}

void SetConsoleIconVisible(void* self, u8 value) { Field<u8>(self, 0xC) = value; }

void OnConsoleSceneExit() {}

void SetMenuLabelColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x50) = first;
    Field<u32>(self, 0x58) = first;
    Field<u32>(self, 0x54) = second;
}

s32 GetClippedLabelHeight() { return 0x10; }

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

void SetMenuPanelTextColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x178) = first;
    Field<u32>(self, 0x180) = first;
    Field<u32>(self, 0x17C) = second;
}

void SetNumberPickerTextColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x4CC) = first;
    Field<u32>(self, 0x4D4) = first;
    Field<u32>(self, 0x4D0) = second;
}

void EnableNumberPickerCentering(void* self) { Field<u8>(self, 0x535) = 1; }

u32 GetNumberPickerValue(const void* self) { return Field<u32>(self, 0x524); }

void SetSpinnerTextColors(void* self, u32 first, u32 second) {
    Field<u32>(self, 0x18C) = first;
    Field<u32>(self, 0x194) = first;
    Field<u32>(self, 0x190) = second;
}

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

u32 GetMenuYearLabels() { return menuYearLabels; }

} // extern "C"
