#include "game/Field.h"
#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/PlayerActor.h"
struct ConversationWindow;
#endif

extern "C" {
#ifdef AWL_HOST
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
void PlayActorMotionSequence(ResidentSlot*, const MotionStep*);
bool TryOpenDialogueWindow(ConversationWindow*, s32, s32, u32, s32, s32, u8, void (*)(u32));
extern ConversationWindow* gDialogTask;

static inline void FishingPrompt(PlayerActor* self, u32 message) {
    gClock->running = false;
    TryOpenDialogueWindow(gDialogTask, 1, 0x33, message, -1, 0x70, 0, NULL);
    PlayActorMotionSequence(self->display,
                            SelectPlayerActionMotion(&self->animation, 0, 0x35, self->status->item, 0, 4, 0));
}

void OpenFishingSessionPrompt(PlayerActor* self) {
    FishingPrompt(self, 0x135);
}

void PromptFishingSessionExit(PlayerActor* self) {
    FishingPrompt(self, 0x138);
}
#else
s32 SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, s32);
void PlayActorMotionSequence(s32, s32);
void TryOpenDialogueWindow(s32, s32, s32, s32, s32, s32, s32, s32);
extern s32 gDialogTask;
extern u8* gClockAlias;

void OpenFishingSessionPrompt(u8* self) {
    Field<s8>(gClockAlias, 8) = 0;
    TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x135, -1, 0x70, 0, 0);
    PlayActorMotionSequence(
        Field<s32>(self, 0xBC),
        SelectPlayerActionMotion(self + 0xC0, 0, 0x35, Field<s32>(Field<u8*>(self, 0x135C), 0x144), 0, 4, 0));
}

void PromptFishingSessionExit(u8* self) {
    Field<s8>(gClockAlias, 8) = 0;
    TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x138, -1, 0x70, 0, 0);
    PlayActorMotionSequence(
        Field<s32>(self, 0xBC),
        SelectPlayerActionMotion(self + 0xC0, 0, 0x35, Field<s32>(Field<u8*>(self, 0x135C), 0x144), 0, 4, 0));
}
#endif
}
