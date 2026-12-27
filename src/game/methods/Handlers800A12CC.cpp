#include "game/Animation.h"
#include "game/CropGraphic.h"

extern "C" {
s32 GetFoliageCropAnimation(s32, s32);
s32 GetRootCropAnimation(s32, s32);
AnimationPose* GetActorModelPose(ActorModel*);
void SetAnimationPoseScale(AnimationPose*, f32, f32, f32);
void SetAnimationPoseEuler(AnimationPose*, f32, f32, f32);
void SetAnimationPoseTranslation(AnimationPose*, f32, f32, f32);
}

inline void CropGraphic::SetPose(const Vec& point, f32 angle) {
    position.x = point.x;
    position.y = point.y;
    position.z = point.z;
    yaw = angle;
    f32 rotation = yaw;
    AnimationPose* pose = GetActorModelPose(model);
    pose->flags = 0;
    SetAnimationPoseScale(pose, 1.0f, 1.0f, 1.0f);
    SetAnimationPoseEuler(pose, 0.0f, rotation, 0.0f);
    SetAnimationPoseTranslation(pose, position.x, position.y, position.z);
}

extern "C" {
void SetFoliageCropPose(CropGraphic* self, const Vec& position, f32 yaw) {
    self->SetPose(position, yaw);
}

void SetFoliageCropStage(CropGraphic* self, s32 stage) {
    CropModel* model = GetFoliageCropModel(self, self->crop);
    SetFoliageCropModelStage(self, stage, GetFoliageCropAnimation(stage, self->stage), model);
}

void SetRootCropStage(CropGraphic* self, s32 stage) {
    CropModel* model = GetRootCropModel(self, self->crop);
    SetRootCropModelStage(self, stage, GetRootCropAnimation(stage, self->stage), model);
}

void SetRootCropPose(CropGraphic* self, const Vec& position, f32 yaw) {
    self->SetPose(position, yaw);
}
}

#include "game/Field.h"
#include "game/GameTime.h"
#include "game/ObjectBoxStorage.h"
#include "game/AnimalStream.h"

#ifdef AWL_HOST
#include "game/RideAnimal.h"
typedef AnimalModel LargeAnimalModel;
typedef MotionSequence CharacterMotion;
#else
namespace {
struct GrassRecord {
    virtual ~GrassRecord();
    virtual void Serialize(BoxStream*);
    u16 growth;
    s8 variant;
};

struct AnimalRecord {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    GameTime birthday;
    GameTime created;
    virtual u8 Sick() const;
};

struct Horse : AnimalRecord {
    u8 field24[0x114 - 0x24];
    GameTime timer;
};

struct LargeAnimalModel;
struct CharacterMotion;

struct RideAnimal {
    enum State { Idle = 3 };

    u8 field00[0xD0];
    Horse* data;
    s32 state;
    LargeAnimalModel* model;
    u8 fieldDC[0x1E4 - 0xDC];
    s32 item;
    u8 field1E8[0x214 - 0x1E8];
    s32 previousState;
    u8 field218[0x2A4 - 0x218];
    u32 timer;
};
} // namespace
#endif

extern "C" {
u8 IsGameTimeAfter(const GameTime*, const GameTime&);
void PlayHorseActionMotion(LargeAnimalModel*, s32, u8);
void SetLivestockModelTextureFrame(LargeAnimalModel*, s32, s32);
void SetHorseState(RideAnimal*, s32);
void ExecuteHorseCommand(RideAnimal*, s32);
void AdvanceHorseState(RideAnimal*);
void ResetHorseDailyInteractions(Horse*);
void ApplyHorseAutoFeeding(Horse*, s32);
s32 ChooseSickHorseMotion(Horse*, u8);
u8 IsCurrentMotionFinished(const CharacterMotion*);
extern GameTime* gClockAlias;

s32 GetGrassVariant(const GrassRecord* grass) {
    return grass->variant;
}

s32 SetGrassVariant(GrassRecord* grass, u8 variant) {
    grass->variant = variant;
    return grass->variant;
}

void SerializeAnimalRecord(AnimalRecord* animal, AnimalStream* stream) {
    stream->Transfer(&animal->kind, sizeof(animal->kind));
    stream->Transfer(&animal->variant, sizeof(animal->variant));
    stream->Transfer(&animal->id, sizeof(animal->id));
    stream->Transfer(&animal->sex, sizeof(animal->sex));
    stream->TransferTime(&animal->birthday);
    stream->TransferTime(&animal->created);
}

static inline bool HorseMotionFinished(const RideAnimal* self) {
#ifdef AWL_HOST
    return IsCurrentMotionFinished(&self->model->playback) != 0;
#else
    return IsCurrentMotionFinished(&Field<CharacterMotion>(self->model, 0x54)) != 0;
#endif
}

void StartHorseCommandMotion(RideAnimal* self, s32 motion) {
    PlayHorseActionMotion(self->model, motion, self->data->Sick());
}

void FinishHorseCommandMotion(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        SetHorseState(self, RideAnimal::Idle);
    }
}

void BeginHorseIllnessRest(RideAnimal* self) {
    SetLivestockModelTextureFrame(self->model, self->data->kind, 4);
    PlayHorseActionMotion(self->model, 9, self->data->Sick());
}

void CheckHorseIllnessRestTimer(RideAnimal* self) {
    if (!IsGameTimeAfter(&self->data->timer, *gClockAlias)) {
        ResetHorseDailyInteractions(self->data);
        if (self->data->Sick()) {
            ExecuteHorseCommand(self, ChooseSickHorseMotion(self->data, 0));
            return;
        }
        SetHorseState(self, RideAnimal::Idle);
    }
}

void EnterHorseIdle(RideAnimal* self) {
    SetLivestockModelTextureFrame(self->model, self->data->kind, 0);
    PlayHorseActionMotion(self->model, 0, self->data->Sick());
}

void BeginHorseStaminaRest(RideAnimal* self) {
    SetLivestockModelTextureFrame(self->model, self->data->kind, 4);
    PlayHorseActionMotion(self->model, 9, self->data->Sick());
}

void BeginHorseAutoFeeding(RideAnimal* self) {
    PlayHorseActionMotion(self->model, 5, self->data->Sick());
    ApplyHorseAutoFeeding(self->data, self->item);
    self->timer = 0;
}

void FinishHorseArrivalAction(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        SetHorseState(self, RideAnimal::Idle);
    }
}

void AdvanceHorseFeedFallback(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        AdvanceHorseState(self);
    }
}

void FinishHorseFeedFallbackReaction(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        SetHorseState(self, RideAnimal::Idle);
    }
}

void FinishHorseTalkReaction(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        SetHorseState(self, self->previousState);
    }
}

void FinishHorsePetReaction(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        SetHorseState(self, self->previousState);
    }
}

void PrepareHorseForWashing(RideAnimal* self) {
    PlayHorseActionMotion(self->model, 0, self->data->Sick());
}

void StartHorseWashMotion(RideAnimal* self) {
    PlayHorseActionMotion(self->model, 22, self->data->Sick());
}

void AdvanceHorseWashing(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        AdvanceHorseState(self);
    }
}

void FinishHorseWashing(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        SetHorseState(self, RideAnimal::Idle);
    }
}
}
