#include "game/Field.h"
#include "game/GameTime.h"
#include "game/ObjectBoxStorage.h"
#include "dolphin/mtx.h"
#include "game/ActorSpeed.h"
#include "game/Virtual.h"

namespace {
struct AnimalStream : BoxStream {
    virtual void TransferTime(GameTime* time) = 0;

    void TransferStat(s32& value) {
        Transfer(&value, sizeof(value));
    }

    void TransferFlag(u8& flag) {
        Transfer(&flag, sizeof(flag));
    }
};

struct MovementRecord {
    virtual ~MovementRecord();
    virtual void Serialize(AnimalStream*) = 0;
};
} // namespace

extern "C" {
void SerializeAnimalRecord(void*, AnimalStream*);

void SerializeCompanionRecord(void* self, AnimalStream* stream) {
    SerializeAnimalRecord(self, stream);
    Field<MovementRecord>(self, 0x24).Serialize(stream);
    stream->TransferStat(Field<s32>(self, 0x6C));
    stream->TransferStat(Field<s32>(self, 0x78));
    stream->TransferStat(Field<s32>(self, 0x84));
    stream->TransferStat(Field<s32>(self, 0x90));
    stream->TransferStat(Field<s32>(self, 0x9C));
    stream->TransferStat(Field<s32>(self, 0xA8));
    stream->TransferStat(Field<s32>(self, 0xB4));
    stream->TransferFlag(Field<u8>(self, 0xC0));
    stream->TransferFlag(Field<u8>(self, 0xC1));
    stream->TransferFlag(Field<u8>(self, 0xC2));
    stream->TransferFlag(Field<u8>(self, 0xC3));
    stream->TransferStat(Field<s32>(self, 0xC4));
    stream->TransferStat(Field<s32>(self, 0xD0));
    stream->TransferStat(Field<s32>(self, 0xDC));
    stream->TransferTime(&Field<GameTime>(self, 0xE8));
    stream->TransferTime(&Field<GameTime>(self, 0xF0));
    stream->TransferTime(&Field<GameTime>(self, 0xF8));
    stream->TransferTime(&Field<GameTime>(self, 0x100));
    stream->TransferTime(&Field<GameTime>(self, 0x108));
    stream->TransferStat(Field<s32>(self, 0x110));
    stream->TransferStat(Field<s32>(self, 0x11C));
    stream->TransferStat(Field<s32>(self, 0x128));
    stream->TransferStat(Field<s32>(self, 0x134));
    stream->TransferStat(Field<s32>(self, 0x140));
    stream->TransferStat(Field<s32>(self, 0x14C));
    stream->TransferTime(&Field<GameTime>(self, 0x158));
    stream->TransferFlag(Field<u8>(self, 0x160));
    stream->TransferFlag(Field<u8>(self, 0x161));
    stream->TransferFlag(Field<u8>(self, 0x162));

    u8 reserved[40];
    stream->Transfer(reserved, sizeof(reserved));
}

void SetActorPosition(void*, const Vec*);
f32 GetLivestockModelScale(s32);
void PlaySheepActionMotionAtSpeed(void*, s32, s32, s32, f32);
void SetLivestockModelTextureFrame(void*, s32, s32);
void SetCompanionState(void*, s32);
void IncreaseSheepGoatChaseDrive(void*);
u8 AdvanceAnimalMovement(void*, s32);
void ChooseAnimalWanderTarget(void*, s32, const Vec*, const Vec*);

static inline void PlayMotion(void* self, s32 motion) {
    SetLivestockModelTextureFrame(Field<void*>(self, 0xD8), *Field<s32*>(self, 0xD0), 0);
    u8* animal = Field<u8*>(self, 0xD0);
    s32 type = Field<s32>(animal, 0);
    f32 speed = Field<f32>(animal, 0x34);
    f32 rate = 30.0f * speed / (1.5f * GetLivestockModelScale(type));
    s32 variation = Field<Method0<0x20, 8, s32>*>(self, 0xD0)->Invoke();
    PlaySheepActionMotionAtSpeed(Field<void*>(self, 0xD8), type, motion, variation, rate);
}

void BeginCompanionWalk(void* self) {
    PlayMotion(self, 2);
    u8* movement = Field<u8*>(self, 0xD0) + 0x24;
    if (Field<u8>(movement, 0x44)) {
        ChooseAnimalWanderTarget(movement, Field<s32>(self, 0x64), &Field<Vec>(self, 0x4C),
                    &Field<Vec>(self, 0x58));
    }
}

void BeginCompanionChase(void* self) {
    PlayMotion(self, 4);
    Field<u8>(self, 0x174) = 0;
    IncreaseSheepGoatChaseDrive(Field<void*>(self, 0xD0));
}

static inline void SyncDirection(void* self) {
    Vec& direction = Field<Vec>(self, 0x58);
    const Vec& source = Field<Vec>(Field<void*>(self, 0xD0), 0x58);
    direction.x = source.x;
    direction.y = source.y;
    direction.z = source.z;
}

static inline void SyncPosition(u8* self) {
    Vec position = Field<Vec>(Field<void*>(self, 0xD0), 0x4C);
    SetActorPosition(self + 0x30, &position);
    SyncDirection(self);
}

void AdvanceCompanionWalk(u8* self) {
    if (!AdvanceAnimalMovement(Field<u8*>(self, 0xD0) + 0x24, 1)) {
        SyncDirection(self);
        SetCompanionState(self, 5);
        return;
    }
    SyncPosition(self);
}

void AdvanceCompanionChase(u8* self) {
    AdvanceAnimalMovement(Field<u8*>(self, 0xD0) + 0x24, 1);
    SyncPosition(self);
}

void FinishCompanionChase(void* self) {
    void* animal = Field<void*>(self, 0xD0);
    if (Field<u8>(animal, 0x68)) {
        Field<f32>(Field<void*>(self, 0xD0), 0x34) =
            ActorSpeed(Field<s32>(animal, 0), ActorSpeed::Group).Get() / 30.0f;
        SetCompanionState(self, 5);
    }
}
}
