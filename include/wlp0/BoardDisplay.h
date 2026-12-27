#ifndef WLP0_BOARD_DISPLAY_H
#define WLP0_BOARD_DISPLAY_H

#include "game/Agc.h"
#include "wlp0/BoardCursor.h"

struct BoardKey {
    u16 root, group;
    bool animated;
};

struct BoardSprite {
    BoardSprite(const BoardKey*, f32);
    AgcGroup group;
    AgcAnimation animation;
    const BoardKey* key;
    f32 depth;
    bool enabled;

    void Select(const BoardKey*);
    void Move(f32 x, f32 y);
    static void Place(AgcNode&, f32 x, f32 y);
    void Move(const BoardCursorPosition&);
    void DrawTiled();
    void DrawAt(const BoardCursorPosition&);
    void Render(u32 animated);
    void Draw();
};

struct BoardCursor : BoardSprite {
    BoardCursor();
    s32 player;

    void SetPlayer(bool first);

    void GetPosition(BoardCursorPosition& point) const {
        point.x = group.position.x;
        point.y = group.position.y;
    }
};

struct BoardPiece : BoardSprite {
    s32 index;
    u32 previous;
    u32* flags;

    void Set(const BoardKey* table, s32 i);
};

struct BoardCell : BoardPiece {
    BoardPiece edges[3];
    bool up;

    void SetEdge(int slot, int entry);
    void PlaceAll(const BoardCursorPosition&);
    void UpdateEdges(bool clear);
};

struct BoardScore : BoardSprite {
    u8 font[0x4C];
    s32 label[2];
    u32 color[2];
    u8 points[2];
    u8 seconds[2];

    void Tick(int player);
};

struct BoardGrid {
    BoardCell tiles[54];
    bool visible;

    void CheckEdges(bool clear);
    void Draw(BoardSprite& overlay);
};

extern "C" StateEntry<BoardPlay, 2> boardDisplayStates[];

struct BoardPlay : StateObject<0x4C> {
    s32 phase;
    u32 cell, timer;
    BoardEdge* selected;
    BoardEdge* target;
    BoardCursorPosition destination;
    s32 turn;
    bool left, up, fast;
    f32 elapsed;
    u8 stopwatch[0x30];
    u32 index, count, flags;
    BoardSprite background, panel;
    BoardScore score;
    BoardCursor cursor;
    u8 field378[8];
    BoardGrid grid;
    BoardSprite overlay;

    s32 Idle() {
        state = 0;
        return (this->*boardDisplayStates[state].enter)();
    }

    void DrawBackdrop();
    void DrawPieces();
};

extern "C" {
void ResetBoardGrid(BoardGrid*);
void UpdateBoardTurnTimer(BoardPlay*);
}

#endif
