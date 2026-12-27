#include "game/PlayerFields.h"

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#endif

extern "C" {

#ifndef AWL_HOST
extern void* gClock;
#endif

void TickPlayerItemUseTimer(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_8003312C() {}

void fn_800333F8() {}

void fn_800333FC() {}

void TickPlayerItemPickupTimer(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_800335A4() {}

void fn_800336BC() {}

void fn_80033708() {}

void TickPlayerItemHandoffTimer(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_800337C0() {}

void TickPlayerTreeShakeTimer(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_800339F4() {}

void fn_80033AB0() {}

void fn_80033AB4() {}

void fn_80033AB8() {}

void fn_80033ABC() {}

void ResetPlayerTreeShakeRetryTimer(void* self) { PLAYER_FIELD(self, timer, u32, 0x1368) = 0; }

void TickPlayerTreeShakeRetryTimer(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_80033ADC() {}

void fn_8003400C() {}

void fn_800340B0() {}

void fn_80034230() {}

void ResetPlayerShortcutHoldTimer(void* self) { PLAYER_FIELD(self, timer, u32, 0x1368) = 0; }

void TickPlayerShortcutHoldTimer(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_80034314() {}

void fn_80034364() {}

void fn_800343E8() {}

void fn_80034444() {}

void fn_800344A0() {}

void fn_800344EC() {}

void fn_80034544() {}

void fn_80034590() {}

void fn_80034600() {}

void fn_8003464C() {}

void fn_8003468C() {}

void fn_8003479C() {}

void fn_800348CC() {}

void fn_80034924() {}

void fn_80034964() {}

void fn_80034CA8() {}

void fn_80034D54() {}

void fn_80034E50() {}

void fn_80034F40() {}

void fn_80035090() {}

void fn_800350DC() {}

void fn_800350E0() {}

void fn_80035498() {}

void fn_80035574() {}

void fn_800356D4() {}

#ifdef AWL_HOST
void PauseClockForPlayerEvent() { gClock->running = false; }
#else
void PauseClockForPlayerEvent() { Field<u8>(gClock, 8) = 0; }
#endif

void fn_80035910() {}

void TickPlayerTargetCheck(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_80035CEC() {}

void fn_80035DA8() {}

void fn_80035DAC() {}

void fn_80035DB0() {}

void fn_80035DB4() {}

void TickPlayerOffer(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_80035E2C() {}

void fn_80035EE8() {}

void fn_80035EEC() {}

void fn_80035EF0() {}

void fn_80035EF4() {}

void TickPlayerActorPickup(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_80035F88() {}

#ifdef AWL_HOST
void PauseClockForPickupReply() { gClock->running = false; }
#else
void PauseClockForPickupReply() { Field<u8>(gClock, 8) = 0; }
#endif

void fn_80036110() {}

void fn_80036114() {}

void fn_80036118() {}

void TickPlayerPutDown(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_8003617C() {}

void fn_8003628C() {}

void fn_80036290() {}

void fn_80036294() {}

void TickPlayerPetting(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_80036440() {}

void TickPlayerAnimalWash(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_8003658C() {}

void fn_80036660() {}

void fn_80036664() {}

void fn_80036668() {}

void fn_8003666C() {}

void fn_800366B0() {}

void fn_800366B4() {}

void fn_800367B8() {}

void fn_800367BC() {}

void fn_800367C0() {}

void fn_80036824() {}

void fn_80036828() {}

void fn_8003682C() {}

void fn_8003688C() {}

void fn_80036890() {}

void fn_80036984() {}

void fn_80036988() {}

void fn_8003698C() {}

void CountPlayerTalkFrames(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_80036A04() {}

#ifdef AWL_HOST
void PauseClockForPlayerTalk() { gClock->running = false; }
#else
void PauseClockForPlayerTalk() { Field<u8>(gClock, 8) = 0; }
#endif

void fn_80036AD0() {}

void fn_80036AD4() {}

void fn_80036AD8() {}

void fn_80036B98() {}

void fn_80036B9C() {}

void fn_80036C60() {}

void fn_80036C64() {}

void fn_80036C68() {}

void fn_80036C6C() {}

void fn_80036CC0() {}

void fn_80036CC4() {}

void fn_80036F38() {}

void fn_80036F3C() {}

void fn_80037000() {}

void fn_80037004() {}

void fn_80037008() {}

void fn_8003700C() {}

void CountLivestockGuideContactFrames(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_8003709C() {}

void ResetLivestockGuideTracking(void* self) {
    PLAYER_FIELD(self, timer, u32, 0x1368) = 0;
    PLAYER_FIELD(self, guidePrevious, u32, 0x14B0) = 0;
}

void fn_80037560() {}

void CountPlayerTossFrames(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_800378E4() {}

void ResetPlayerItemFlightTimer(void* self) { PLAYER_FIELD(self, timer, u32, 0x1368) = 0; }

void fn_80037968() {}

void fn_80037A44() {}

void fn_80037A48() {}

void fn_80037A9C() {}

#ifdef AWL_HOST
void PauseClockForRecordChange() { gClock->running = false; }
#else
void PauseClockForRecordChange() { Field<u8>(gClock, 8) = 0; }
#endif

void fn_80037BD0() {}

void fn_80037BD4() {}

void fn_80037C84() {}

void fn_80037C88() {}

void fn_80037C8C() {}

void fn_80037C90() {}

void fn_80037CD4() {}

void fn_80037CD8() {}

void fn_80037E2C() {}

void fn_80037E30() {}

#ifdef AWL_HOST
void PauseClockForPlayerBoxPickup() { gClock->running = false; }
#else
void PauseClockForPlayerBoxPickup() { Field<u8>(gClock, 8) = 0; }
#endif

void fn_80037FDC() {}

void fn_80037FE0() {}

void fn_800380A4() {}

void fn_800380A8() {}

void fn_800380AC() {}

void fn_800380B0() {}

void fn_800380F4() {}

void fn_800380F8() {}

void fn_8003820C() {}

void fn_80038210() {}

void fn_80038348() {}

void fn_8003839C() {}

s32 IgnorePlayerStateEvent() { return 3; }

} // extern "C"
