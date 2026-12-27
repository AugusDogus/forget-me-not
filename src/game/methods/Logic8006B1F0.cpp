#include "game/ActorSpeed.h"
#include "game/Field.h"
#include "game/Random.h"
#include "game/RoomActors.h"

struct Class_802A8E0C {
    explicit Class_802A8E0C(s32 actor);

    virtual ~Class_802A8E0C() {}

    s32 id;
    const void* entry;
};

struct ResidentMovement {
    u8 data00[8];
    Resident* resident;
    u8 flags;
    u8 data0D[0xF];
    f32 speed;
};

extern "C" {
extern const f32 lbl_8024F320[3];
extern u32 lbl_80346DD8, lbl_80346DDC, lbl_80346DE0, lbl_80346DE4, lbl_80346DE8;
extern u32 lbl_80346DEC, lbl_80346DF0, lbl_80346DF4, lbl_80346DF8, lbl_80346DFC;
extern u8* gSaveGame;
ResidentSave* GetResidentSave(Resident*);
s32 GetResidentSchedulePhase(Resident*);
void SetResidentMotionState(Resident*, s32);
void EndResidentLookAt(Resident*);
u32 ReadFirstResidentTraitScore(const Class_802A8E0C*);
u32 GetResidentActivityScore(const Class_802A8E0C*);
u32 GetChildSkillAbility(const void*, s32);
u32 GetChildAbilityLimit(const void*, s32);
}

static inline u32 RandomRange(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline u8* Stats() {
    return gSaveGame + 0x14A68;
}

static inline s32 GetId(const Resident* actor) {
    return actor->id;
}

extern "C" void InitializeResidentMovementSpeed(ResidentMovement* self) {
    u8* stats;
    ResidentSave* save;
    s32 id = GetId(self->resident);
    save = GetResidentSave(self->resident);
    self->speed = ActorSpeed(id).Get() * lbl_8024F320[GetResidentSchedulePhase(self->resident)];
    EndResidentLookAt(self->resident);
    switch (id) {
    case 1: {
        s32 mode = 3;
        Class_802A8E0C profile(1);
        if (Field<u8>(save, 7) >= RandomRange(lbl_80346DD8, lbl_80346DDC)) {
            stats = Stats();
            u32 current = GetChildSkillAbility(stats, 2);
            u32 maximum = GetChildAbilityLimit(stats, 2);
            if (current * 100 / maximum >= RandomRange(lbl_80346DE0, lbl_80346DE4)) {
                u32 roll = RandomRange(lbl_80346DE8, lbl_80346DEC);
                if (ReadFirstResidentTraitScore(&profile) >= roll) {
                    mode = 4;
                    self->speed *= 1.2f;
                }
            } else {
                u32 roll = RandomRange(lbl_80346DF0, lbl_80346DF4);
                if (GetResidentActivityScore(&profile) < roll) {
                    mode = 5;
                    self->speed *= 0.8f;
                }
            }
        } else {
            u32 roll = RandomRange(lbl_80346DF8, lbl_80346DFC);
            if (GetResidentActivityScore(&profile) < roll) {
                mode = 5;
                self->speed *= 0.8f;
            }
        }
        SetResidentMotionState(self->resident, mode);
        break;
    }
    case 14:
        SetResidentMotionState(self->resident, Field<u32>(save, 8) >= 70000 ? 1 : 0);
        break;
    case 11:
        if (self->flags & 4) {
            SetResidentMotionState(self->resident, 2);
        }
        break;
    }
    if (self->flags & 4) {
        self->speed *= 1.6789;
    }
}
