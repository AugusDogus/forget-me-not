#ifndef GAME_FACILITY_MENU_H
#define GAME_FACILITY_MENU_H

#include "game/DialoguePrompt.h"
#include "game/MessagePlayer.h"
#include "game/QuantityMenu.h"
#include "game/RecordPlayer.h"
#include "game/RoomFacility.h"

extern "C" {
void UpdateChoiceMenu(ChoiceMenu*);
void UpdateQuantityMenu(QuantityMenu*);
void DrawChoiceMenu(ChoiceMenu*);
void DrawQuantityMenu(QuantityMenu*);
void RewindRoomObjectAnimation(RoomPiece*);
void SetDialogueArgument(ConversationWindow*, s32, u32);
s32 GetRecordIdByIndex(s32);
extern ConversationWindow* gDialogTask;
}

// A facility is both a positioned actor and a task. Let the host compiler
// adjust the Task base when queuing the overlay for the current frame.
static inline s32 UpdateFacilityChoice(FacilityObject* self) {
    UpdateChoiceMenu(self->menu);
    gTasks->DrawQueue::Register(self, 0xD001);
    return 0;
}

static inline s32 UpdateFacilityQuantity(FacilityObject* self) {
    UpdateQuantityMenu(self->quantity);
    gTasks->DrawQueue::Register(self, 0xD001);
    return 0;
}

static inline s32 DrawFacilityChoice(FacilityObject* self) {
    if (self->menu) {
        DrawChoiceMenu(self->menu);
    }
    return 0;
}

static inline s32 DrawFacilityQuantity(FacilityObject* self) {
    if (self->quantity) {
        DrawQuantityMenu(self->quantity);
    }
    return 0;
}

static inline void RewindFacilityPiece(FacilityObject* self) {
    if (self->actor) {
        RewindRoomObjectAnimation(self->actor);
    }
}

static inline s32 ShowFacilityPrompt(u32 message) {
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, message, -1, 0x70, 0, NULL);
}

static inline s32 ShowFacilityRecordPrompt(u32 message) {
    SetDialogueArgument(gDialogTask, 0, GetRecordIdByIndex(gRecordPlayer->selection->recordIndex));
    return ShowFacilityPrompt(message);
}

static inline RoomPiece* TurnFacilityPiece(FacilityObject* self, f32 step) {
    self->actor->spin.y = self->direction.x < 0.0f ? -step : step;
    return self->actor;
}

#endif
