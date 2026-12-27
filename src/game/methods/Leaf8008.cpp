#include "game/Field.h"

extern "C" {

extern u8 lbl_802F326C[];

void IgnoreEventPlayerMotion() {}

void IgnoreEventCowMotion() {}

void IgnoreEventSheepMotion() {}

void IgnoreEventBirdMotion() {}

bool IsEventActorInInitState(const void* self) { return Field<u32>(self, 0x214) == 0; }

f32 GetEventActorYaw(const void* self) { return Field<f32>(self, 0x1F8); }

void SetEventActorAttachment(void* self, u32 first, u32 second) {
    Field<u32>(self, 0xE0) = first;
    Field<u32>(self, 0xE8) = second;
}

s32 RejectEventActorMessage() { return 3; }

void EnterEventActorInit() {}

s32 BeginEventActorInit() { return 0; }

s32 TickEventActorInit() { return 0; }

s32 EndEventActorInit() { return 0; }

s32 TickEventActorIdle() { return 0; }

s32 EndEventActorIdleUpdate() { return 0; }

s32 EndEventActorPathUpdate() { return 0; }

s32 EndEventActorTurnUpdate() { return 0; }

void EnterEventActorClip(void* self) { Field<u8>(Field<void*>(self, 0xD4), 0x15C) = 1; }

s32 EndEventActorClipUpdate() { return 0; }

s32 GetDefaultEventActorGroup() { return 6; }

s32 GetDefaultEventActorKind() { return 0x1D; }

u32 GetEventBirdGroup(const void* self) { return Field<u32>(self, 0x218); }

u32 GetEventLivestockKind(const void* self) { return Field<u32>(self, 0x218); }

u8* GetOperationGuideGraphics() { return lbl_802F326C; }

s32 SkipCommandSlotDraw() { return 0; }

s32 SkipCommandSlotTick() { return 0; }

s32 SkipCommandSlotEndUpdate() { return 0; }

bool IsShortcutMenuClosed(const void* self) { return Field<u8>(self, 0xECC) == 0; }

u8* GetMenuIconTextPass(u8* self) { return self + 0x218; }

u8* GetMenuIconMarkerPass(u8* self) { return self + 0x1FC; }

u8* GetMenuIconFrontPass(u8* self) { return self + 0x234; }

u8* GetMenuLabelTextPass(u8* self) { return self + 0x7C; }

u8* GetIconElementMarkerPass(u8* self) { return self + 0x174; }

u8* GetConsoleItemMarkerPass(u8* self) { return self + 0x138; }

void SetMenuIconDepth(void* self, f32 value) { Field<f32>(self, 0x1B8) = value; }

void fn_80085C5C() {}

void fn_80085C60() {}

void fn_80085C64() {}

void fn_80085C68() {}

void fn_80085C6C() {}

void fn_80085C70() {}

void fn_80085C74() {}

void fn_80085D14() {}

void ResetLivestockGuideCounters(void* self) {
    Field<u32>(self, 0x20) = 0;
    Field<u32>(self, 0x1C) = 0;
}

s32 CheckDefaultAnimalPosition() { return 1; }

s32 SkipWaterSourceDraw() { return 0; }

void fn_80089460() {}

s32 fn_80089464() { return 0; }

s32 fn_8008946C() { return 0; }

s32 fn_80089474() { return 0; }

void fn_8008947C() {}

s32 fn_80089480() { return 0; }

s32 fn_80089488() { return 0; }

s32 fn_80089490() { return 0; }

s32 fn_800894D8() { return 0; }

s32 fn_8008953C() { return 0; }

void fn_80089544() {}

s32 fn_80089548() { return 0; }

s32 fn_80089550() { return 0; }

void fn_80089630() {}

s32 fn_80089634() { return 0; }

s32 fn_8008963C() { return 0; }

s32 fn_80089644() { return 0; }

s32 RejectWaterSourceEvent() { return 3; }

s32 SkipPetFoodDraw() { return 0; }

s32 fn_8008A00C() { return 0; }

s32 fn_8008A014() { return 0; }

s32 fn_8008A01C() { return 0; }

void fn_8008A024() {}

s32 fn_8008A028() { return 0; }

s32 fn_8008A030() { return 0; }

s32 fn_8008A038() { return 0; }

s32 fn_8008A094() { return 0; }

s32 fn_8008A0F8() { return 0; }

void fn_8008A100() {}

s32 fn_8008A104() { return 0; }

s32 fn_8008A10C() { return 0; }

s32 fn_8008A200() { return 0; }

s32 fn_8008A208() { return 0; }

s32 fn_8008A210() { return 0; }

s32 fn_8008A22C() { return 0; }

s32 fn_8008A234() { return 0; }

s32 fn_8008A23C() { return 0; }

s32 fn_8008A244() { return 3; }

s32 SkipCalfFeedDraw() { return 0; }

void fn_8008ACBC() {}

s32 fn_8008ACC0() { return 0; }

s32 fn_8008ACC8() { return 0; }

s32 fn_8008ACD0() { return 0; }

void fn_8008ACD8() {}

s32 fn_8008ACDC() { return 0; }

s32 fn_8008ACE4() { return 0; }

s32 fn_8008ACEC() { return 0; }

s32 fn_8008ADB4() { return 0; }

s32 fn_8008AE18() { return 0; }

void fn_8008AE20() {}

s32 fn_8008AE24() { return 0; }

s32 fn_8008AE2C() { return 0; }

s32 fn_8008AF20() { return 0; }

s32 fn_8008AF28() { return 0; }

s32 fn_8008AF30() { return 0; }

s32 fn_8008AF38() { return 3; }

void GetLivestockTransferTarget(void*, void* out) {
    Field<u32>(out, 0) = 0x32;
    Field<u32>(out, 4) = 0x31;
}

void fn_8008B874() {}

s32 fn_8008B878() { return 0; }

s32 fn_8008B880() { return 0; }

s32 fn_8008B888() { return 0; }

s32 fn_8008B91C() { return 0; }

s32 fn_8008B9B8() { return 0; }

s32 fn_8008BA6C() { return 0; }

s32 fn_8008BADC() { return 0; }

s32 fn_8008BB28() { return 0; }

s32 fn_8008BB98() { return 0; }

s32 fn_8008BDD4() { return 0; }

s32 fn_8008BE44() { return 0; }

void fn_8008BE4C() {}

s32 fn_8008BE50() { return 0; }

s32 fn_8008BE58() { return 0; }

s32 RejectLivestockTransferEvent() { return 3; }

s32 SkipDoorActorDraw() { return 0; }

void fn_8008CC98() {}

s32 fn_8008CC9C() { return 0; }

s32 fn_8008CCA4() { return 0; }

s32 fn_8008CCAC() { return 0; }

s32 fn_8008CCF0() { return 0; }

s32 fn_8008CCF8() { return 0; }

s32 fn_8008CD00() { return 0; }

s32 fn_8008CD74() { return 0; }

s32 fn_8008CD7C() { return 0; }

void fn_8008CE6C() {}

s32 fn_8008CE70() { return 0; }

s32 fn_8008CE78() { return 0; }

s32 fn_8008CE80() { return 0; }

s32 fn_8008CF20() { return 0; }

s32 fn_8008D004() { return 0; }

void fn_8008D00C() {}

s32 fn_8008D010() { return 0; }

s32 fn_8008D204() { return 0; }

s32 IgnoreBusyDoorEvent() { return 3; }

s32 GetSoilFertilizerLoss() { return 0xF; }

s32 IgnoreFarmAction() { return 3; }

void AdvanceFarmActionPhase(void* self) { Field<u8>(self, 0x76) = 2; }

void ClearFarmAction(void* self) {
    Field<u8>(self, 0x77) = 0;
    Field<u8>(self, 0x76) = 0;
}

} // extern "C"
