#ifndef WLP0_BOARD_DISPLAY_H
#define WLP0_BOARD_DISPLAY_H

#include "game/Agc.h"
#include "wlp0/BoardCursor.h"
#ifdef AWL_HOST
#include "game/MenuRenderer.h"
#endif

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
#ifdef AWL_HOST
    explicit BoardPiece(bool face = false);
#endif
    s32 index;
    u32 previous;
    u32* flags;

    void Set(const BoardKey* table, s32 i);
};

struct BoardCell : BoardPiece {
#ifdef AWL_HOST
    BoardCell() : BoardPiece(true), up(false) {}
#endif
    BoardPiece edges[3];
    bool up;

    void SetEdge(int slot, int entry);
    void PlaceAll(const BoardCursorPosition&);
    void UpdateEdges(bool clear);
};

#ifdef AWL_HOST
struct MessageLayout : MenuRendererBase {
    MessageLayout(s32, u32, u32);
    MessageLayout(s32, u32, u32, f32, f32, f32, f32);
    s32 defaultFont, font;
    f32 advance;

    void SetColor(u32 value) { defaultColor = color = value; }
};
#endif

struct BoardScore : BoardSprite {
#ifdef AWL_HOST
    BoardScore();
    MessageLayout text;
#else
    u8 font[0x4C];
#endif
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

#ifdef AWL_HOST
struct BoardConsoleState : Task {
    s32 state;
    s32 EnterBoardDisplayIdle();
    s32 fn_1_12438(StateEvent*);
    s32 ShowBoardPauseOverlay();
    s32 BlinkBoardPauseOverlay(StateEvent*);
    s32 ResumeBoardDisplay();
    s32 fn_1_12570(StateEvent*);
    s32 ShowBoardStartOverlay();
    s32 UpdateBoardStartOverlay(StateEvent*);
    s32 ShowBoardTimeoutOverlay();
    s32 UpdateBoardTimeoutOverlay(StateEvent*);
    s32 ShowBoardCompletionOverlay();
    s32 UpdateBoardCompletionOverlay(StateEvent*);
    s32 BeginBoardCaptureReveal();
    s32 UpdateBoardCaptureReveal(StateEvent*);
    s32 BeginBoardCursorMove();
    s32 UpdateBoardCursorMove(StateEvent*);
    s32 BeginBoardTileBlink();
    s32 UpdateBoardTileBlink(StateEvent*);
};

extern "C" StateEntry<BoardConsoleState, 2> boardDisplayStates[];

struct BoardPlay : BoardConsoleState, Singleton<BoardPlay, &gBoardConsole> {
    explicit BoardPlay(bool first);
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    void ShowOverlay(u32 key);
    void SetTurn(s32 next) {
        turn = next;
        if (!turn) cursor.enabled = false;
    }
#else
extern "C" StateEntry<BoardPlay, 2> boardDisplayStates[];

struct BoardPlay : StateObject<0x4C> {
#endif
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
