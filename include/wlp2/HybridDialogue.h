#ifndef WLP2_HYBRID_DIALOGUE_H
#define WLP2_HYBRID_DIALOGUE_H

#include "game/SaveGame.h"
#include "wlp2/HybridPlant.h"
struct ConversationWindow;
extern "C" s32 GetEventMessageAnswer(const ConversationWindow*);
extern "C" ConversationWindow* gDialogTask;

namespace RoomDialogue {
typedef CropLedger Stats;
typedef Hybrid::Choice Choice;
extern "C" void AddCropLedgerScore(CropLedger*, s32);

static inline Stats& CurrentStats() {
    return gSaveGame->cropLedger;
}

static inline void AwardScore(s32 amount) {
    AddCropLedgerScore(&gSaveGame->cropLedger, amount);
}

static inline s32 DialogueAnswer() {
    return GetEventMessageAnswer(gDialogTask);
}
} // namespace RoomDialogue

#endif
