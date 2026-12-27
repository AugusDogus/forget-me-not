#include "game/Field.h"

#ifdef AWL_HOST
#include "game/CropSave.h"
#include "game/RideAnimal.h"

CropSlot::CropSlot() : CropSlotData() {}
CropSlot::~CropSlot() {}
#else
struct CropSlot;
struct RideAnimal;
struct Horse;
struct HorseAction;
#endif

extern "C" {
void MoveRiddenHorse(RideAnimal*);
void ResolveHorseAffectionInteraction(Horse*, HorseAction*, s32, s32, s32, u8);
s32 GetHorseTalkLongDelay(Horse*, u8, u8);
s32 GetHorseTalkShortDelay(Horse*, u8, u8);
s32 GetHorsePetLongDelay(Horse*, u8, u8);
s32 GetHorsePetShortDelay(Horse*, u8, u8);
#ifndef AWL_HOST
extern s32 lbl_80297CCC[];

CropSlot* ConstructCropSlot(CropSlot* slot) {
    Field<s32*>(slot, 4) = lbl_80297CCC;
    s8& type = Field<s8>(slot, 0);
    u8& location = Field<u8>(slot, 1);
    u16& age = Field<u16>(slot, 2);
    type = 0;
    location = 0;
    age = 0;
    return slot;
}
#endif

f32 UpdateHorseReverseSpeed(RideAnimal* self) {
#ifdef AWL_HOST
    f32& speed = self->speed;
    speed += self->acceleration;
    if (speed > 0.0f) speed = 0.0f;
    if (speed < self->targetSpeed) speed = self->targetSpeed;
#else
    f32& speed = Field<f32>(self, 0x1F0);
    speed += Field<const f32>(self, 0x1F4);
    if (speed > 0.0f) {
        speed = 0.0f;
    }
    if (speed < Field<const f32>(self, 0x1EC)) {
        speed = Field<const f32>(self, 0x1EC);
    }
#endif
    MoveRiddenHorse(self);
    return 0.5f;
}

RideAnimal* UpdateHorseBraking(RideAnimal* self) {
#ifdef AWL_HOST
    self->speed *= 0.8f;
#else
    Field<f32>(self, 0x1F0) *= 0.8f;
#endif
    return self;
}

void ApplyHorseTalkInteraction(Horse* horse, HorseAction* action, u8 firstModifier, u8 secondModifier) {
#ifdef AWL_HOST
    bool& talkedToday = horse->talked;
#else
    u8& talkedToday = Field<u8>(horse, 0x14C);
#endif
    ResolveHorseAffectionInteraction(horse, action, 10,
                                     GetHorseTalkLongDelay(horse, firstModifier, secondModifier),
                                     GetHorseTalkShortDelay(horse, firstModifier, secondModifier),
                                     talkedToday);
    talkedToday = 1;
}

void ApplyHorsePetInteraction(Horse* horse, HorseAction* action, u8 firstModifier, u8 secondModifier) {
#ifdef AWL_HOST
    bool& pettedToday = horse->petted;
#else
    u8& pettedToday = Field<u8>(horse, 0x14D);
#endif
    ResolveHorseAffectionInteraction(horse, action, 15,
                                     GetHorsePetLongDelay(horse, firstModifier, secondModifier),
                                     GetHorsePetShortDelay(horse, firstModifier, secondModifier),
                                     pettedToday);
    pettedToday = 1;
}
}
