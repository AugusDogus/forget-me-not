#include "game/Field.h"
#ifdef AWL_HOST
#include "game/LivestockRecord.h"
#endif

struct ParticlePool;
struct ObjectDrop;

extern "C" {
extern ParticlePool dropPool;
extern u32 dropDisplayListSize;

void fn_800D003C() {}

void fn_800D0040() {}

void fn_800D0044() {}

void fn_800D0048() {}

void fn_800D0070() {}

void fn_800D00BC() {}

void fn_800D01A8() {}

#ifdef AWL_HOST
void TickCowGuideTurnDelay(CowController* self) { ++self->timer; }
#else
void TickCowGuideTurnDelay(void* self) { ++Field<u32>(self, 0x15C); }
#endif

void fn_800D0308() {}

void fn_800D0404() {}

void fn_800D04F4() {}

s32 IgnoreBusyCowEvent() { return 3; }

void UnlockReportResult(void* self) { Field<u8>(self, 0x132) = 0; }

ParticlePool* GetDropParticlePool(ObjectDrop*) { return &dropPool; }

u32 GetDropDisplayListSize(void*) { return dropDisplayListSize; }

} // extern "C"
