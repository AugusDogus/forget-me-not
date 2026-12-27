#include "dolphin/mtx.h"
#include "game/FrameEvents.h"
#include "game/Horse.h"
#include "game/Item.h"

extern "C" {
extern const u8 lbl_802B4C90[][Horse::CommandCount];
extern const u8 lbl_802B4CAC[][Horse::CommandCount];
s32 GetAnimalItemReaction(const ItemInfo**, s32);
void SetHorseAffectionReaction(Horse*, HorseAction*, s32);
void SetHorseAnnoyanceReaction(Horse*, HorseAction*, s32);

extern s32 lbl_80346F98;
extern s32 lbl_80346F9C;
extern s32 lbl_80346FA0;
extern s32 lbl_80346FA4;
extern s32 lbl_80346FA8;
extern s32 lbl_80346FAC;
extern s32 lbl_80346FB0;
extern s32 lbl_80346FB4;
extern s32 lbl_80346FB8;
extern s32 lbl_80346FBC;
extern s32 lbl_80346FC0;
extern s32 lbl_80346FC4;
extern s32 lbl_80346FC8;
extern s32 lbl_80346FCC;
extern s32 lbl_80346FD0;
extern s32 lbl_80346FD4;
extern s32 lbl_80346FD8;
extern s32 lbl_80346FDC;
extern s32 lbl_80346FE0;
extern s32 lbl_80346FE4;
extern s32 lbl_80346FE8;
extern s32 lbl_80346FEC;
extern s32 lbl_80346FF0;
extern s32 lbl_80346FF4;
extern s32 lbl_80346FF8;
extern s32 lbl_80346FFC;
extern s32 lbl_80347000;
extern s32 lbl_80347004;
extern s32 lbl_80347008;
extern s32 lbl_8034700C;
extern s32 lbl_80347010;
extern s32 lbl_80347014;
extern s32 lbl_80347018;
extern s32 lbl_8034701C;
extern s32 lbl_80347020;
extern s32 lbl_80347024;
extern s32 lbl_80347028;
extern s32 lbl_8034702C;
extern s32 lbl_80347030;
extern s32 lbl_80347034;
extern s32 lbl_80347038;
extern s32 lbl_8034703C;
extern s32 lbl_80347040;
extern s32 lbl_80347044;
extern s32 lbl_80347048;
extern s32 lbl_8034704C;
extern s32 lbl_80347050;
extern s32 lbl_80347064;
extern s32 lbl_80347068;
extern s32 lbl_8034706C;
extern s32 lbl_80347070;
extern s32 lbl_80347074;
extern s32 lbl_80347078;
extern s32 lbl_8034707C;
extern s32 lbl_80347080;
extern s32 lbl_80347084;
extern s32 lbl_80347088;
extern s32 lbl_8034708C;
extern s32 lbl_80347090;
extern s32 lbl_80347094;
extern s32 lbl_80347098;
extern s32 lbl_8034709C;
extern s32 lbl_803470A0;
extern s32 lbl_803470B0;

void ScheduleHorseDailyTimers(Horse* self) {
    u32 delay;
    if (self->stamina.Empty()) {
        delay = DrawHorseRange(lbl_80346F98, lbl_80346F9C);
    } else {
        delay = DrawHorseRange(lbl_80346FA0, lbl_80346FA4);
    }
    u32 duration;
    if (delay >= 30) {
        duration = DrawHorseRange(lbl_80346FA8, lbl_80346FAC);
    } else {
        duration = DrawHorseRange(lbl_80346FB0, lbl_80346FB4);
    }
    self->shortDeadline = *gClock;
    self->shortDeadline.AddMinutes(delay + 120);
    self->timer = *gClock;
    self->timer.AddMinutes(duration + 300);
}

void ResolveHorseIllnessCountdown(Horse* self) {
    if (self->becomingIll && self->illnessCountdown.Empty() && self->illness.Empty()) {
        self->illness.Set(lbl_80346FB8);
    } else if (!self->becomingIll && self->illnessCountdown.Empty() && self->illness.Get() >= lbl_80346FBC) {
        self->health.Set(lbl_80346FC0);
        self->stress.value = self->stress.minimum;
        self->illness.value = self->illness.minimum;
        self->stat140.value = self->stat140.minimum;
    }
}

s32 ChooseHorseStaminaMotion(Horse* self) {
    if (!self->DeadlinePassed(*gClock)) {
        return Horse::NoCommand;
    }
    s32 action;
    if (self->stamina.value <= lbl_803470B0) {
        action = ChooseWeighted(lbl_802B4C90[0], Horse::CommandCount);
    } else {
        action = ChooseWeighted(lbl_802B4C90[1], Horse::CommandCount);
    }
    self->SetDeadline(*gClock);
    return action;
}

s32 ChooseSickHorseMotion(Horse* self, u8 alternate) {
    if (!self->DeadlinePassed(*gClock)) {
        return Horse::NoCommand;
    }
    s32 action;
    if (alternate) {
        action = ChooseWeighted(lbl_802B4CAC[0], Horse::CommandCount);
    } else {
        action = ChooseWeighted(lbl_802B4CAC[1], Horse::CommandCount);
    }
    self->SetDeadline(*gClock);
    return action;
}

bool ShouldHorseApproachPlayer(Horse* self, const Vec* position, const Vec* target) {
    s32 score = self->affection.value + self->training.value / lbl_80346FC4 - self->stress.value;
    s32 chance;
    if (score < 400) {
        chance = 0;
    } else if (score < 600) {
        chance = 10;
    } else if (score < 1000) {
        chance = score / 40;
    } else if (score < 3000) {
        chance = (score * 75 + 100000) / 4000;
    } else {
        chance = 100;
    }
    if (DrawHorseRange(lbl_80346FC8, lbl_80346FCC) > chance) {
        return false;
    }
    return !(PSVECSquareDistance(position, target) >= 2500.0f);
}

void RollHorseRestDuration(Horse* self) {
    s32 value = self->training.value;
    if (value < lbl_80346FD0) {
        self->restDuration.Set(DrawHorseRange(lbl_80346FD4, lbl_80346FD8));
    } else if (value < lbl_80346FDC) {
        self->restDuration.Set(DrawHorseRange(lbl_80346FE0, lbl_80346FE4));
    } else if (value < lbl_80346FE8) {
        self->restDuration.Set(DrawHorseRange(lbl_80346FF0, value / lbl_80346FEC));
    } else {
        self->restDuration.Set(DrawHorseRange(lbl_80346FF8, value / lbl_80346FF4));
    }
}

void ApplyHorseHandFeeding(Horse* self, s32 itemId) {
    switch (itemId) {
    case 3:
        self->affection.Add(lbl_80346FFC);
        self->stress.Subtract(lbl_80347000);
        self->stamina.Add(lbl_80347004);
        return;
    case 4:
        if (self->feedCount.Full()) {
            self->health.Subtract(DrawHorseRange(lbl_80347008, lbl_8034700C));
        }
        self->feedCount.Increment();
        break;
    }
    const ItemInfo* item = itemTable;
    item = &itemTable[itemId];
    if (GetAnimalItemReaction(&item, 2) == 0) {
        self->affection.Add(lbl_80347010);
    }
    self->stress.Subtract(lbl_80347014);
    self->stamina.Add(lbl_80347018);
}

void ApplyHorseAutoFeeding(Horse* self, s32 itemId) {
    if (itemId != 4) {
        self->stress.Subtract(lbl_8034701C);
        self->stamina.Add(lbl_80347020);
        return;
    }
    if (self->feedCount.Full()) {
        self->health.Subtract(DrawHorseRange(lbl_80347024, lbl_80347028));
    }
    self->feedCount.Increment();
    self->stamina.Add(lbl_8034702C);
}

static inline u8 CanInteract(Horse* self) {
    GameTime elapsed;
    elapsed = *gClock - self->lastAction;
    s32 limit = 360 - lbl_80347030 * self->affection.value / 100;
    if (elapsed.TotalMinutes() >= NextRandom() % (limit + 1)) {
        return 1;
    }
    return 0;
}

void ApplyHorseBrushing(Horse* self, HorseAction* action, u8 alternate) {
    if (alternate) {
        action->motion = Horse::KeepMotion;
    } else {
        action->motion = 12;
    }
    if (self->illness.Empty()) {
        action->sound = 0x11A;
    } else {
        action->sound = 0x120;
    }
    action->mode = 0;
    if (CanInteract(self)) {
        self->stress.Subtract(lbl_80347034);
        action->effect = 6;
    } else {
        action->effect = 12;
    }
    self->lastAction = *gClock;
}

void ApplyHorseWashing(Horse* self, HorseAction* action) {
    if (CanInteract(self)) {
        self->stress.Subtract(lbl_80347038);
        action->Set(12, 1, 0x11A, 6);
    } else {
        action->Set(12, 0, 0x11D, 12);
    }
    self->cleanliness.value = self->cleanliness.maximum;
    self->lastAction = *gClock;
}

void ApplyHorseMedicine(Horse* self, HorseAction* action) {
    if (!self->illness.Empty()) {
        if (self->treated) {
            self->health.Subtract(lbl_8034703C);
            action->Set(Horse::KeepMotion, 11, Horse::NoSound, 9);
        } else {
            self->treated = 1;
            action->Set(Horse::KeepMotion, 11, Horse::NoSound, 6);
        }
    } else {
        self->health.Subtract(lbl_80347040);
        action->Set(Horse::KeepMotion, 11, Horse::NoSound, 9);
    }
}

void ResolveHorseAffectionInteraction(Horse* self, HorseAction* action, s32 amount, s32 longLimit, s32 shortLimit,
                 u8 repeat) {
    action->Set(Horse::KeepMotion, 0, Horse::NoSound, 12);
    if (self->annoyance.Full() && DrawHorseRange(lbl_80347044, lbl_80347048) >= 5) {
        action->sound = 0x120;
    } else if (!repeat) {
        self->affection.Add(amount);
        self->repeatAllowance.value = self->repeatAllowance.maximum;
        SetHorseAffectionReaction(self, action, 6);
        action->effect = 0;
        self->repeatAllowance.value = self->repeatAllowance.maximum;
    } else {
        GameTime elapsed;
        elapsed = *gClock - self->lastInteraction;
        if (elapsed.TotalMinutes() <= DrawHorseRange(lbl_8034704C, longLimit)) {
            if (elapsed.TotalMinutes() <= DrawHorseRange(lbl_80347050, shortLimit)) {
                if (self->repeatAllowance.Empty()) {
                    if (elapsed.TotalMinutes() > 10) {
                        SetHorseAnnoyanceReaction(self, action, 4);
                    }
                } else {
                    self->repeatAllowance.Decrement();
                    SetHorseAffectionReaction(self, action, 0);
                }
            } else {
                SetHorseAffectionReaction(self, action, 0);
            }
        } else {
            self->affection.Add(amount);
            self->repeatAllowance.value = self->repeatAllowance.maximum;
            SetHorseAffectionReaction(self, action, 6);
            action->effect = 0;
        }
    }
    self->lastInteraction = *gClock;
}

void SetHorseAffectionReaction(Horse* self, HorseAction* action, s32 mode) {
    if (mode == 6) {
        if (self->Sick()) {
            mode = 4;
        } else if (self->affection.value < lbl_80347064) {
            mode = 0;
        } else if (self->affection.value < lbl_80347068) {
            mode = 1;
        } else if (self->affection.value < lbl_8034706C) {
            mode = 2;
        } else {
            mode = 3;
        }
    }
    action->Set(Horse::KeepMotion, 0, Horse::NoSound, 12);
    switch (mode) {
    case 0:
    default:
        action->motion = 12;
        action->sound = 0x11D;
        break;
    case 1:
        action->motion = 25;
        action->mode = 1;
        action->sound = 0x11A;
        break;
    case 2:
        action->motion = 20;
        action->mode = 1;
        break;
    case 3:
        action->motion = 17;
        action->mode = 1;
        break;
    case 4:
        action->motion = 12;
        action->mode = 2;
        action->sound = 0x11D;
        break;
    }
}

void ResolveHorseShownItemReaction(Horse* self, HorseAction* action, s32 itemId) {
    const ItemInfo* item = itemTable;
    item = &itemTable[itemId];
    action->Set(Horse::KeepMotion, 11, Horse::NoSound, 12);
    switch (GetAnimalItemReaction(&item, 2)) {
    case 1:
        self->affection.Subtract(lbl_80347078);
        if (!self->annoyance.Full()) {
            SetHorseAnnoyanceReaction(self, action, 0);
        }
        self->annoyance.Increment();
        break;
    case 2:
        action->motion = 6;
        action->mode = 5;
        action->effect = 10;
        break;
    case 3:
        self->stress.Add(lbl_8034707C);
        action->motion = 0;
        action->mode = 3;
        break;
    case 4:
        break;
    }
}

void SetHorseAnnoyanceReaction(Horse* self, HorseAction* action, s32 mode) {
    if (mode == 4) {
        if (!self->illness.Empty()) {
            mode = 2;
        } else {
            mode = 0;
        }
    }
    action->Set(Horse::KeepMotion, 11, Horse::NoSound, 12);
    switch (mode) {
    case 0:
    default:
        if (!self->annoyance.Full()) {
            self->affection.Subtract(lbl_80347070);
            self->annoyance.Increment();
            action->effect = 3;
            action->sound = 0x120;
        }
        break;
    case 1:
        action->motion = 7;
        action->mode = 2;
        action->sound = 0x120;
        break;
    case 2:
        if (!self->annoyance.Full()) {
            self->affection.Subtract(lbl_80347074);
            self->annoyance.Increment();
            action->mode = 2;
            action->sound = 0x120;
            action->effect = 3;
        }
        break;
    }
}

u8 CanHorseReactToShownItem(Horse*, s32 itemId) {
    const ItemInfo* item = itemTable;
    item = &itemTable[itemId];
    switch (GetAnimalItemReaction(&item, 2)) {
    default:
        return 1;
    case 0:
    case 4:
        return 0;
    }
}

void ApplyHorseAnnoyancePenalty(Horse* self, HorseAction* action) {
    if (self->annoyance.Full()) {
        CopyHorseActionPreset(self, action, 0);
        return;
    }
    self->annoyance.Increment();
    s32 score =
        ((lbl_80347080 - self->affection.value) / 4000 + self->stress.value / lbl_80347084) * 100;
    if (DrawHorseRange(lbl_80347088, lbl_8034708C) <= score) {
        if (self->stress.Get() >= lbl_80347090) {
            self->affection.Subtract(lbl_80347094);
        } else if (self->affection.Get() >= lbl_80347098) {
            self->GetStress().Add(lbl_8034709C);
        } else {
            self->GetStress().Add(lbl_803470A0);
        }
    }
    action->Set(0, 2, 0x120, 3);
}
}
