#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Field.h"

extern "C" {
extern s32 lbl_80347318;
extern s32 lbl_8034731C;
extern s32 lbl_80347320;
extern s32 lbl_80347324;
extern s32 lbl_80347328;
extern s32 lbl_8034732C;
extern s32 lbl_80347330;
extern s32 lbl_80347334;
extern s32 lbl_80347338;
extern s32 lbl_8034733C;
extern s32 lbl_80347340;
extern s32 lbl_80347344;
extern s32 lbl_80347348;
extern s32 lbl_8034734C;
extern s32 lbl_80347350;
extern s32 lbl_80347354;
extern s32 lbl_80347358;
extern s32 lbl_8034735C;
extern s32 lbl_80347360;
extern s32 lbl_80347364;
}

namespace {
struct Decision {
    s32 kind;
    u8 field04[0x98];
    s32 stat9C;
    u8 fieldA0[0x48];
    GameTime deadline;

    u8 Ready() const {
        if (*gClock > deadline) {
            return 1;
        }
        return 0;
    }

    void Schedule() {
        deadline = *gClock;
        s32 minimum = lbl_80347318;
        s32 roll = minimum + NextRandom() % (lbl_8034731C - minimum + 1);
        deadline.AddMinutes(roll + 10);
    }

    u8 Skip(const s32& divisor, const s32& minimum, const s32& maximum) const {
        s32 roll = minimum + NextRandom() % (maximum - minimum + 1);
        if (stat9C / divisor >= roll) {
            return 1;
        }
        return 0;
    }
};

struct Action {
    s32 motion;
    s32 mode;
    u16 sound;
    s32 effect;
};
} // namespace

extern "C" {
extern const u8 lbl_80250228[];
extern const u8 lbl_80250234[];
extern const u8 lbl_80250240[][9];
extern const u8 lbl_8025025C[][9];
extern const u8 lbl_80250278[];
extern const u8 lbl_8025028C[];
extern const u8 lbl_80250298[];
extern const u8 lbl_802502A4[][9];
extern const u8 lbl_802502C0[][9];
extern const u8 lbl_802502D4[];
extern const Action lbl_802502F8[];
extern const Action lbl_80250398[];

static inline s32 ChooseAction(Decision* self, const u8* standard, const u8* alternate) {
    if (!self->Ready()) {
        return 10;
    }
    self->Schedule();
    switch (self->kind) {
    case 24:
    default:
        return ChooseWeighted(standard, 9);
    case 25:
    case 26:
        return ChooseWeighted(alternate, 9);
    }
}

s32 ChooseCompanionIdleMotion(Decision* self) {
    return ChooseAction(self, lbl_8025028C, lbl_80250228);
}

s32 ChooseCompanionRestMotion(Decision* self) {
    return ChooseAction(self, lbl_80250298, lbl_80250234);
}

static inline s32 ChooseConditional(Decision* self, u32 row, const s32& divisor, const s32& minimum,
                                    const s32& maximum, const s32& altDivisor, const s32& altMin,
                                    const s32& altMax) {
    if (!self->Ready()) {
        return 10;
    }
    self->Schedule();
    switch (self->kind) {
    case 24:
    default:
        if (self->Skip(divisor, minimum, maximum)) {
            return 0;
        }
        return ChooseWeighted(lbl_802502A4[row], 9);
    case 25:
    case 26:
        if (self->Skip(altDivisor, altMin, altMax)) {
            return 0;
        }
        return ChooseWeighted(lbl_80250240[row], 9);
    }
}

s32 ChooseCompanionMovingFeedMotion(Decision* self) {
    return ChooseConditional(self, 0, lbl_80347344, lbl_80347348, lbl_8034734C, lbl_80347320,
                             lbl_80347324, lbl_80347328);
}

s32 ChooseCompanionAlternateFeedMotion(Decision* self) {
    return ChooseConditional(self, 1, lbl_80347350, lbl_80347354, lbl_80347358, lbl_8034732C,
                             lbl_80347330, lbl_80347334);
}

s32 ChooseCompanionDefaultFeedMotion(Decision* self) {
    return ChooseConditional(self, 2, lbl_8034735C, lbl_80347360, lbl_80347364, lbl_80347338,
                             lbl_8034733C, lbl_80347340);
}

s32 ChooseCompanionStandingMotion(Decision* self) {
    return ChooseAction(self, lbl_802502C0[1], lbl_8025025C[1]);
}

s32 ChooseCompanionPostRestMotion(Decision* self) {
    return ChooseAction(self, lbl_802502C0[2], lbl_8025025C[2]);
}

s32 ChooseCompanionRoamingMotion(Decision* self) {
    return ChooseAction(self, lbl_802502D4, lbl_80250278);
}

void CopyCompanionActionPreset(const Decision* self, Action* action, s32 index) {
    const Action* source;
    switch (self->kind) {
    case 24:
    default:
        source = &lbl_80250398[index];
        break;
    case 25:
    case 26:
        source = &lbl_802502F8[index];
        break;
    }
    *action = *source;
}
}

