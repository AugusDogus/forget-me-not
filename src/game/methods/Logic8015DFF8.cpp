#include "game/PetController.h"
#include "game/Field.h"
#include "game/MapWorld.h"

#ifdef AWL_HOST
#include "game/FieldActor.inl"
#include "game/ResidentSlot.h"
#include "game/SaveGame.h"
#include "sdk/pets.h"
#else
struct PetActorState {
    u8 data[0x3EC];
    s32 field3EC;
    u8 data3F0[0x414 - 0x3F0];
    PetSave pets[2];
};

struct PetGameData {
    u8 data[0x11CC8];
    s32 carried;
    u8 data11CCC[0x14D50 - 0x11CCC];
    PetSave pet;
    u8 data14DE4[0x29C78 - 0x14DE4];
    Vec positions[65];
    Vec headings[65];
    s32 rooms[65];
};

#endif

extern "C" {
#ifndef AWL_HOST
extern PetActorState* gRuntimeState;
extern PetGameData* gSaveGame;
#endif
extern void* gResidentManager;
void ResetActorPath(PetPose*);
void AdvanceCatTimers(PetController*);
#ifdef AWL_HOST
s32 SetActorLocation(ItemGroup59&, s32, const Vec&);
ResidentSlot* GetCatModelSlot(void*, s32);
void StorePetActorState(const PetController*, bool, u8);
#else
bool SetActorLocation(ActorLink<2>&, s32, const Vec&);
void* GetCatModelSlot(void*, s32);
#endif
void LoadCatModelSlot(void*, s32);
void SetActorPathCollider(PetPose*, MapObjectBase*);
s32 CalculateActorPathHeading(PetPose*, Vec);
void SetPetMotionState(PetController*, s32, s32, s32);
f64 cos(f64);
}

inline void PetController::Load(const PetSave& pet) {
    status = pet.status;
    hidden = pet.hidden;
    state = pet.state;
    field64 = pet.field64;
    field68 = pet.field68;
    timer = pet.timer;
    interval = pet.interval;
    expired = pet.expired;
    elapsed = pet.elapsed;
    limit = pet.limit;
    time = pet.time;
    field1FE = pet.field7D;
    variant = pet.variant;
}

static inline void SetDirection(PetPose& pose, Vec value) {
    pose.direction = value;
    pose.angle = CalculateActorPathHeading(&pose, value);
}

static inline Vec Position(const PetPose& pose) {
    return pose.position;
}

static inline Vec Direction(const PetPose& pose) {
    return pose.direction;
}

PetController::PetController(s32 modelId, s32 actor, bool persistent, u8 index)
#ifdef AWL_HOST
    : PositionedActor(actor, 1, 0), object(), saved(persistent) {
#else
    : ActorBase(actor, 1, 0), object(), saved(persistent) {
#endif
    id = modelId;
    ResetActorPath(&status);
    if (saved) {
        Load(gSaveGame->pet);
    } else {
#ifdef AWL_HOST
        Load(AwlTemporaryPet(index));
#else
        Load(gRuntimeState->pets[index]);
#endif
    }
    Vec adjusted = ::Position(status);
    adjusted.y = gMapWorld->RoomHeight(status.room, &adjusted);
    status.SetPosition(adjusted);
    AdvanceCatTimers(this);
    mode = 0;
    phase = 1;
    point = origin;
    target = origin;
    step = origin;
    offset = origin;
    speed = 0.0f;
    frames = 0;
    animation = 0;
    animationMode = 0;
    variation = 0;
    rate = 1.0f;
    SetActorLocation(*this, status.room, ::Position(status));
#ifdef AWL_HOST
    direction = ::Direction(status);
#else
    heading = ::Direction(status);
#endif
    model = GetCatModelSlot(gResidentManager, id);
    LoadCatModelSlot(model, id);
    object.ConfigureById(id);
    object.pose = this;
    object.Attach();
    SetActorPathCollider(&status, &object);

#ifdef AWL_HOST
    s32 carried = gSaveGame->player.carried;
#else
    s32 carried = gSaveGame->carried;
#endif
    if ((carried == 60 && id == 43) || (carried == 58 && id == 41) || (carried == 59 && id == 42)) {
#ifdef AWL_HOST
        AwlSetCarriedPetModel(model->resources.model);
#else
        gRuntimeState->field3EC = Field<s32>(model, 0x14);
#endif
        status.room = gSaveGame->rooms[0];
#ifdef AWL_HOST
        SetDirection(status, gSaveGame->directions[0]);
#else
        SetDirection(status, gSaveGame->headings[0]);
#endif
        status.SetPosition(gSaveGame->positions[0]);
        state = 35;
        SetPetMotionState(this, 18, 10, 10);
        SetActorLocation(*this, status.room, ::Position(status));
#ifdef AWL_HOST
        direction = ::Direction(status);
#else
        heading = ::Direction(status);
#endif
    } else {
        s32 previous = state;
        state = 35;
        SetPetMotionState(this, previous, 10, 10);
    }
#ifdef AWL_HOST
    cosine = cos(3.14159274f);
#else
    cosAngle = cos(3.14159274f);
#endif
}

#ifdef AWL_HOST
s32 PetMapObject::Kind() { return pose->room; }
Vec* PetMapObject::Position() { return &pose->position; }
Vec* PetMapObject::Heading() { return &pose->direction; }

PetController::~PetController() {
    model->Release();
    object.Detach();
    StorePetActorState(this, saved, id != 41);
    CopyCurrentGameTime(&AwlPetLastUpdate());
}
#endif
