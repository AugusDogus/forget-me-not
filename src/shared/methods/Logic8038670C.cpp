#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

enum FacilityOption { SoundMode, Option29A01, Rumble };

enum OutputMode { Mono, Stereo };

extern "C" {
u32 OSGetSoundMode();
void OSSetSoundMode(u32);
void sndOutputMode(OutputMode);
void* GetMessageText(void*, s32, s32);
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
void SetDialogueString(void*, s32, void*);
extern void* gDialogTask;
extern void* gMessageBank;
extern u8* gSaveGame;

s32 PromptMiniSettingChange(MiniObjectFacility* self) {
    void* resources = gMessageBank;
    void* window = gDialogTask;
    u8* settings = gSaveGame;
    // The previous state handles cancellation and passes one of the three menu options.
    FacilityOption choice = Field<FacilityOption>(Field<void*>(self, 0xD8), 4);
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
        if (Field<bool>(settings, 0x29A01) == 0) {
            labels[1] = 0x92;
        } else {
            labels[1] = 0x93;
        }
        break;
    case Rumble:
        labels[0] = 0x96;
        if (Field<bool>(settings, 0x29A00) == 0) {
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
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    s32 answer = Field<s32>(gDialogTask, 0x1C0);
    u8* settings = gSaveGame;
    switch (answer) {
    case -1:
        break;
    case 1:
        break;
    case 0:
        switch (Field<FacilityOption>(Field<void*>(self, 0xD8), 4)) {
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
            Field<bool>(settings, 0x29A01) = !Field<bool>(settings, 0x29A01);
            break;
        case Rumble:
            Field<bool>(settings, 0x29A00) = !Field<bool>(settings, 0x29A00);
            break;
        }
        break;
    }
    self->state = 0x12;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}
}
