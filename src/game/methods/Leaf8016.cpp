#include "game/Field.h"
#ifdef AWL_HOST
#include "sdk/farm_work.h"
#endif

extern "C" {

#ifdef AWL_HOST
void SetActorPathCollider(void* self, void* value) { Field<void*>(self, 0x40) = value; }
#else
void SetActorPathCollider(void* self, u32 value) { Field<u32>(self, 0x40) = value; }
#endif

s32 fn_80160D68() { return 0; }

s32 fn_80160DF8() { return 0; }

s32 fn_80160E48() { return 0; }

s32 fn_80160ED8() { return 0; }

s32 fn_80160F28() { return 0; }

s32 fn_80160FB8() { return 0; }

s32 fn_80161008() { return 0; }

s32 fn_80161098() { return 0; }

s32 fn_801610E8() { return 0; }

s32 fn_80161178() { return 0; }

s32 fn_801611C8() { return 0; }

s32 fn_80161258() { return 0; }

s32 fn_801612B4() { return 0; }

s32 fn_80161344() { return 0; }

s32 fn_801613A0() { return 0; }

s32 fn_80161430() { return 0; }

s32 fn_80161480() { return 0; }

s32 fn_80161520() { return 0; }

s32 fn_80161570() { return 0; }

s32 fn_80161610() { return 0; }

s32 fn_80161660() { return 0; }

s32 fn_801616F0() { return 0; }

s32 fn_80161740() { return 0; }

s32 fn_80161878() { return 0; }

s32 fn_80161B5C() { return 0; }

s32 fn_80161F24() { return 0; }

s32 fn_801620F0() { return 0; }

s32 fn_8016215C() { return 0; }

s32 fn_801621EC() { return 0; }

s32 fn_801621F4() { return 0; }

s32 fn_801621FC() { return 0; }

s32 fn_801625B4() { return 0; }

s32 fn_80162658() { return 0; }

s32 fn_80162660() { return 0; }

s32 fn_80162790() { return 0; }

s32 fn_80162798() { return 0; }

s32 fn_80162828() { return 0; }

s32 fn_80162910() { return 0; }

s32 fn_801629B8() { return 0; }

s32 fn_80162A08() { return 0; }

s32 fn_80162AB8() { return 0; }

s32 fn_80162AC0() { return 0; }

s32 fn_80162AC8() { return 0; }

s32 fn_80162AF8() { return 0; }

s32 fn_80162B00() { return 0; }

s32 fn_80162B08() { return 0; }

s32 fn_80162BC8() { return 0; }

s32 fn_80162C00() { return 0; }

s32 fn_80162C90() { return 0; }

s32 fn_80162D20() { return 0; }

s32 fn_80162E40() { return 0; }

s32 fn_80162EAC() { return 0; }

s32 fn_80162F9C() { return 0; }

s32 fn_80162FA4() { return 0; }

s32 fn_80162FAC() { return 0; }

s32 fn_80163044() { return 0; }

s32 fn_8016304C() { return 0; }

void fn_8016312C() {}

s32 fn_80163130() { return 0; }

s32 fn_80163138() { return 0; }

s32 fn_80163140() { return 0; }

s32 fn_801633F4() { return 0; }

s32 fn_801636EC() { return 0; }

s32 fn_801639D8() { return 0; }

s32 fn_801639E0() { return 0; }

s32 fn_80163A70() { return 0; }

s32 fn_80163AC0() { return 0; }

s32 IgnoreCatMotionRequest() { return 3; }

void fn_80168A20() {}

s32 fn_80168ABC() { return 0; }

s32 fn_80168AC4() { return 0; }

s32 fn_80168B50() { return 0; }

s32 fn_80168BA8() { return 0; }

s32 fn_80168C34() { return 0; }

s32 fn_80168C8C() { return 0; }

s32 fn_80168D18() { return 0; }

s32 fn_80168D70() { return 0; }

s32 fn_80168DFC() { return 0; }

s32 fn_80168E54() { return 0; }

s32 fn_801691F0() { return 0; }

s32 fn_80169290() { return 0; }

s32 fn_80169384() { return 0; }

s32 fn_80169410() { return 0; }

s32 fn_80169468() { return 0; }

s32 fn_801694F4() { return 0; }

s32 fn_8016954C() { return 0; }

s32 fn_801695D8() { return 0; }

s32 fn_80169630() { return 0; }

s32 fn_80169770() { return 0; }

s32 fn_801698B8() { return 0; }

s32 fn_80169A00() { return 0; }

s32 fn_80169A8C() { return 0; }

s32 fn_80169AE4() { return 0; }

s32 fn_80169B70() { return 0; }

s32 fn_80169BC8() { return 0; }

s32 fn_80169C54() { return 0; }

s32 fn_80169CAC() { return 0; }

s32 fn_80169D38() { return 0; }

s32 fn_80169D90() { return 0; }

s32 fn_80169E1C() { return 0; }

s32 fn_80169E74() { return 0; }

s32 fn_80169F18() { return 0; }

s32 fn_80169F68() { return 0; }

s32 fn_8016A00C() { return 0; }

s32 fn_8016A014() { return 0; }

s32 fn_8016A01C() { return 0; }

s32 fn_8016A0A8() { return 0; }

s32 fn_8016A100() { return 0; }

s32 fn_8016A3E4() { return 0; }

s32 fn_8016A4B4() { return 0; }

s32 fn_8016A57C() { return 0; }

s32 fn_8016A800() { return 0; }

s32 fn_8016A95C() { return 0; }

s32 fn_8016A9B4() { return 0; }

s32 fn_8016AA40() { return 0; }

s32 fn_8016AA98() { return 0; }

s32 fn_8016AB24() { return 0; }

s32 fn_8016AB7C() { return 0; }

s32 fn_8016ABE4() { return 0; }

s32 fn_8016ABEC() { return 0; }

s32 fn_8016ABF4() { return 0; }

s32 fn_8016ACB0() { return 0; }

s32 fn_8016ACE8() { return 0; }

s32 fn_8016AD74() { return 0; }

s32 fn_8016AE00() { return 0; }

s32 fn_8016AF18() { return 0; }

s32 fn_8016AF88() { return 0; }

s32 fn_8016B078() { return 0; }

s32 fn_8016B080() { return 0; }

s32 fn_8016B088() { return 0; }

s32 fn_8016B114() { return 0; }

s32 fn_8016B11C() { return 0; }

s32 fn_8016B3EC() { return 0; }

s32 fn_8016B600() { return 0; }

s32 fn_8016B82C() { return 0; }

s32 fn_8016B9B4() { return 0; }

s32 fn_8016BA14() { return 0; }

s32 fn_8016BC20() { return 0; }

void fn_8016BC28() {}

s32 fn_8016BC2C() { return 0; }

s32 fn_8016BC34() { return 0; }

s32 fn_8016BC3C() { return 0; }

s32 fn_8016BEEC() { return 0; }

s32 fn_8016C1F0() { return 0; }

s32 fn_8016C4D8() { return 0; }

s32 fn_8016C4E0() { return 0; }

s32 IgnoreDogMotionEvent() { return 3; }

#ifdef AWL_HOST
void BindFarmWorkSlot(FarmWorkSlot* self, FarmWorkPool* owner, u8* storage) {
    self->owner = owner;
    self->storage = storage;
}

void* GetFarmWorkModelStorage(const FarmWorkSlot* self, int) { return self->storage; }
#else
void BindFarmWorkSlot(void* self, u32 first, u32 second) {
    Field<u32>(self, 4) = first;
    Field<u32>(self, 8) = second;
}

u32 GetFarmWorkModelStorage(const void* self) { return Field<u32>(self, 8); }
#endif

s32 BeginInteractionTaskUpdate() { return 0; }

void GetInteractionTaskTargetId(void*, void* out) {
    Field<u32>(out, 0) = 0x32;
    Field<u32>(out, 4) = 0x31;
}

} // extern "C"
