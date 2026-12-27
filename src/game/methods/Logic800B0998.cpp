#include "game/FrameEvents.h"
#include "game/Horse.h"

extern "C" {
extern const u8 lbl_802B4D48[][Horse::CommandCount];
extern const u8 lbl_802B4D70[][Horse::CommandCount];
extern const HorseAction lbl_802501C0[];
extern s32 lbl_803470FC;
extern s32 lbl_80347100;
extern s32 lbl_8034711C;
extern s32 lbl_80347120;

s32 ChooseIdleHorseMotion(Horse* self) {
    if (!self->DeadlinePassed(*gClock)) {
        return Horse::NoCommand;
    }
    s32 action;
    if (self->stress.value >= lbl_803470FC) {
        action = ChooseWeighted(lbl_802B4D48[0], Horse::CommandCount);
    } else {
        action = ChooseWeighted(lbl_802B4D48[2], Horse::CommandCount);
    }
    self->SetDeadline(*gClock);
    return action;
}

s32 ChooseRoamingHorseMotion(Horse* self) {
    if (!self->DeadlinePassed(*gClock)) {
        return Horse::NoCommand;
    }
    s32 action;
    if (self->stress.value >= lbl_80347100) {
        action = ChooseWeighted(lbl_802B4D70[0], Horse::CommandCount);
    } else {
        action = ChooseWeighted(lbl_802B4D70[2], Horse::CommandCount);
    }
    self->SetDeadline(*gClock);
    return action;
}

void CopyHorseActionPreset(Horse*, HorseAction* action, s32 index) {
    *action = lbl_802501C0[index];
}

u8 ShouldReverseHorseTurn(Horse* self, HorseAction* action) {
    *action = lbl_802501C0[0];
    s32 chance = -self->affection.value;
    s32 low = lbl_8034711C;
    if (DrawHorseRange(low, lbl_80347120) <= chance / 100 + 35) {
        action->motion = 14;
        action->sound = 0x11B;
        return 1;
    }
    action->motion = 14;
    action->sound = 0x11B;
    return 0;
}
}
