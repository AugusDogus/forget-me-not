#include "game/Field.h"
#include "game/Virtual.h"

struct AnimalEvent;
struct CompanionAnimal : VirtualPrefix<0x20> {
    virtual u8 Sick() const = 0;
};

extern "C" {
void SetCompanionState(void*, s32);
void SetCompanionAnnoyanceReaction(CompanionAnimal*, void*, s32);
void CopyCompanionActionPreset(const CompanionAnimal*, void*, s32);

s32 HandleGoatMilkingRequest(u8* controller, const AnimalEvent* event) {
    s32 payload = Field<s32>(event, 8);
    if (!payload) {
        SetCompanionState(controller, 0x19);
    } else {
        CompanionAnimal*& animal = Field<CompanionAnimal*>(controller, 0xD0);
        if (animal->Sick()) {
            SetCompanionAnnoyanceReaction(animal, controller + 0x124, 2);
            SetCompanionState(controller, 0x27);
        } else {
            CopyCompanionActionPreset(animal, controller + 0x124, 5);
            SetCompanionState(controller, 0x27);
        }
    }
    return 0;
}
}
