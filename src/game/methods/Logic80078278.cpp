#include "dolphin/types.h"
#include "game/RoomActors.h"
#include "game/Field.h"
#include "game/ActorModel.h"
#include "game/Camera.h"
#include "game/ChildStats.h"
#include "game/ResidentRecord.h"
#ifdef AWL_HOST
#include "game/EventCharacter.h"
#include "game/ResidentSlots.h"
#endif

extern "C" void RecordResidentLocation(ResidentRecord* self, s16 value) {
    for (s32 i = 1; i < 3; ++i) {
        self->visited[i - 1] = self->visited[i];
    }
    self->visited[2] = value;
}

extern "C" {
u32 GetChildSkillAbility(const ChildStats* self, s32 index) {
    return self->entries[index].ability;
}

u32 GetChildSkillInterest(const ChildStats* self, s32 index) {
    return self->entries[index].interest;
}

u32 GetChildAbilityPoints(const ChildStats* self, s32 index) {
    return self->entries[index].abilityPoints;
}

u32 GetChildInterestPoints(const ChildStats* self, s32 index) {
    return self->entries[index].interestPoints;
}

bool CheckResidentActivityCondition(s32 condition, s32 id, s32 variant, s32 value);
s32 GetResidentModelVariant(Resident*);

bool CheckResident9Condition12(const RoomActors* self) {
    Resident* resident = self->residents[9];
    if (resident) {
        bool ignoreVariant = resident->mode == 1 || resident->mode == 3;
        s32 variant = !ignoreVariant ? resident->variant : -1;
        return CheckResidentActivityCondition(12, resident->id, variant, GetResidentModelVariant(resident));
    }
    return false;
}

extern void* gSaveGame;
u32 ResidentProfileValue(ResidentSave*, s32);

u32 GetAverageResidentAffinity(RoomActors*) {
    void* data = gSaveGame;
    u32 total = 0;
    u32 count = 0;
    for (s32 slot = 1; slot < 34; ++slot) {
        ResidentSave* resident = SavedResident(data, RoomActors::ActorId(slot));
#ifdef AWL_HOST
        if (resident->taskType != 0) {
#else
        if (Field<s8>(resident, 6) != 0) {
#endif
            total += ResidentProfileValue(resident, 0);
            ++count;
        }
    }
    bool hasValues = total != 0 && count != 0;
    return hasValues ? total / count : 0;
}

void BeginShadowShader(s32);
MtxPtr GetCameraView(Camera*);
void EndShadowShader();

void DrawCatModel(void* self) {
    BeginShadowShader(1);
#ifdef AWL_HOST
    static_cast<ResidentSlot*>(self)->resources.model->Draw(GetCameraView(gCamera), 0);
#else
    Field<ActorModel*>(self, 0x14)->Draw(GetCameraView(gCamera), 0);
#endif
    EndShadowShader();
}

#ifdef AWL_HOST
u8* AllocateRingBufferSlot(RingBuffer*);

void* AcquireLivestockModelStorage(ResidentSlots* self) {
    return AllocateRingBufferSlot(&self->pools[0]);
}

void* AcquireBirdModelStorage(ResidentSlots* self) {
    return AllocateRingBufferSlot(&self->pools[1]);
}

void* GetCatModelStorage(const ResidentSlots* self, s32 id) {
    return id == 43 ? self->catStorage : self->extraStorage[id - 41];
}
}
#else
extern const char lbl_802AABE0[];
void* AllocateRingBufferSlot(void*, const char*, s32);

void* AcquireLivestockModelStorage(u8* self) {
    return AllocateRingBufferSlot(self + 0x6B8C, lbl_802AABE0, 1236);
}

void* AcquireBirdModelStorage(u8* self) {
    return AllocateRingBufferSlot(self + 0x6BB0, lbl_802AABE0, 1245);
}
}

struct CharacterResources {
    u8 data[0x6ADC];
    void* resources[40];
    void* special;
};

extern "C" void* GetCatModelStorage(const CharacterResources* self, s32 id) {
    if (id == 0x2B) {
        return self->special;
    }
    return self->resources[id];
}
#endif

extern "C" {
bool IsEventActorInInitState(const void*);
s32 EnterEventActorState(void*, s32);

void EnableEventActor(void* self) {
    if (IsEventActorInInitState(self)) {
        EnterEventActorState(self, 1);
#ifdef AWL_HOST
        static_cast<Cast::Actor*>(self)->model->locked = false;
#else
        Field<u8>(Field<void*>(self, 0xD4), 0x15C) = 0;
#endif
    }
}
}
