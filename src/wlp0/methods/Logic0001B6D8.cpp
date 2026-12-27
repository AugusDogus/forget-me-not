#include "game/Field.h"
#include "game/Memory.h"
#include "game/Scene.h"
#include "wlp0/BoardSearch.h"
#ifdef AWL_HOST
#include "wlp0/states/SceneBoard.h"
#include "wlp0/states/SceneTomb.h"
#include "wlp0/states/SceneDrink.h"
#endif

extern "C" {
static inline void ChangeBoardState(BoardSearchState* self, s32 state) {
#ifdef AWL_HOST
    self->previous = self->state;
#else
    Field<s32>(self, 0x50) = self->state;
#endif
    self->state = state;
    (self->*miniStates8037E2B8Table[self->state].enter)();
}

void AdvanceBoardSearchPhase(BoardSearchState* self) {
#ifdef AWL_HOST
    switch (self->previous) {
#else
    switch (Field<s32>(self, 0x50)) {
#endif
    case 8:
        ChangeBoardState(self, 2);
        break;
    case 2:
        ChangeBoardState(self, 4);
        break;
    case 4:
        ChangeBoardState(self, 1);
        break;
    case 1:
        ChangeBoardState(self, 3);
        break;
    case 3:
        ChooseBestBoardMove(self);
        ChangeBoardState(self, 0);
        break;
    }
}

void MarkConnectedBoardEdges(BoardSearchState* self, BoardVertex* vertex, BoardVertex* end, bool first) {
    if (vertex == end) {
        return;
    }
    for (s32 i = 0; i < vertex->count; ++i) {
        BoardEdge* edge = vertex->edges[i];
        if (*edge->marks[1] == 0) {
            if (first && (*edge->flags & 1) && (*edge->flags & 4)) {
                *edge->marks[1] = 2;
                MarkConnectedBoardEdges(self, edge->first == vertex ? edge->second : edge->first,
                                        end, first);
            } else if (!first && (*edge->flags & 2) && (*edge->flags & 4)) {
                *edge->marks[1] = 2;
                MarkConnectedBoardEdges(self, edge->first == vertex ? edge->second : edge->first,
                                        end, first);
            }
        }
    }
}

void MeasureBoardBranchDepth(BoardSearchState* self, BoardVertex* vertex, bool first) {
    s32 i;
    bool leaf = true;
    for (i = 0; i < vertex->count; ++i) {
        BoardEdge* edge = vertex->edges[i];
        if (*edge->marks[1] == 0) {
            if (first && (*edge->flags & 1) && (*edge->flags & 4)) {
                *edge->marks[1] = 1;
                leaf = false;
                ++self->depth;
                MeasureBoardBranchDepth(self, edge->first == vertex ? edge->second : edge->first, first);
                --self->depth;
            } else if (!first && (*edge->flags & 2) && (*edge->flags & 4)) {
                *edge->marks[1] = 1;
                leaf = false;
                ++self->depth;
                MeasureBoardBranchDepth(self, edge->first == vertex ? edge->second : edge->first, first);
                --self->depth;
            }
        }
    }
    if (leaf && self->longest < self->depth) {
        self->longest = self->depth;
    }
}

bool SearchSingleBoardMoves(BoardSearchState* self, BoardEdge* edge, bool first) {
    u32 flags = *edge->flags;
    if ((flags & 4) && ((first && (flags & 1)) || (!first && (flags & 2)))) {
        ClearBoardEdgeMarkLayer(1);
        if (!*edge->marks[2]) {
            CollectBoardLoopMoves(self, edge, edge->first, first);
            *edge->marks[1] = 1;
            CollectBoardLoopMoves(self, edge, edge->second, first);
            return true;
        }
    }
    return false;
}

bool SearchBoardMovePairs(BoardSearchState* self, BoardEdge* edge, bool first) {
    u32 flags = *edge->flags;
    if ((flags & 4) && ((first && (flags & 1)) || (!first && (flags & 2)))) {
        ClearBoardEdgeMarkLayer(1);
        *edge->marks[1] = 2;
        MarkConnectedBoardEdges(self, edge->first, edge->second, first);
        CollectBoardPairCompletions(self, edge, edge->second, first);
        return true;
    }
    return false;
}
}

#ifdef AWL_HOST
typedef SceneTomb TombMinigame;
typedef SceneBoard BoardMinigame;
#else
struct TombMinigame : Scene {
    TombMinigame();
    u8 fields[0x2C];
};

struct BoardMinigame : Scene {
    BoardMinigame();
    u8 fields[0x48];
};
struct DrinkMinigame : Scene {
    DrinkMinigame(s32, s32, s32);
    u8 fields[0xA0];
};
#endif

extern "C" {
extern SceneController* gSceneController;

void CreateMinigameScene() {
    SceneController* controller = gSceneController;
    switch (controller->currentScene) {
    default:
    case 7:
        controller->current = new ("RelocationMinigame.cpp", 0x5B) TombMinigame;
        break;
    case 9:
#ifdef AWL_HOST
        controller->current = new ("RelocationMinigame.cpp", 0x5C) SceneDrink;
#else
        controller->current = new ("RelocationMinigame.cpp", 0x5C) DrinkMinigame(0, 0, 0);
#endif
        break;
    case 8:
        controller->current = new ("RelocationMinigame.cpp", 0x5D) BoardMinigame;
        break;
    }
}
}