namespace {
struct Resident {
    u8 field00[0x1B];
    s8 animal;
};

struct ResidentLink : virtual Resident {};
} // namespace

extern "C" {
extern s32 lbl_80347368;
extern s32 lbl_8034736C;
extern s32 lbl_80347370;
extern s32 lbl_80347374;
extern u8* gSaveGame;

s32 NextCompanionDialogueMessage(void* self, s32* phase) {
    s32 result = -1;
    u32 roll = NextRandom();
    u8 selected = 0;
    u8 firstKind = 0;
    s32 id = Field<s32>(self, 8);
    Resident* owner = &Field<ResidentLink>(gSaveGame, 0x111DC);
    if (owner->animal == id) {
        selected = 1;
    }
    if (Field<s32>(self, 0) == 24) {
        firstKind = 1;
    }
    switch (*phase) {
    case 0:
        *phase = 1;
        if (Field<s32>(self, 0x110) != Field<s32>(self, 0x118)) {
            if (Field<u8>(self, 0xC2)) {
                result = 0x43;
            } else if (Field<s32>(self, 0x11C) == Field<s32>(self, 0x124)) {
                result = 0x45;
            } else {
                result = 0x44;
            }
            break;
        }
        // Fall through.
    case 1:
        *phase = 2;
        if (Field<s32>(self, 0x84) >= lbl_80347368) {
            if (Field<s32>(self, 0x110) != Field<s32>(self, 0x118)) {
                if (firstKind) {
                    result = 0x61 + roll % 3;
                } else {
                    result = 0x71 + roll % 3;
                }
            } else if (firstKind) {
                result = 0x5E + roll % 3;
            } else {
                result = 0x6E + roll % 3;
            }
            *phase = -1;
            break;
        }
        // Fall through.
    case 2:
        *phase = 3;
        if (selected) {
            if (Field<s32>(self, 0x110) != Field<s32>(self, 0x118) ||
                Field<s32>(self, 0x84) >= lbl_8034736C) {
                result = 0x4B + roll % 3;
            } else {
                result = 0x48 + roll % 3;
            }
            *phase = -1;
            break;
        }
        // Fall through.
    case 3:
        if (Field<s32>(self, 0x110) == Field<s32>(self, 0x118) && !selected) {
            if (Field<s32>(self, 0x78) >= lbl_80347370 || Field<s32>(self, 0x6C) >= lbl_80347374) {
                if (firstKind) {
                    result = 0x64 + roll % 5;
                } else {
                    result = 0x74 + roll % 5;
                }
            } else if (firstKind) {
                result = 0x69 + roll % 5;
            } else {
                result = 0x79 + roll % 5;
            }
        }
        *phase = -1;
        break;
    default:
        *phase = -1;
        break;
    }
    return result;
}
}
