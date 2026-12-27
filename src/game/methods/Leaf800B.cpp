#include "game/Field.h"
#ifdef AWL_HOST
#include "game/BirdRecord.h"
#endif

struct AnimalType;

extern "C" {

s32 ShouldResumeHorseMovement() { return 0; }

s32 GetHorseControlPercent() { return 0x64; }

#ifdef AWL_HOST
void MarkGoatMilked(CompanionData* self) { self->milked = 1; }
#else
void MarkGoatMilked(void* self) { Field<u8>(self, 0xC3) = 1; }
#endif

void AfterCompanionFeedFallback(AnimalType*) {}

#ifdef AWL_HOST
void MarkSheepWoolReady(CompanionData* self) { self->woolReady = 1; }

u8 IsSheepWoolReady(const CompanionData* self) { return self->woolReady; }

u32 GetSheepGoatAffection(const CompanionData* self) { return self->affection.value; }
#else
void MarkSheepWoolReady(void* self) { Field<u8>(self, 0x160) = 1; }

u8 IsSheepWoolReady(const void* self) { return Field<u8>(self, 0x160); }

u32 GetSheepGoatAffection(const void* self) { return Field<u32>(self, 0x6C); }
#endif

void fn_800B8488() {}

void fn_800B84EC() {}

void fn_800B8538() {}

void fn_800B85AC() {}

void fn_800B8658() {}

void fn_800B86CC() {}

void fn_800B87B8() {}

void fn_800B88E0() {}

void fn_800B8954() {}

void fn_800B8994() {}

void fn_800B8BA8() {}

void fn_800B8C24() {}

void fn_800B8C6C() {}

void fn_800B8CB4() {}

void fn_800B8D14() {}

void fn_800B9004() {}

void fn_800B9050() {}

void fn_800B9054() {}

void fn_800B9058() {}

void fn_800B905C() {}

void fn_800B9060() {}

void fn_800B9088() {}

void fn_800B90D4() {}

#ifdef AWL_HOST
void ResetCompanionDialoguePhase(CompanionController* self) { self->dialogueStep = 0; }
#else
void ResetCompanionDialoguePhase(void* self) { Field<u32>(self, 0x134) = 0; }
#endif

void fn_800B90E4() {}

void fn_800B90E8() {}

void fn_800B90EC() {}

void fn_800B9174() {}

void fn_800B924C() {}

void fn_800B9298() {}

void fn_800B92E4() {}

void fn_800B92E8() {}

void fn_800B92EC() {}

void fn_800B9314() {}

void fn_800B9318() {}

void fn_800B931C() {}

void fn_800B9320() {}

void fn_800B9324() {}

void fn_800B9370() {}

void fn_800B93BC() {}

void fn_800B93C0() {}

void fn_800B93C4() {}

void fn_800B93C8() {}

void fn_800B93CC() {}

void fn_800B948C() {}

void fn_800B94D8() {}

void fn_800B94DC() {}

void fn_800B94E0() {}

void fn_800B94E4() {}

void fn_800B94E8() {}

void fn_800B952C() {}

void fn_800B9578() {}

void fn_800B957C() {}

void fn_800B9580() {}

void fn_800B9584() {}

void fn_800B9588() {}

void fn_800B95E8() {}

void fn_800B95EC() {}

void fn_800B96D0() {}

void fn_800B96D4() {}

void fn_800B96D8() {}

void fn_800B96DC() {}

void fn_800B96E0() {}

void fn_800B96E4() {}

void fn_800B96E8() {}

void fn_800B96EC() {}

void fn_800B96F0() {}

void fn_800B96F4() {}

void fn_800B97A4() {}

void fn_800B97A8() {}

void fn_800B97AC() {}

void fn_800B97B0() {}

void fn_800B97B4() {}

void fn_800B97B8() {}

void fn_800B97BC() {}

void fn_800B97C0() {}

void fn_800B97C4() {}

void fn_800B980C() {}

void fn_800B9810() {}

void fn_800B9954() {}

void fn_800B9958() {}

void fn_800B995C() {}

void fn_800B9960() {}

void fn_800B9964() {}

void fn_800B9968() {}

void fn_800B9ACC() {}

void fn_800B9AD0() {}

void fn_800B9AD4() {}

void fn_800B9B1C() {}

void fn_800B9B68() {}

void fn_800B9B6C() {}

void fn_800B9B70() {}

void fn_800B9B74() {}

void fn_800B9B78() {}

void fn_800B9C5C() {}

void fn_800B9C84() {}

void fn_800B9C88() {}

void fn_800B9C8C() {}

void fn_800B9C90() {}

void fn_800B9C94() {}

void fn_800B9CBC() {}

void fn_800B9CC0() {}

void fn_800B9DAC() {}

void fn_800B9DF8() {}

void fn_800B9EE4() {}

#ifdef AWL_HOST
void CountCompanionGuideDelay(CompanionController* self) { ++self->timer; }
#else
void CountCompanionGuideDelay(void* self) { ++Field<u32>(self, 0x170); }
#endif

void fn_800BA03C() {}

void fn_800BA138() {}

void fn_800BA284() {}

void fn_800BA5DC() {}

s32 IgnoreCompanionActionEvents() { return 3; }

} // extern "C"
