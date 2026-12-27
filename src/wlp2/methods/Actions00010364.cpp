#ifdef AWL_HOST
#include "game/FacilityMenu.h"

extern "C" {
void RewindRoomFacilityAnimation(FacilityObject* self) {
    RewindFacilityPiece(self);
}

s32 DrawRoomLivingMenu(FacilityObject* self) {
    return DrawFacilityChoice(self);
}

s32 DrawRoomFacilityOptionsMenu(FacilityObject* self) {
    return DrawFacilityChoice(self);
}

s32 PromptRoomScheduleEvent() {
    return ShowFacilityPrompt(0x9C);
}

s32 DrawRoomItemBoxMenu(FacilityObject* self) {
    return DrawFacilityChoice(self);
}

s32 ShowRoomRecordPlayPrompt() {
    return ShowFacilityRecordPrompt(0xA6);
}

s32 ShowRoomRecordStopPrompt() {
    return ShowFacilityRecordPrompt(0xA4);
}

s32 ShowRoomRecordRemovalPrompt() {
    return ShowFacilityRecordPrompt(0xA5);
}

s32 ShowRoomIncubationMessage() {
    return ShowFacilityPrompt(0xD);
}

RoomPiece* BeginRoomFacilityQuarterTurn(FacilityObject* self) {
    return TurnFacilityPiece(self, 0.06981317f);
}

RoomPiece* BeginRoomFacilityReturnTurn(FacilityObject* self) {
    return TurnFacilityPiece(self, -0.06981317f);
}

s32 DrawRoomSupplyChoiceMenu(FacilityObject* self) {
    return DrawFacilityChoice(self);
}

s32 DrawRoomSupplyQuantityMenu(FacilityObject* self) {
    return DrawFacilityQuantity(self);
}
}
#else
#include "game/Field.h"

extern "C" {
void RewindRoomObjectAnimation(s32);
s32 TryOpenDialogueWindow(s32, s32, s32, s32, s32, s32, s32, s32);
void SetDialogueArgument(s32, s32, s32);
void DrawChoiceMenu(s32);
void DrawQuantityMenu(s32);
s32 GetRecordIdByIndex(s32);
extern s32 gDialogTask;
extern void** gRecordPlayer;

void RewindRoomFacilityAnimation(void* self) {
    u32 value;

    value = Field<u32>(self, 0xFC);
    if (value != 0U) {
        RewindRoomObjectAnimation(value);
    }
}

s32 DrawRoomLivingMenu(void* self) {
    u32 value;

    value = Field<u32>(self, 0xD8);
    if (value == 0U) {
        return 0;
    }
    DrawChoiceMenu(value);
    return 0;
}

s32 DrawRoomFacilityOptionsMenu(void* self) {
    u32 value;

    value = Field<u32>(self, 0xD8);
    if (value == 0U) {
        return 0;
    }
    DrawChoiceMenu(value);
    return 0;
}

s32 PromptRoomScheduleEvent() {
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x9C, -1, 0x70, 0, 0);
}

s32 DrawRoomItemBoxMenu(void* self) {
    u32 value;

    value = Field<u32>(self, 0xD8);
    if (value == 0U) {
        return 0;
    }
    DrawChoiceMenu(value);
    return 0;
}

s32 ShowRoomRecordPlayPrompt() {
    s32 value;

    value = gDialogTask;
    SetDialogueArgument(value, 0, GetRecordIdByIndex(Field<s32>(*gRecordPlayer, 4)));
    return TryOpenDialogueWindow(value, 1, 0x33, 0xA6, -1, 0x70, 0, 0);
}

s32 ShowRoomRecordStopPrompt() {
    s32 value;

    value = gDialogTask;
    SetDialogueArgument(value, 0, GetRecordIdByIndex(Field<s32>(*gRecordPlayer, 4)));
    return TryOpenDialogueWindow(value, 1, 0x33, 0xA4, -1, 0x70, 0, 0);
}

s32 ShowRoomRecordRemovalPrompt() {
    s32 value;

    value = gDialogTask;
    SetDialogueArgument(value, 0, GetRecordIdByIndex(Field<s32>(*gRecordPlayer, 4)));
    return TryOpenDialogueWindow(value, 1, 0x33, 0xA5, -1, 0x70, 0, 0);
}

s32 ShowRoomIncubationMessage() {
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0xD, -1, 0x70, 0, 0);
}

void* BeginRoomFacilityQuarterTurn(void* self) {
    f32 value;
    void* value2;

    if (Field<f32>(self, 0x58) < 0.0f) {
        value = -0.06981317f;
    } else {
        value = 0.06981317f;
    }
    value2 = Field<void*>(self, 0xFC);
    Field<f32>((void*)value2, 0xD0) = value;
    return value2;
}

void* BeginRoomFacilityReturnTurn(void* self) {
    f32 value;
    void* value2;

    if (Field<f32>(self, 0x58) < 0.0f) {
        value = 0.06981317f;
    } else {
        value = -0.06981317f;
    }
    value2 = Field<void*>(self, 0xFC);
    Field<f32>((void*)value2, 0xD0) = value;
    return value2;
}

s32 DrawRoomSupplyChoiceMenu(void* self) {
    u32 value;

    value = Field<u32>(self, 0xD8);
    if (value == 0U) {
        return 0;
    }
    DrawChoiceMenu(value);
    return 0;
}

s32 DrawRoomSupplyQuantityMenu(void* self) {
    u32 value;

    value = Field<u32>(self, 0xDC);
    if (value == 0U) {
        return 0;
    }
    DrawQuantityMenu(value);
    return 0;
}
}
#endif
