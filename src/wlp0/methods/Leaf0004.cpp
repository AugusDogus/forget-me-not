#include "game/Field.h"
#ifdef AWL_HOST
#include "game/RoomObjects.h"
#endif

extern "C" {

#ifdef AWL_HOST
GplResource* GetRoomGplResource(const RoomObject* self) { return self->resource; }
#else
u32 GetRoomGplResource(const void* self) { return Field<u32>(self, 0x8C); }
#endif

s32 TickDefaultMinigameTask() { return 0; }

s32 EndDefaultMinigameTaskUpdate() { return 0; }

void fn_1_23D64() {}

s32 fn_1_23D68() { return 0; }

s32 fn_1_23D70() { return 0; }

s32 fn_1_23D78() { return 0; }

s32 fn_1_23D80() { return 0; }

s32 fn_1_23EEC() { return 0; }

s32 fn_1_23F5C() { return 0; }

s32 fn_1_23F64() { return 0; }

void fn_1_23F6C() {}

s32 fn_1_23F70() { return 0; }

s32 fn_1_23F78() { return 0; }

s32 fn_1_24044() { return 0; }

s32 fn_1_240C8() { return 0; }

s32 fn_1_241E0() { return 0; }

s32 fn_1_241E8() { return 0; }

s32 fn_1_24270() { return 0; }

s32 fn_1_243C8() { return 0; }

s32 fn_1_243D0() { return 0; }

s32 fn_1_24644() { return 0; }

void fn_1_24684() {}

s32 fn_1_24688() { return 0; }

s32 fn_1_24690() { return 0; }

s32 fn_1_2475C() { return 0; }

s32 fn_1_247E8() { return 0; }

s32 fn_1_248D4() { return 0; }

s32 fn_1_248DC() { return 0; }

s32 fn_1_249F0() { return 0; }

s32 fn_1_24A60() { return 0; }

s32 fn_1_24A68() { return 0; }

s32 fn_1_24ADC() { return 0; }

s32 fn_1_24C64() { return 0; }

s32 fn_1_24C6C() { return 0; }

s32 fn_1_24CD8() { return 0; }

s32 fn_1_24D50() { return 0; }

s32 fn_1_24D58() { return 0; }

void fn_1_24D60() {}

s32 fn_1_24E58() { return 0; }

s32 fn_1_24E60() { return 0; }

s32 fn_1_24E68() { return 0; }

s32 fn_1_2517C() { return 0; }

s32 fn_1_25184() { return 0; }

s32 fn_1_2518C() { return 0; }

s32 fn_1_25270() { return 0; }

s32 fn_1_25278() { return 0; }

s32 fn_1_25358() { return 0; }

s32 fn_1_2572C() { return 0; }

s32 fn_1_258C8() { return 0; }

s32 fn_1_258D0() { return 0; }

s32 fn_1_259F8() { return 0; }

void fn_1_25A00() {}

s32 fn_1_25A04() { return 0; }

s32 fn_1_25A0C() { return 0; }

s32 fn_1_25B00() { return 0; }

s32 fn_1_25B7C() { return 0; }

s32 fn_1_25BE8() { return 0; }

s32 fn_1_25BF0() { return 0; }

s32 fn_1_25C40() { return 0; }

s32 fn_1_25CF4() { return 0; }

s32 fn_1_25CFC() { return 0; }

s32 fn_1_25DB4() { return 0; }

s32 fn_1_25E20() { return 0; }

s32 fn_1_25E28() { return 0; }

void fn_1_25E30() {}

s32 fn_1_25E34() { return 0; }

s32 fn_1_25E80() { return 0; }

s32 fn_1_25E88() { return 0; }

s32 fn_1_26108() { return 0; }

s32 fn_1_263C0() { return 0; }

s32 fn_1_263C8() { return 0; }

s32 fn_1_264FC() { return 0; }

void fn_1_26504() {}

s32 fn_1_26508() { return 0; }

s32 fn_1_26510() { return 0; }

s32 fn_1_26690() { return 0; }

s32 fn_1_2672C() { return 0; }

s32 fn_1_2679C() { return 0; }

s32 fn_1_267A4() { return 0; }

void fn_1_267AC() {}

s32 fn_1_267B0() { return 0; }

s32 fn_1_267B8() { return 0; }

s32 fn_1_268AC() { return 0; }

s32 fn_1_26914() { return 0; }

s32 fn_1_2691C() { return 0; }

s32 fn_1_26A6C() { return 0; }

void fn_1_26A74() {}

s32 fn_1_26A78() { return 0; }

s32 fn_1_26A80() { return 0; }

s32 fn_1_26AEC() { return 0; }

s32 fn_1_26B6C() { return 0; }

s32 fn_1_26C48() { return 0; }

s32 fn_1_26C50() { return 0; }

s32 fn_1_26CD0() { return 0; }

s32 fn_1_26DAC() { return 0; }

s32 fn_1_26DB4() { return 0; }

s32 fn_1_26E34() { return 0; }

s32 fn_1_26EFC() { return 0; }

s32 fn_1_26F04() { return 0; }

void fn_1_26F0C() {}

s32 fn_1_26F10() { return 0; }

s32 fn_1_26F18() { return 0; }

s32 fn_1_26FE4() { return 0; }

void fn_1_26FEC() {}

s32 fn_1_27108() { return 0; }

s32 fn_1_27110() { return 0; }

s32 fn_1_27118() { return 0; }

s32 fn_1_2713C() { return 0; }

s32 fn_1_27144() { return 0; }

s32 fn_1_2714C() { return 0; }

s32 fn_1_27154() { return 0; }

s32 fn_1_271D8() { return 0; }

s32 fn_1_271E0() { return 0; }

s32 fn_1_271E8() { return 0; }

s32 fn_1_271F0() { return 0; }

s32 fn_1_27274() { return 0; }

s32 fn_1_27358() { return 0; }

s32 fn_1_27360() { return 0; }

void fn_1_27368() {}

s32 fn_1_2736C() { return 0; }

s32 fn_1_27374() { return 0; }

s32 fn_1_27450() { return 0; }

s32 fn_1_274C8() { return 0; }

s32 fn_1_274D0() { return 0; }

s32 fn_1_274D8() { return 0; }

s32 fn_1_274E0() { return 0; }

s32 fn_1_27530() { return 0; }

s32 fn_1_275A0() { return 0; }

s32 fn_1_275A8() { return 0; }

void fn_1_275B0() {}

s32 fn_1_275B4() { return 0; }

s32 fn_1_275BC() { return 0; }

s32 fn_1_27688() { return 0; }

s32 fn_1_276C4() { return 0; }

s32 fn_1_276CC() { return 0; }

s32 fn_1_27768() { return 0; }

s32 fn_1_277A4() { return 0; }

s32 fn_1_277AC() { return 0; }

s32 fn_1_278E4() { return 0; }

void ResetMiniTargetPulse(void* self) { Field<u32>(self, 0x108) = 0; }

s32 fn_1_278F8() { return 0; }

s32 fn_1_27900() { return 0; }

s32 fn_1_27B98() { return 0; }

void fn_1_27BA0() {}

s32 fn_1_27BA4() { return 0; }

s32 fn_1_27E68() { return 0; }

s32 fn_1_27E70() { return 0; }

s32 fn_1_27FE0() { return 0; }

s32 fn_1_27FE8() { return 0; }

s32 fn_1_27FF0() { return 0; }

} // extern "C"
