#include "game/Field.h"
#include "wlp0/states/MiniStates8037A77C.h"
#include "wlp0/BoardSearch.h"

#ifdef AWL_HOST
#include "wlp0/BoardDisplay.h"

extern "C" {
void UpdateBoardTutorialDialogue(BoardTutorial*);

s32 AdvanceBoardTutorialCellFlashes(BoardTutorial* self, StateEvent*) {
    if (gBoardConsole->state == 0) {
        if (self->cell == 0 || self->cell == 4) {
            UpdateBoardTutorialDialogue(self);
        } else {
            ++self->cell;
            self->Enter(BoardTutorial::FlashCell);
        }
    }
    return 0;
}
}
#else
extern "C" {
void ResumePausedMinigameDialogue();
bool IsMinigameDialoguePaused();
bool IsMinigameDialogueIdle();
void SetBoardSpriteEnabled(void*, u8);
extern u8* gBoardConsole;

static inline void UpdateBoard(MiniStates8037A77C* self) {
    if (IsMinigameDialoguePaused()) {
        ResumePausedMinigameDialogue();
        u8* board = gBoardConsole;
        Field<s32>(board, 0x6C) = 3;
        if (Field<s32>(board, 0x6C) == 0) {
            SetBoardSpriteEnabled(board + 0x2DC, 0);
        }
    }
    if (IsMinigameDialogueIdle()) {
        ++Field<u32>(self, 0x54);
        self->state = 2;
        (self->*miniStates8037A77CTable[self->state].enter)();
    }
}

s32 AdvanceBoardTutorialCellFlashes(MiniStates8037A77C* self, StateEvent*) {
    if (Field<s32>(gBoardConsole, 0x4C) == 0) {
        switch (Field<s32>(self, 0x58)) {
        case 0:
            UpdateBoard(self);
            break;
        case 1:
        case 2:
        case 3:
            ++Field<s32>(self, 0x58);
            self->state = 6;
            (self->*miniStates8037A77CTable[self->state].enter)();
            break;
        case 4:
            UpdateBoard(self);
            break;
        }
    }
    return 0;
}
}
#endif
extern "C" {
u8 lbl_1_data_2128[18] = {1, 1, 2, 2, 4, 4, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4};
void* memset(void*, int, u32);

void InitializeBoardMoveSearch(BoardSearchState* self) {
    memset(self->progress, 0, sizeof(self->progress));
    for (s32 i = 0; i < 18; ++i) {
        self->groupWeights[i] = lbl_1_data_2128[i];
    }
}
}

extern "C" void UpdateBoardEdgeWeights(BoardSearchState* self) {
    for (s32 board = 0; board < 3; ++board) {
        for (s32 i = 0; i < 37; ++i) {
            BoardEdge* edge = GetBoardEdge(gBoardGame, board, i);
            if (edge != NULL) {
                if (self->red) {
                    if ((*edge->flags & 1) == 1 && *edge->result != 2) {
                        if (*edge->group < 13) {
                            self->groupWeights[*edge->group - 1] = 0;
                        }
                    } else if ((*edge->flags & 3) == 2) {
                        u8 group = *edge->group;
                        if (self->groupWeights[group - 1] != 0) {
                            self->groupWeights[group - 1] = lbl_1_data_2128[group - 1] + 2;
                        }
                    }
                } else {
                    if ((*edge->flags & 2) == 2 && *edge->result != 2) {
                        self->groupWeights[*edge->group - 1] = 0;
                    } else if ((*edge->flags & 3) == 1) {
                        u8 group = *edge->group;
                        if (self->groupWeights[group - 1] != 0) {
                            self->groupWeights[group - 1] = lbl_1_data_2128[group - 1] + 2;
                        }
                    }
                }
            }
        }
    }

    s32 i;
    bool empty = true;
    for (i = 0; i < 18; ++i) {
        if (self->groupWeights[i] != 0) {
            empty = false;
            break;
        }
    }
    if (empty) {
        for (i = 0; i < 18; ++i) {
            self->groupWeights[i] = lbl_1_data_2128[i];
        }
    }

    for (s32 board = 0; board < 3; ++board) {
        for (s32 i = 0; i < 37; ++i) {
            BoardEdge* edge = GetBoardEdge(gBoardGame, board, i);
            if (edge != NULL) {
                edge->weight = self->groupWeights[*edge->group - 1];
            }
        }
    }
}
