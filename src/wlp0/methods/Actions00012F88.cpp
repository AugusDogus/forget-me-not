#include "game/Field.h"

extern "C" {
void __construct_array(void*, void*, void*, s32, s32);
void ConstructBoardFaceSprite(void*);
extern s32 ConstructBoardEdgeSprite;
extern s32 DestroyBoardTile;
extern s32 lbl_1_bss_3478;
extern s32 boardTriangleOwners;
extern s32 lbl_1_bss_35C4;
extern s32 boardEdgeFlags;
extern s32 lbl_1_bss_3888;
extern s32 lbl_1_bss_3A44;
extern s32 lbl_1_bss_3AB4;
extern s32 boardEdgeMarkLayers;
extern s32 lbl_1_bss_3CE0;
extern s32 lbl_1_bss_3D50;
extern s32 lbl_1_bss_3DC0;
extern s32 lbl_1_bss_3E30;
extern s32 lbl_1_bss_3EA0;
extern s32 lbl_1_bss_3F10;
extern s32 lbl_1_bss_3F80;
extern s32 lbl_1_bss_4060;
s32 memset(void*, s32, s32);

u8* ConstructBoardCell(u8* self) {
    ConstructBoardFaceSprite(self);
    __construct_array(self + 0xA4, &ConstructBoardEdgeSprite, &DestroyBoardTile, 0xA4, 3);
    Field<s8>(self, 0x290) = 1;
    return self;
}

s32 ClearBoardTriangleVisitFlags() {
    return (s32)(memset(&lbl_1_bss_3478, 0, 0x42));
}

s32 ClearBoardTriangleOwners() {
    return (s32)(memset(&boardTriangleOwners, 0, 0x108));
}

s32 ClearBoardTriangleDisplayFlags() {
    return (s32)(memset(&lbl_1_bss_35C4, 0, 0x108));
}

s32 ClearBoardEdgeStates() {
    return (s32)(memset(&boardEdgeFlags, 0, 0x1BC));
}

s32 ClearBoardEdgeDisplayFlags() {
    return (s32)(memset(&lbl_1_bss_3888, 0, 0x1BC));
}

s32 ClearBoardEdgeChangeFlags() {
    return (s32)(memset(&lbl_1_bss_3A44, 0, 0x6F));
}

s32 ClearBoardEdgeSearchResults() {
    return (s32)(memset(&lbl_1_bss_3AB4, 0, 0x6F));
}

s32 ClearAllBoardEdgeMarks() {
    return (s32)(memset(&boardEdgeMarkLayers, 0, 0x1BC));
}

s32 ClearBoardEdgeCaptureScores() {
    return (s32)(memset(&lbl_1_bss_3CE0, 0, 0x6F));
}

s32 ClearBoardEdgeConversionScores() {
    return (s32)(memset(&lbl_1_bss_3D50, 0, 0x6F));
}

s32 ClearBoardMoveScores() {
    return (s32)(memset(&lbl_1_bss_3DC0, 0, 0x6F));
}

s32 ClearBoardMovePairScores() {
    return (s32)(memset(&lbl_1_bss_3E30, 0, 0x6F));
}

s32 ClearBoardEdgePathLengths() {
    return (s32)(memset(&lbl_1_bss_3EA0, 0, 0x6F));
}

s32 ClearBoardCountermoveScores() {
    return (s32)(memset(&lbl_1_bss_3F10, 0, 0x6F));
}

s32 ClearBoardCountermovePairScores() {
    return (s32)(memset(&lbl_1_bss_3F80, 0, 0x6F));
}

s32 ClearBoardWeightedMoveScores() {
    return (s32)(memset(&lbl_1_bss_4060, 0, 0xDE));
}
}
