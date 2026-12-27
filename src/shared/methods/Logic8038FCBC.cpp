#include "game/Field.h"

extern "C" {
void __dl__FPv(void*);
void DetachRoomEntry(void*);
void DestroyMiniActor(void*, s32);
extern u8 lbl_1_data_127C[];
extern u8 lbl_1_data_1290[];
extern u8 lbl_1_data_4D94[];
extern u8 facilityObjectBaseVtable[];

u8* DestroyMiniFacilityBase(u8* self, s16 destroy) {
    if (self != NULL) {
        Field<u8*>(self, 0x10) = facilityObjectBaseVtable;
        *Field<u8**>(self, 0x14) = facilityObjectBaseVtable + 0x30;
        Field<u8*>(self, 0x28) = facilityObjectBaseVtable + 0xC;
        Field<u8*>(self, 0x40) = facilityObjectBaseVtable + 0x18;
        Field<u8*>(self, 0x80) = facilityObjectBaseVtable + 0x24;
        u8* base = Field<u8*>(self, 0x14);
        Field<s32>(base, 0x10) = self + 0x84 - base;
        if (self + 0x70 != NULL) {
            Field<u8*>(self, 0x80) = lbl_1_data_4D94;
            DetachRoomEntry(self + 0x70);
        }
        DestroyMiniActor(self, 0);
        if (destroy != 0 && self + 0x84 != NULL) {
            Field<u8*>(self, 0x84) = lbl_1_data_127C;
            if (self + 0x84 != NULL) {
                Field<u8*>(self, 0x84) = lbl_1_data_1290;
            }
        }
        if (destroy > 0) {
            __dl__FPv(self);
        }
    }
    return self;
}
}
