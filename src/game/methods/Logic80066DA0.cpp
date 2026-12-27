#include "game/Field.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "dolphin/mtx.h"

#ifdef AWL_HOST
#include "game/ResidentTarget.h"
#include "game/SaveGame.h"
extern "C" {
bool FinishResidentTarget(Resident*, const ResidentTarget&, bool);
extern u32 lbl_80346DA0, lbl_80346DA4;
extern const u32 lbl_8034A4DC;
}
#else
struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
};

struct ActionTriple {
    PairData data;
    u8 third;
};

struct ActionArgs {
    s32 type;
    ActionPair pair;
    u8 third;
    u8 remaining[17];

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTriple& data) : type(5) {
        ActionTriple local;
        local.data = data.data;
        local.third = data.third;
        pair = local.data.pair;
        third = local.third;
    }
};

extern "C" {
extern const PairData defaultActionTriplePair;
extern const u8 defaultActionTripleThird;
void* ReplaceResidentAction(s32, void*, void*, void*);
}

enum ResidentActorId { NoActor = -1, LastActor = 64 };

struct ActionData {
    s32 kind;
    s32 values[3];
};

extern "C" {
void ApplyResidentMotionMode(void*, const ActionData&, s32);
ActionData CopyResidentMotionMode(const ActionData*);

extern u32 lbl_80346DA0, lbl_80346DA4;
extern const u32 lbl_8034A4DC;
extern u8* gSaveGame;
}

#endif

struct Class_802A8E0C {
    explicit Class_802A8E0C(s32 id);

    virtual ~Class_802A8E0C() {}

    s32 id;
    const void* entry;
};

extern "C" u32 ReadFirstResidentTraitScore(const Class_802A8E0C*);

static inline bool FinishEarly(s32 id) {
    Class_802A8E0C profile(id);
    u32 start = lbl_80346DA0;
    u32 roll = start + NextRandom() % (lbl_80346DA4 - start + 1);
    return roll < ReadFirstResidentTraitScore(&profile);
}

#ifdef AWL_HOST
extern "C" bool TryFinishResidentTargetAction(ResidentTargetAction* self, u32) {
    ResidentCounter& timer = self->first;
    if (timer.value == timer.maximum) return FinishResidentTarget(self->resident, self->target, false);
    if ((self->target.flags & 2) && timer.value >= self->mode) {
        if (FinishEarly(self->resident->id)) timer.value = timer.maximum;
    } else {
        Vec target = gSaveGame->positions[self->target.id];
        Vec current = self->resident->position;
        target.y = current.y = 0.0f;
        if (PSVECSquareDistance(&target, &current) > lbl_8034A4DC * lbl_8034A4DC)
            timer.value = timer.maximum;
    }
    return false;
}
#else
extern "C" s32 TryFinishResidentTargetAction(void* self) {
    u32& elapsed = Field<u32>(self, 0x20);
    if (elapsed == Field<u32>(self, 0x24)) {
        u8 flags = Field<u8>(self, 0xE);
        if (flags & 1) {
            ApplyResidentMotionMode(Field<void*>(self, 8), CopyResidentMotionMode(&Field<ActionData>(self, 0x10)), 0);
            ActionArgs args;
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(0, resident + 0x2D8, resident, &args);
            return 1;
        } else if (flags & 2) {
            ActionTriple value;
            value.data = defaultActionTriplePair;
            value.third = defaultActionTripleThird;
            value.data.pair.first = 0;
            value.data.pair.second = 0;
            value.third = 0;
            ActionArgs args(value);
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(13, resident + 0x1B8, resident, &args);
            return 1;
        } else {
            ActionArgs args;
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(14, resident + 0x1B8, resident, &args);
        }
        return 1;
    }
    if ((Field<u8>(self, 0xE) & 2) && elapsed >= Field<u32>(self, 0x38)) {
        if (FinishEarly(Field<Resident*>(self, 8)->id)) {
            elapsed = Field<u32>(self, 0x24);
        }
    } else {
        ResidentActorId id = static_cast<ResidentActorId>(Field<s16>(self, 0xC));
        Vec target = Field<Vec>(gSaveGame + id * sizeof(Vec), 0x29C78);
        Vec current = Field<Vec>(Field<void*>(self, 8), 0x4C);
        target.y = 0.0f;
        current.y = 0.0f;
        if (PSVECSquareDistance(&target, &current) > lbl_8034A4DC * lbl_8034A4DC) {
            elapsed = Field<u32>(self, 0x24);
        }
    }
    return 0;
}
#endif
