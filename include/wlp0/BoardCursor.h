#ifndef WLP0_BOARD_CURSOR_H
#define WLP0_BOARD_CURSOR_H

#include "wlp0/states/SceneBoard.h"

struct BoardEdge;
struct BoardTriangle;
struct BoardCursor;
struct BoardPlay;
struct Board;
struct BoardSearch;
struct BoardOverlay;
struct BoardCamera;
struct MiniStates8036F410;
struct MiniStates8037A77C;

struct BoardCursorPosition {
    f32 x, y;
};

// Only the first controller's buttons and main stick are used here.
struct BoardPad {
    u32 held, previous, pressed, repeat, released;
    s32 repeatCount;
    s8 stickX, stickY;
};

#ifdef AWL_HOST
typedef SceneBoard BoardSceneState;
#else
struct BoardSceneState : SceneBoard {
    s32 previous, resume;
    s32 opponent, step;
    s32 field2C;
    BoardPlay* display;
    Board* game;
    MiniStates8037A77C* tutorial;
    BoardSearch* search;
    MiniStates8036F410* players[3];
    MiniStates8036F410* first;
    MiniStates8036F410* second;
    BoardOverlay* overlay;
    BoardCamera* camera;
    bool playerFirst;

    s32 Enter(s32 next) {
        state = next;
        s32 result = (this->*sceneBoardTable[state].enter)();
        previous = state;
        return result;
    }
};
#endif

extern "C" {
extern BoardPad padCopyStatus;
extern BoardPlay* gBoardConsole;
s32 EnterBoardDisplayState(BoardPlay*, s32);

void GetBoardCursorPosition(BoardPlay*, BoardCursorPosition*);
void SetBoardCursorPosition(BoardPlay*, const BoardCursorPosition*);
void SetBoardCursorPlayer(BoardCursor*, bool first);
void SetSelectedBoardEdge(BoardPlay*, BoardEdge*);
f32 GetBoardHalfWidthAtY(f32 y);
BoardTriangle* FindBoardTriangleAtCursor(const BoardCursorPosition*);
BoardEdge* FindNearestBoardTriangleEdge(BoardTriangle*, const BoardCursorPosition*);
BoardEdge* FindBoardEdgeAtCursor(const BoardCursorPosition*);
}

#endif
