#include "dolphin/mtx.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

#ifdef AWL_HOST
#include "game/FacilityMenu.h"
#endif

struct Camera;
struct MessageWindow;
struct ParticleManager;
struct DialogTask;
struct RecordPlayer;

#ifdef AWL_HOST
extern "C" {
#else
struct RoomObject {
    u8 data[0xA8];
    Vec position, rotation, velocity, spin;
};

struct RecordSelection {
    s32 first;
    s32 selected;
};

extern "C" {
void RewindRoomObjectAnimation(RoomObject*);
#endif
void DeleteAnimalActors(void*);
#ifndef AWL_HOST
s32 TryOpenDialogueWindow(DialogTask*, s32, s32, u32, s32, s32, u8, void (*)(u32));
void* SetDialogueArgument(DialogTask*, s32, s32);
void DrawChoiceMenu(MessageWindow*);
s32 GetRecordIdByIndex(s32);
#endif
MtxPtr GetCameraView(Camera*);
void DrawParticleSystem(ParticleManager*, MtxPtr, u32);
extern ParticleManager* gParticleManager;
#ifndef AWL_HOST
extern DialogTask* gDialogTask;
extern RecordPlayer* gRecordPlayer;
#endif
extern Camera* gCameraAlias;

void DeleteRoomEntries(u8* room) {
    DeleteAnimalActors(room + 0x9C);
}

s32 DrawMinigameRoomParticles() {
    ParticleManager* particles = gParticleManager;
    DrawParticleSystem(particles, GetCameraView(gCameraAlias), 0xFFFF);
    return 0;
}

#ifdef AWL_HOST
void RewindFacilityAnimation(FacilityObject* self) {
    RewindFacilityPiece(self);
}

s32 DrawMiniLivingMenu(FacilityObject* self) {
    return DrawFacilityChoice(self);
}

s32 DrawMiniFacilityOptionsMenu(FacilityObject* self) {
    return DrawFacilityChoice(self);
}

s32 PromptMiniScheduleEvent() {
    return ShowFacilityPrompt(0x9C);
}

s32 DrawMiniItemBoxMenu(FacilityObject* self) {
    return DrawFacilityChoice(self);
}

s32 ShowMiniRecordPlayPrompt() {
    return ShowFacilityRecordPrompt(0xA6);
}

s32 ShowMiniRecordStopPrompt() {
    return ShowFacilityRecordPrompt(0xA4);
}

s32 ShowMiniRecordRemovalPrompt() {
    return ShowFacilityRecordPrompt(0xA5);
}

s32 ShowMiniIncubationMessage() {
    return ShowFacilityPrompt(0xD);
}

RoomPiece* BeginMiniFacilityQuarterTurn(FacilityObject* self) {
    return TurnFacilityPiece(self, 0.06981317f);
}

RoomPiece* BeginMiniFacilityReturnTurn(FacilityObject* self) {
    return TurnFacilityPiece(self, -0.06981317f);
}
#else
void RewindFacilityAnimation(MiniObjectFacility* self) {
    RoomObject* object = Field<RoomObject*>(self, 0xFC);
    if (object != NULL) {
        RewindRoomObjectAnimation(object);
    }
}

s32 DrawMiniLivingMenu(MiniObjectFacility* self) {
    MessageWindow* menu = Field<MessageWindow*>(self, 0xD8);
    if (menu == NULL) {
        return 0;
    }
    DrawChoiceMenu(menu);
    return 0;
}

s32 DrawMiniFacilityOptionsMenu(MiniObjectFacility* self) {
    MessageWindow* menu = Field<MessageWindow*>(self, 0xD8);
    if (menu == NULL) {
        return 0;
    }
    DrawChoiceMenu(menu);
    return 0;
}

s32 PromptMiniScheduleEvent() {
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x9C, -1, 0x70, 0, NULL);
}

s32 DrawMiniItemBoxMenu(MiniObjectFacility* self) {
    MessageWindow* menu = Field<MessageWindow*>(self, 0xD8);
    if (menu == NULL) {
        return 0;
    }
    DrawChoiceMenu(menu);
    return 0;
}

s32 ShowMiniRecordPlayPrompt() {
    DialogTask* dialog = gDialogTask;
    const RecordSelection* selection = Field<RecordSelection*>(gRecordPlayer, 0);
    SetDialogueArgument(dialog, 0, GetRecordIdByIndex(selection->selected));
    return TryOpenDialogueWindow(dialog, 1, 0x33, 0xA6, -1, 0x70, 0, NULL);
}

s32 ShowMiniRecordStopPrompt() {
    DialogTask* dialog = gDialogTask;
    const RecordSelection* selection = Field<RecordSelection*>(gRecordPlayer, 0);
    SetDialogueArgument(dialog, 0, GetRecordIdByIndex(selection->selected));
    return TryOpenDialogueWindow(dialog, 1, 0x33, 0xA4, -1, 0x70, 0, NULL);
}

s32 ShowMiniRecordRemovalPrompt() {
    DialogTask* dialog = gDialogTask;
    const RecordSelection* selection = Field<RecordSelection*>(gRecordPlayer, 0);
    SetDialogueArgument(dialog, 0, GetRecordIdByIndex(selection->selected));
    return TryOpenDialogueWindow(dialog, 1, 0x33, 0xA5, -1, 0x70, 0, NULL);
}

s32 ShowMiniIncubationMessage() {
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0xD, -1, 0x70, 0, NULL);
}

RoomObject* BeginMiniFacilityQuarterTurn(MiniObjectFacility* self) {
    f32 step;
    if (Field<Vec>(self, 0x58).x < 0.0f) {
        step = -0.06981317f;
    } else {
        step = 0.06981317f;
    }
    RoomObject* object = Field<RoomObject*>(self, 0xFC);
    object->spin.y = step;
    return object;
}

RoomObject* BeginMiniFacilityReturnTurn(MiniObjectFacility* self) {
    f32 step;
    if (Field<Vec>(self, 0x58).x < 0.0f) {
        step = 0.06981317f;
    } else {
        step = -0.06981317f;
    }
    RoomObject* object = Field<RoomObject*>(self, 0xFC);
    object->spin.y = step;
    return object;
}
#endif
}
