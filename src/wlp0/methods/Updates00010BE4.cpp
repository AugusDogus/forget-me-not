#include "game/Field.h"

#ifdef AWL_HOST
#include "wlp0/BoardDisplay.h"
extern "C" {
extern u8* boardAgcBuffer;
extern TexturePalette* boardTexturePalette;
void CloseDisplayTexturePalette(TexturePalette**);
void InitializeBoardCellLayout(BoardCell*);

void FreeBoardGraphics() {
    CloseDisplayTexturePalette(&boardTexturePalette);
    delete[] boardAgcBuffer;
    boardTexturePalette = NULL;
    boardAgcBuffer = NULL;
}

void ResetBoardGrid(BoardGrid* self) {
    InitializeBoardCellLayout(self->tiles);
    self->visible = true;
}

void ShowBoardPauseOverlay(BoardPlay* self) {
    self->SetTurn(0);
    self->panel.enabled = false;
    self->grid.visible = false;
    self->ShowOverlay(0);
}
}
#else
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
#endif
