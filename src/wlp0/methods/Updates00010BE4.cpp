#include "game/Field.h"

extern "C" {
void __dla__FPv(s32);
void InitializeBoardCellLayout(void*);
void SelectAgcAnimationRoot(void*, s32);
void SelectAgcGroup(void*, s32, s32);
void CloseDisplayTexturePalette(void*);
extern u32 boardAgcBuffer;
extern s32 boardTexturePalette;
extern s32 boardOverlayKeys;

void FreeBoardGraphics() {
    CloseDisplayTexturePalette(&boardTexturePalette);
    if ((u32)boardAgcBuffer != 0U) {
        __dla__FPv(boardAgcBuffer);
    }
    boardTexturePalette = 0;
    boardAgcBuffer = 0U;
}

void ResetBoardGrid(u8* self) {
    InitializeBoardCellLayout(self);
    Field<s8>(self, 0x8B38) = 1;
}

void ShowBoardPauseOverlay(u8* self) {
    Field<s32>(self, 0x6C) = 0;
    if (Field<s32>(self, 0x6C) == 0) {
        Field<s8>(self, 0x370) = 0;
    }
    Field<s8>(self, 0x1E0) = 0;
    Field<s8>(self, 0x370) = 0;
    Field<s8>(self, 0x8EB8) = 0;
    Field<s32*>(self, 0x8F48) = &boardOverlayKeys;
    SelectAgcGroup(self + 0x8EBC, Field<u16>(&boardOverlayKeys, 0), Field<u16>(&boardOverlayKeys, 2));
    SelectAgcAnimationRoot(self + 0x8F00, Field<u16>(&boardOverlayKeys, 0));
    Field<s8>(self, 0x8F50) = 1;
    Field<s32>(self, 0x58) = 0;
}
}
