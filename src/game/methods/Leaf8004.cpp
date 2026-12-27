#include "game/PlayerFields.h"
#ifdef AWL_HOST
#include "game/FrameEvents.h"
#endif

extern "C" {

#ifndef AWL_HOST
extern void* gClock;
#endif

void fn_8004496C() {}

void fn_800449B8() {}

void fn_800449BC() {}

void fn_800449C0() {}

void fn_800449C4() {}

void fn_800449C8() {}

void fn_80044BA0() {}

void fn_80044BA4() {}

void fn_80044BA8() {}

void fn_80044BAC() {}

void fn_80044BB0() {}

void fn_80044BEC() {}

void fn_80044C38() {}

void fn_80044E78() {}

void fn_800454E0() {}

void fn_80045A38() {}

void TickPlayerDoorOpening(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_80045A9C() {}

void fn_80045B58() {}

void fn_80045B5C() {}

void fn_80045B60() {}

void fn_80045B64() {}

void fn_80045BA8() {}

void fn_80045BAC() {}

void fn_80045C5C() {}

void fn_80045E74() {}

void fn_80045EC8() {}

void fn_80045FF8() {}

void fn_80045FFC() {}

void fn_800461F8() {}

void fn_800461FC() {}

void fn_80046200() {}

void fn_80046204() {}

void fn_80046208() {}

void fn_8004624C() {}

void fn_80046270() {}

void fn_80046274() {}

void fn_80046278() {}

void fn_8004627C() {}

void fn_80046280() {}

void fn_800462F4() {}

void fn_800463DC() {}

void fn_800464B8() {}

void fn_800464BC() {}

void fn_80046504() {}

void fn_80046560() {}

void fn_800465B4() {}

void TickWelcomushEffect(void* self) { ++PLAYER_FIELD(self, timer, u32, 0x1368); }

void fn_80046630() {}

void fn_8004667C() {}

void fn_80046740() {}

void fn_80046934() {}

void fn_80046A34() {}

void fn_80046A38() {}

void fn_80046A3C() {}

void fn_80046D84() {}

void fn_80046DAC() {}

void fn_80046DE0() {}

void fn_80046E08() {}

#ifdef AWL_HOST
void PauseClockForPlayerCooking() { gClock->running = false; }
#else
void PauseClockForPlayerCooking() { Field<u8>(gClock, 8) = 0; }
#endif

void fn_80046ECC() {}

void fn_800470CC() {}

#ifdef AWL_HOST
void PauseClockUntilPlayerEvent() { gClock->running = false; }
#else
void PauseClockUntilPlayerEvent() { Field<u8>(gClock, 8) = 0; }
#endif

void fn_800470E0() {}

void fn_800470E4() {}

void fn_800470E8() {}

void fn_800471F4() {}

void fn_800478F0() {}

void fn_80047AEC() {}

void fn_80047B44() {}

void fn_80047B88() {}

void fn_80047CC4() {}

void fn_80047CC8() {}

void fn_80047D38() {}

void fn_80047D90() {}

void fn_80047DD0() {}

void fn_80047DD4() {}

void fn_80047DD8() {}

void fn_80047E40() {}

void fn_80047EE0() {}

void fn_80047EE4() {}

void fn_80047F48() {}

void fn_80047F4C() {}

void fn_80047F50() {}

void fn_80047F54() {}

void fn_80047F94() {}

void fn_80047F98() {}

void fn_8004806C() {}

void fn_800480C8() {}

void fn_8004811C() {}

void fn_80048178() {}

void fn_8004817C() {}

void fn_80048180() {}

void fn_800481DC() {}

void fn_80048228() {}

void fn_80048274() {}

void fn_800482C4() {}

void fn_80048410() {}

void fn_8004846C() {}

void fn_800485EC() {}

void fn_80048708() {}

void fn_80048764() {}

void fn_80048768() {}

void fn_8004876C() {}

void fn_80049B28() {}

void fn_80049BB0() {}

void fn_80049C44() {}

void fn_80049C8C() {}

void fn_80049D04() {}

void fn_80049D60() {}

void fn_8004A4BC() {}

void fn_8004A4C0() {}

void fn_8004A584() {}

void fn_8004A588() {}

void fn_8004A58C() {}

void fn_8004A590() {}

void fn_8004A694() {}

void fn_8004A698() {}

void fn_8004A69C() {}

void fn_8004A6A0() {}

void fn_8004A6E4() {}

void fn_8004A6E8() {}

void fn_8004A7AC() {}

void fn_8004A7B0() {}

void fn_8004A7B4() {}

void fn_8004A7B8() {}

void fn_8004A7FC() {}

void fn_8004A95C() {}

void fn_8004A9B0() {}

void fn_8004A9B4() {}

void fn_8004A9B8() {}

void fn_8004ABD4() {}

void fn_8004AC9C() {}

void fn_8004ACA0() {}

void fn_8004ACA4() {}

void fn_8004AD54() {}

void fn_8004AD58() {}

void fn_8004AD5C() {}

void fn_8004AD60() {}

void fn_8004B03C() {}

void fn_8004B040() {}

void fn_8004B044() {}

void fn_8004B06C() {}

void fn_8004B070() {}

void fn_8004B074() {}

void fn_8004B0C0() {}

void fn_8004B1B8() {}

void ClearPlayerStaminaWarnings(void* self) {
#ifdef AWL_HOST
    PlayerStatus* status = static_cast<PlayerStatus*>(self);
    status->staminaWarning20 = 0;
    status->staminaWarning40 = 0;
#else
    Field<u8>(self, 0x158) = 0;
    Field<u8>(self, 0x159) = 0;
#endif
}

void ConstructShortGauge() {}

s32 GetMountedCommandTarget() { return 0x2A; }

} // extern "C"
