#include "dolphin/types.h"

#ifndef AWL_HOST
// Logic800E1988.cpp uses the native ConsoleItem and AgcFrame members.
void* GetAgcFrameData(void*, s32, s32, s32);
void SelectAgcAnimationRoot(void*, s32);
void SelectAgcGroup(void*, s32, s32);

void ConfigureConsoleItem(u8* self, s32 arg1, u16 arg2, u16 arg3, u8 arg4, u8* arg5) {
    (*(s32*)((u8*)(self) + 0x108)) = arg1;
    (*(s32*)((u8*)(self) + 0xC)) = arg1;
    (*(s32*)((u8*)(self) + 0x50)) = arg1;
    SelectAgcGroup(self + 8, arg2, arg3);
    SelectAgcAnimationRoot(self + 0x4C, arg2);
    if (arg5 != NULL) {
        (*(u8**)((u8*)(arg5) + 0x34)) =
            GetAgcFrameData((*(void**)((u8*)(arg5) + 4)), arg2, arg3, arg4);
        (*(f32*)((u8*)(self) + 0xF0)) = (f32)(*(s16*)((u8*)((*(u8**)((u8*)(arg5) + 0x34))) + 8));
        (*(f32*)((u8*)(self) + 0xF4)) = (f32)(*(s16*)((u8*)((*(u8**)((u8*)(arg5) + 0x34))) + 0xA));
    }
    (*(u8*)((u8*)(self) + 0x134)) = arg4;
}
#endif
