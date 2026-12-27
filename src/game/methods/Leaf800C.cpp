#include "game/Field.h"
#ifdef AWL_HOST
#include "game/LivestockRecord.h"
#endif

extern "C" {

void fn_800C190C() {}

void fn_800C1988() {}

void fn_800C19D4() {}

void fn_800C1A64() {}

void fn_800C1ABC() {}

void fn_800C1B4C() {}

void fn_800C1B8C() {}

void fn_800C1C1C() {}

void fn_800C1C68() {}

void fn_800C205C() {}

void fn_800C2174() {}

void fn_800C22B8() {}

void fn_800C2348() {}

void fn_800C23A0() {}

void fn_800C2430() {}

void fn_800C2470() {}

void fn_800C2474() {}

void fn_800C2478() {}

void fn_800C247C() {}

void fn_800C2480() {}

void fn_800C24E4() {}

void fn_800C250C() {}

void fn_800C2584() {}

void fn_800C2588() {}

void fn_800C258C() {}

void fn_800C25D4() {}

void fn_800C25D8() {}

void fn_800C26C4() {}

void fn_800C26C8() {}

void fn_800C26CC() {}

void fn_800C2744() {}

void fn_800C2748() {}

void fn_800C2884() {}

void fn_800C2888() {}

void fn_800C288C() {}

void fn_800C2990() {}

void fn_800C2A18() {}

void fn_800C2AF8() {}

void fn_800C2AFC() {}

void fn_800C2BFC() {}

void fn_800C2C00() {}

void fn_800C2C04() {}

void fn_800C2C08() {}

void fn_800C2CC4() {}

void fn_800C2D4C() {}

void fn_800C2D50() {}

void fn_800C2D54() {}

void fn_800C2D58() {}

void fn_800C2D5C() {}

void fn_800C2DA0() {}

void fn_800C2DA4() {}

void fn_800C2DF0() {}

void fn_800C2DF4() {}

void fn_800C2DF8() {}

void fn_800C2DFC() {}

void fn_800C2EAC() {}

void fn_800C2F70() {}

void fn_800C2F74() {}

void fn_800C2F78() {}

void fn_800C2F7C() {}

void fn_800C2F80() {}

void fn_800C3014() {}

void fn_800C30D8() {}

void fn_800C30DC() {}

void fn_800C30E0() {}

void fn_800C30E4() {}

void fn_800C30E8() {}

void fn_800C32DC() {}

void fn_800C366C() {}

void fn_800C3670() {}

void fn_800C3674() {}

void fn_800C3678() {}

void fn_800C367C() {}

void fn_800C36C0() {}

void fn_800C36C4() {}

s32 IgnoreBusyBirdEvent() { return 3; }

#ifdef AWL_HOST
void MarkLivestockFeedSearchFailed(Livestock* self) { self->field172 = 1; }

s32 GetCowAffection(const Livestock* self) { return self->affection.value; }
#else
void MarkLivestockFeedSearchFailed(void* self) { Field<u8>(self, 0x172) = 1; }

u32 GetCowAffection(const void* self) { return Field<u32>(self, 0x70); }
#endif

void fn_800CE0C0() {}

void fn_800CE124() {}

void fn_800CE170() {}

void fn_800CE1E4() {}

void fn_800CE240() {}

void fn_800CE360() {}

void fn_800CE3D4() {}

void fn_800CE414() {}

void fn_800CE488() {}

void fn_800CE4E4() {}

void fn_800CE56C() {}

void fn_800CE570() {}

void fn_800CE750() {}

void fn_800CE798() {}

void fn_800CE7E0() {}

void fn_800CE82C() {}

void fn_800CE854() {}

void fn_800CE8A0() {}

void fn_800CEA0C() {}

void fn_800CEE6C() {}

void fn_800CF00C() {}

void fn_800CF33C() {}

void fn_800CF340() {}

void fn_800CF344() {}

void fn_800CF348() {}

void fn_800CF34C() {}

void fn_800CF350() {}

void fn_800CF354() {}

void fn_800CF37C() {}

void fn_800CF3A4() {}

#ifdef AWL_HOST
void ResetCowStatusMessageStage(CowController* self) { self->result = 0; }
#else
void ResetCowStatusMessageStage(void* self) { Field<u32>(self, 0x134) = 0; }
#endif

void fn_800CF3B4() {}

void fn_800CF3B8() {}

void fn_800CF3BC() {}

void fn_800CF444() {}

void fn_800CF53C() {}

void fn_800CF58C() {}

void fn_800CF5D8() {}

void fn_800CF5DC() {}

void fn_800CF5E0() {}

void fn_800CF608() {}

void fn_800CF60C() {}

void fn_800CF610() {}

void fn_800CF614() {}

void fn_800CF618() {}

void fn_800CF668() {}

void fn_800CF6B4() {}

void fn_800CF6B8() {}

void fn_800CF6BC() {}

void fn_800CF6C0() {}

void fn_800CF6C4() {}

void fn_800CF75C() {}

void fn_800CF7A8() {}

void fn_800CF7AC() {}

void fn_800CF7B0() {}

void fn_800CF7B4() {}

void fn_800CF7B8() {}

void fn_800CF7FC() {}

void fn_800CF848() {}

void fn_800CF870() {}

void fn_800CF874() {}

void fn_800CF878() {}

void fn_800CF8D8() {}

void fn_800CF8DC() {}

void fn_800CF9FC() {}

void fn_800CFA00() {}

void fn_800CFA04() {}

void fn_800CFA08() {}

void fn_800CFA0C() {}

void fn_800CFA10() {}

void fn_800CFA14() {}

void fn_800CFA18() {}

void fn_800CFA88() {}

void fn_800CFB8C() {}

void fn_800CFB90() {}

void fn_800CFB94() {}

void fn_800CFBBC() {}

void fn_800CFBC0() {}

void fn_800CFBC4() {}

void fn_800CFBC8() {}

void fn_800CFBCC() {}

void fn_800CFC14() {}

void fn_800CFC18() {}

void fn_800CFCE0() {}

void fn_800CFCE4() {}

void fn_800CFCE8() {}

void fn_800CFCEC() {}

void fn_800CFD58() {}

void fn_800CFD5C() {}

void fn_800CFE9C() {}

void fn_800CFEA0() {}

void fn_800CFEA4() {}

void fn_800CFEA8() {}

void fn_800CFEEC() {}

void fn_800CFF38() {}

void fn_800CFF3C() {}

void fn_800CFF40() {}

void fn_800CFF44() {}

void fn_800CFF48() {}

void fn_800CFF70() {}

void fn_800CFF74() {}

} // extern "C"
