#include "game/PetSave.h"
#include "game/Field.h"
#include "game/Random.h"

struct PetRuntime {
    u8 data[0x3F5];
    bool field3F5;
    u8 data3F6[0x414 - 0x3F6];
    PetSave pets[2];
};

extern "C" {
extern const PetSpawn savedPetSpawnPoints[];
extern const PetSpawn lbl_802562B8[];
extern s32 lbl_803488A0;
extern s32 lbl_803488A4;
extern s32 lbl_803488A8;
extern s32 lbl_803488AC;
extern const s32 lbl_8034B7A8;
extern const s32 lbl_8034B7AC;
extern PetRuntime* gRuntimeState;
extern void* gSaveGame;
void UnsetGameTime(GameTime*);
void ResetActorPath(PetPose*);
void SetActorPathHeading(PetPose*, s32);
}

static inline s32 InRange(s32 minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

static inline PetSave& TemporaryPet(u8 index) {
    return gRuntimeState->pets[index];
}

static inline PetSave& GetPet(bool saved, u8 index) {
    return saved ? Field<PetSave>(gSaveGame, 0x14D50) : TemporaryPet(index);
}

inline void PetSave::Place(const PetSpawn* spawn) {
    status.room = spawn->room;
    status.SetPosition(spawn->position);
    SetActorPathHeading(&status, spawn->angle);
}

extern "C" void InitializeTemporaryPets() {
    for (u32 i = 0; i < 2; ++i) {
        PetSave& pet = TemporaryPet(i);
        const PetSpawn* spawn = &lbl_802562B8[i];
        ResetActorPath(&pet.status);
        pet.status.room = spawn->room;
        pet.status.SetPosition(spawn->position);
        SetActorPathHeading(&pet.status, InRange(lbl_803488A0, lbl_803488A4));
        pet.hidden = false;
        pet.state = 2;
        pet.field64 = 35;
        pet.field68 = 100;
        pet.timer = 0;
        pet.interval = 100;
        pet.elapsed = 0;
        pet.limit = 100;
        pet.expired = false;
        pet.field7D = false;
        pet.variant = 0;
        UnsetGameTime(&pet.time);
    }
}

PetSave::PetSave() {
    const PetSpawn* const spawn = savedPetSpawnPoints;
    ResetActorPath(&status);
    Place(spawn);
    hidden = false;
    state = 1;
    field64 = 1;
    field68 = 10;
    timer = 0;
    interval = 100;
    elapsed = 0;
    limit = InRange(lbl_8034B7A8, lbl_8034B7AC);
    expired = false;
    field7D = false;
    variant = InRange(lbl_803488A8, lbl_803488AC);
    UnsetGameTime(&time);
}

PetSave::~PetSave() {}

extern "C" void ResetPetForSleep(PetSave* pet) {
    pet->timer = 0;
    pet->interval = 5;
    if (pet->status.room == 1) {
        pet->Place(savedPetSpawnPoints);
        pet->state = 2;
        if (pet->elapsed > pet->limit) {
            pet->elapsed = pet->limit;
            pet->expired = false;
        }
        gRuntimeState->field3F5 = false;
    }
}

extern "C" void PlacePetAtDefaultSpawn(PetSave* pet) {
    pet->Place(savedPetSpawnPoints);
    pet->state = 2;
}

extern "C" void RestorePetActorState(PetActor* actor, bool saved, u8 index) {
    PetSave& pet = GetPet(saved, index);
    actor->status = pet.status;
    actor->hidden = pet.hidden;
    actor->state = pet.state;
    actor->field64 = pet.field64;
    actor->field68 = pet.field68;
    actor->timer = pet.timer;
    actor->interval = pet.interval;
    actor->expired = pet.expired;
    actor->elapsed = pet.elapsed;
    actor->limit = pet.limit;
    actor->time = pet.time;
    actor->field1FE = pet.field7D;
    actor->variant = pet.variant;
}

extern "C" void StorePetActorState(const PetActor* actor, bool saved, u8 index) {
    PetSave& pet = GetPet(saved, index);
    pet.status = actor->status;
    pet.hidden = actor->hidden;
    pet.state = actor->state;
    pet.field64 = actor->field64;
    pet.field68 = actor->field68;
    pet.timer = actor->timer;
    pet.interval = actor->interval;
    pet.expired = actor->expired;
    pet.elapsed = actor->elapsed;
    pet.limit = actor->limit;
    pet.time = actor->time;
    pet.field7D = actor->field1FE;
    pet.variant = actor->variant;
}

extern "C" void GetPetActorAndModelIds(s32* id, s32* model, bool saved, s32 index) {
    s32 value = saved ? Field<s32>(gSaveGame, 0x29A64) : lbl_802562B8[index].id;
    s32 modelId;
    if (value == 41) {
        modelId = 58;
    } else if (value == 42) {
        modelId = 59;
    } else {
        modelId = 60;
    }
    *id = value;
    *model = modelId;
}
