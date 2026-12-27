#include "game/Field.h"
#ifdef AWL_HOST
#include "game/CropGraphic.h"
#include "game/RideAnimal.h"
#include "sdk/grass.h"
#endif

extern "C" {

void IgnoreFoliageCropSeason() {}

void IgnoreRootCropSeason() {}

#ifdef AWL_HOST
void SetTreeACondition(CropGraphic* self, s32 value) { self->state = value; }
#else
void SetTreeACondition(void* self, u8 value) { Field<u8>(self, 0x11) = value; }
#endif

void IgnoreTreeAPose() {}

#ifdef AWL_HOST
void SetTreeBCondition(CropGraphic* self, s32 value) { self->state = value; }
#else
void SetTreeBCondition(void* self, u8 value) { Field<u8>(self, 0x11) = value; }
#endif

void IgnoreTreeBPose() {}

void IgnoreInactiveCropStage() {}

void IgnoreInactiveCropCondition() {}

void IgnoreInactiveCropSeason() {}

void IgnoreInactiveCropLayers() {}

void IgnoreInactiveCropFruit() {}

void IgnoreInactiveCropPose() {}

void SkipInactiveCropUpdate() {}

void SkipInactiveCropDraw() {}

void ResetPlotGraphic() {}

void PreparePlotGraphicDraw() {}

void AfterSceneShutdown() {}

void fn_800A44F8() {}

void fn_800A4588() {}

s32 IgnoreGrassEventsWhileGrazed() { return 3; }

s32 IgnoreGrassEventsInClearing() { return 3; }

void InitializeGrassForChapter() {}

void fn_800A53B8() {}

#ifdef AWL_HOST
void ClearGrassDrawList(GrassList* self) { self->count = 0; }

u16 GetGrassGrowth(const GrassRecord* self) { return self->growth; }
#else
void ClearGrassDrawList(void* self) { Field<u32>(self, 4) = 0; }

u16 GetGrassGrowth(const void* self) { return Field<u16>(self, 4); }
#endif

void fn_800A8110() {}

void fn_800A816C() {}

void fn_800A81B8() {}

void fn_800A82CC() {}

void fn_800A8330() {}

void fn_800A8390() {}

void fn_800A83F4() {}

void fn_800A8434() {}

void fn_800A8624() {}

void fn_800A88A4() {}

void fn_800A88CC() {}

void fn_800A8918() {}

void fn_800A8970() {}

void fn_800A89B8() {}

void fn_800A8A00() {}

void fn_800A8A4C() {}

#ifdef AWL_HOST
void ResetHorseDialogueStep(RideAnimal* self) { self->dialogueStep = 0; }
#else
void ResetHorseDialogueStep(void* self) { Field<u32>(self, 0x268) = 0; }
#endif

void fn_800A8A5C() {}

void fn_800A8A60() {}

void fn_800A8A64() {}

void fn_800A8AEC() {}

void fn_800A8BC4() {}

void fn_800A8C10() {}

void fn_800A8C5C() {}

void fn_800A8C60() {}

void fn_800A8C64() {}

void fn_800A8C8C() {}

void fn_800A8C90() {}

void fn_800A8C94() {}

void fn_800A8C98() {}

void fn_800A8C9C() {}

void fn_800A8CE8() {}

void fn_800A8CEC() {}

void fn_800A8D84() {}

void fn_800A8D88() {}

void fn_800A8D8C() {}

void fn_800A8DDC() {}

void fn_800A8E24() {}

void fn_800A8EB0() {}

void fn_800A8EFC() {}

void fn_800A8F4C() {}

void fn_800A8F50() {}

void fn_800A8F54() {}

void fn_800A8F9C() {}

void fn_800A8FE8() {}

void fn_800A8FEC() {}

void fn_800A8FF0() {}

void fn_800A8FF4() {}

void fn_800A8FF8() {}

void fn_800A9040() {}

void fn_800A9044() {}

void fn_800A9158() {}

void fn_800A915C() {}

void fn_800A9160() {}

void fn_800A91BC() {}

void fn_800A91C0() {}

void fn_800A9440() {}

void fn_800A9444() {}

void fn_800A9448() {}

void fn_800A948C() {}

void fn_800A9490() {}

void fn_800A95E0() {}

void fn_800A95E4() {}

void fn_800A95E8() {}

void fn_800A962C() {}

void fn_800A9630() {}

void fn_800A9634() {}

void fn_800A9638() {}

void fn_800A963C() {}

void fn_800A9640() {}

void fn_800A9668() {}

void fn_800A966C() {}

void fn_800A9734() {}

void fn_800A9738() {}

void fn_800A973C() {}

void fn_800A9740() {}

void fn_800A9784() {}

void fn_800A97D0() {}

void fn_800A97D4() {}

void fn_800A97D8() {}

void fn_800A97DC() {}

void fn_800A97E0() {}

void fn_800A9808() {}

void fn_800A9830() {}

void fn_800A994C() {}

#ifdef AWL_HOST
void TickHorseGuideTurnDelay(RideAnimal* self) { ++self->timer; }
#else
void TickHorseGuideTurnDelay(void* self) { ++Field<u32>(self, 0x2A4); }
#endif

void fn_800A9A94() {}

void fn_800A9B80() {}

void fn_800A9CCC() {}

void fn_800AA024() {}

s32 IgnoreHorseStateMessage() { return 3; }

void fn_800AD140() {}

void fn_800AD2E0() {}

void fn_800AD55C() {}

void fn_800AD638() {}

void fn_800AD6BC() {}

void fn_800AD87C() {}

void fn_800AD960() {}

void fn_800AD9C8() {}

void fn_800ADA14() {}

void fn_800ADA9C() {}

void fn_800ADAA0() {}

void fn_800ADB00() {}

void fn_800ADB04() {}

void fn_800ADB08() {}

void fn_800ADB54() {}

void fn_800ADBA0() {}

void fn_800ADC58() {}

void fn_800ADCD0() {}

void fn_800ADD88() {}

void fn_800ADE50() {}

void AfterHorseFeedFallback(void*) {}

} // extern "C"
