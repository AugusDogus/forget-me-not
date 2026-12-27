#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

enum FacilityOption { SoundMode, Option29A01, Rumble };

enum OutputMode { Mono, Stereo };

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/ChoiceMenu.h"
#include "game/RoomFacility.h"
#endif

extern "C" {
u32 OSGetSoundMode();
void OSSetSoundMode(u32);
void sndOutputMode(OutputMode);
void* GetMessageText(void*, s32, s32);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
void SetDialogueString(void*, s32, void*);
extern void* gDialogTask;
extern void* gMessageBank;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif

s32 PromptMiniSettingChange(MiniObjectFacility* self) {
    void* resources = gMessageBank;
    void* window = gDialogTask;
#ifndef AWL_HOST
    u8* settings = gSaveGame;
#endif
    // The previous state handles cancellation and passes one of the three menu options.
#ifdef AWL_HOST
    s32 choice = self->menu->result;
#else
    FacilityOption choice = Field<FacilityOption>(Field<void*>(self, 0xD8), 4);
#endif
    u16 labels[2];
    switch (choice) {
    case SoundMode:
        labels[0] = 0x94;
        if (static_cast<s32>(OSGetSoundMode()) != Stereo) {
            labels[1] = 0x90;
        } else {
            labels[1] = 0x91;
        }
        break;
    case Option29A01:
        labels[0] = 0x95;
#ifdef AWL_HOST
        if (!gSaveGame->flag29A01) {
#else
        if (Field<bool>(settings, 0x29A01) == 0) {
#endif
            labels[1] = 0x92;
        } else {
            labels[1] = 0x93;
        }
        break;
    case Rumble:
        labels[0] = 0x96;
#ifdef AWL_HOST
        if (!gSaveGame->rumbleEnabled) {
#else
        if (Field<bool>(settings, 0x29A00) == 0) {
#endif
            labels[1] = 0x92;
        } else {
            labels[1] = 0x93;
        }
        break;
    }
    for (u32 i = 0; i < 2; ++i) {
        SetDialogueString(window, i, GetMessageText(resources, 0x41, labels[i]));
    }
    return TryOpenDialogueWindow(window, 1, 0x33, 0x9A, -1, 0x70, 0, 0);
}

s32 ApplyMiniSettingChange(MiniObjectFacility* self, StateEvent*) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    s32 answer = FacilityAnswer(gDialogTask);
#ifndef AWL_HOST
    u8* settings = gSaveGame;
#endif
    switch (answer) {
    case -1:
        break;
    case 1:
        break;
    case 0:
#ifdef AWL_HOST
        switch (self->menu->result) {
#else
        switch (Field<FacilityOption>(Field<void*>(self, 0xD8), 4)) {
#endif
        case SoundMode:
            if (OSGetSoundMode() == Mono) {
                sndOutputMode(Stereo);
                OSSetSoundMode(Stereo);
            } else {
                sndOutputMode(Mono);
                OSSetSoundMode(Mono);
            }
            break;
        case Option29A01:
#ifdef AWL_HOST
            gSaveGame->flag29A01 = !gSaveGame->flag29A01;
#else
            Field<bool>(settings, 0x29A01) = !Field<bool>(settings, 0x29A01);
#endif
            break;
        case Rumble:
#ifdef AWL_HOST
            gSaveGame->rumbleEnabled = !gSaveGame->rumbleEnabled;
#else
            Field<bool>(settings, 0x29A00) = !Field<bool>(settings, 0x29A00);
#endif
            break;
        }
        break;
    }
    self->state = 0x12;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}
}
