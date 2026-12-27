#include "game/Field.h"

struct BoardKey;
struct BoardPiece;

struct BoardPieceState {
    s32 index;
    u32 previous;
    u32* flags;

    void ClearFlags() {
        previous = 0;
        flags = NULL;
    }

    void ResetEdge() {
        index = 0;
        ClearFlags();
    }
};

extern "C" {
void ConstructBoardSprite(BoardPiece*, const BoardKey*, f32);
extern BoardKey boardTileSpriteKeys[];
extern BoardKey boardEdgeSpriteKeys[];

BoardPiece* ConstructBoardFaceSprite(BoardPiece* face) {
    ConstructBoardSprite(face, boardTileSpriteKeys, 511.0f);
    BoardPieceState& state = Field<BoardPieceState>(face, 0x98);
    state.ClearFlags();
    return face;
}

BoardPiece* ConstructBoardEdgeSprite(BoardPiece* edge) {
    ConstructBoardSprite(edge, boardEdgeSpriteKeys, 510.0f);
    BoardPieceState& state = Field<BoardPieceState>(edge, 0x98);
    state.ResetEdge();
    return edge;
}
}
