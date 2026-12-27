#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/FieldEvent.h"
typedef CompanionData CompanionAnimal;
typedef FieldEvent AnimalEvent;
#else
struct AnimalEvent;
struct CompanionAnimal : VirtualPrefix<0x20> {
    virtual u8 Sick() const = 0;
};
#endif

extern "C" {
void SetCompanionState(void*, s32);
void SetCompanionAnnoyanceReaction(CompanionAnimal*, void*, s32);
void CopyCompanionActionPreset(const CompanionAnimal*, void*, s32);

#ifdef AWL_HOST
s32 HandleGoatMilkingRequest(CompanionController* controller, const AnimalEvent* event) {
    uaddr payload = event->data;
#else
s32 HandleGoatMilkingRequest(u8* controller, const AnimalEvent* event) {
    s32 payload = Field<s32>(event, 8);
#endif
    if (!payload) {
        SetCompanionState(controller, 0x19);
    } else {
#ifdef AWL_HOST
        if (controller->animal->Sick()) {
            SetCompanionAnnoyanceReaction(controller->animal, &controller->action, 2);
        } else {
            CopyCompanionActionPreset(controller->animal, &controller->action, 5);
        }
        SetCompanionState(controller, 0x27);
#else
        CompanionAnimal*& animal = Field<CompanionAnimal*>(controller, 0xD0);
        if (animal->Sick()) {
            SetCompanionAnnoyanceReaction(animal, controller + 0x124, 2);
            SetCompanionState(controller, 0x27);
        } else {
            CopyCompanionActionPreset(animal, controller + 0x124, 5);
            SetCompanionState(controller, 0x27);
        }
#endif
    }
    return 0;
}
}
