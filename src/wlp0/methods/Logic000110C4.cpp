#include "wlp0/BoardDisplay.h"
#include "wlp0/BoardSearch.h"

struct TileLayout {
    BoardCursorPosition point;
    bool up;
};

extern "C" {
// Each triangle uses a group for its face followed by three groups for its edges.
BoardKey boardTileSpriteKeys[6] = {
    {0, 0, false},  {0, 4, false},  {0, 8, false},
    {0, 12, false}, {0, 16, false}, {0, 20, false},
};

BoardKey boardEdgeSpriteKeys[36] = {
    {0, 1, false},  {0, 2, false},  {0, 3, false},
    {0, 5, false},  {0, 6, false},  {0, 7, false},
    {0, 9, false},  {0, 10, false}, {0, 11, false},
    {0, 13, false}, {0, 14, false}, {0, 15, false},
    {0, 17, false}, {0, 18, false}, {0, 19, false},
    {0, 21, false}, {0, 22, false}, {0, 23, false},
    {1, 0, true},   {2, 0, true},   {3, 0, true},
    {4, 0, true},   {5, 0, true},   {6, 0, true},
    {7, 0, true},   {8, 0, true},   {9, 0, true},
    {10, 0, true},  {11, 0, true},  {12, 0, true},
    {13, 0, true},  {14, 0, true},  {15, 0, true},
    {16, 0, true},  {17, 0, true},  {18, 0, true},
};

// The two halves of the board start their rows with opposite orientations.
TileLayout lbl_1_data_1894[54] = {
    {{-96.0f, -124.0f}, true}, {{-64.0f, -124.0f}, false}, {{-32.0f, -124.0f}, true},
    {{0.0f, -124.0f}, false}, {{32.0f, -124.0f}, true}, {{64.0f, -124.0f}, false},
    {{96.0f, -124.0f}, true},

    {{-128.0f, -68.0f}, true}, {{-96.0f, -68.0f}, false}, {{-64.0f, -68.0f}, true},
    {{-32.0f, -68.0f}, false}, {{0.0f, -68.0f}, true}, {{32.0f, -68.0f}, false},
    {{64.0f, -68.0f}, true}, {{96.0f, -68.0f}, false}, {{128.0f, -68.0f}, true},

    {{-160.0f, -12.0f}, true}, {{-128.0f, -12.0f}, false}, {{-96.0f, -12.0f}, true},
    {{-64.0f, -12.0f}, false}, {{-32.0f, -12.0f}, true}, {{0.0f, -12.0f}, false},
    {{32.0f, -12.0f}, true}, {{64.0f, -12.0f}, false}, {{96.0f, -12.0f}, true},
    {{128.0f, -12.0f}, false}, {{160.0f, -12.0f}, true},

    {{-160.0f, 44.0f}, false}, {{-128.0f, 44.0f}, true}, {{-96.0f, 44.0f}, false},
    {{-64.0f, 44.0f}, true}, {{-32.0f, 44.0f}, false}, {{0.0f, 44.0f}, true},
    {{32.0f, 44.0f}, false}, {{64.0f, 44.0f}, true}, {{96.0f, 44.0f}, false},
    {{128.0f, 44.0f}, true}, {{160.0f, 44.0f}, false},

    {{-128.0f, 100.0f}, false}, {{-96.0f, 100.0f}, true}, {{-64.0f, 100.0f}, false},
    {{-32.0f, 100.0f}, true}, {{0.0f, 100.0f}, false}, {{32.0f, 100.0f}, true},
    {{64.0f, 100.0f}, false}, {{96.0f, 100.0f}, true}, {{128.0f, 100.0f}, false},

    {{-96.0f, 156.0f}, false}, {{-64.0f, 156.0f}, true}, {{-32.0f, 156.0f}, false},
    {{0.0f, 156.0f}, true}, {{32.0f, 156.0f}, false}, {{64.0f, 156.0f}, true},
    {{96.0f, 156.0f}, false},
};

BoardKey lbl_1_data_1B1C[2] = {{0, 34, false}, {0, 35, false}};

extern const BoardCursorPosition boardScorePositions[2];
extern const BoardCursorPosition lbl_1_rodata_540 = {0.0f, 16.0f};
extern Agc boardSpriteAtlas;
extern const u32 labelBlack;
extern const u32 labelRed;
void BeginAgcDrawPass();
void EndAgcDrawPass();
void FinishAgcResourceDraw(Agc*);
void DrawBoardScoreText(BoardScore*);
void OSStopStopwatch(void*);
s64 OSCheckStopwatch(void*);
void OSResetStopwatch(void*);
void OSStartStopwatch(void*);
}

inline void BoardSprite::Select(const BoardKey* next) {
    key = next;
    group.Select(next->root, next->group);
    animation.Select(next->root);
}

inline void BoardSprite::Move(f32 x, f32 y) {
    group.position.x = x;
    group.position.y = y;
    animation.position.x = x;
    animation.position.y = y;
}

inline void BoardSprite::Place(AgcNode& node, f32 x, f32 y) {
    node.position.x = x;
    node.position.y = y;
}

inline void BoardSprite::Move(const BoardCursorPosition& point) {
    Move(point.x, point.y);
}

inline void BoardSprite::DrawTiled() {
    int col;
    int row;
    f32 y;
    f32 x;
    x = -320.0f;
    y = -240.0f;
    for (row = 0; row < 8; ++row) {
        for (col = 0; col < 11; ++col) {
            Move(x, y);
            Draw();
            x += 64.0f;
        }
        y += 64.0f;
        x = -320.0f;
    }
}

inline void BoardSprite::DrawAt(const BoardCursorPosition& point) {
    Move(point);
    Draw();
}

inline void BoardSprite::Render(u32 animated) {
    if (animated) {
        animation.Update();
    }
    if (enabled) {
        boardSpriteAtlas.ResetTexture();
        if (animated) {
            animation.Draw();
        } else {
            group.Draw();
        }
        FinishAgcResourceDraw(&boardSpriteAtlas);
    }
}

inline void BoardSprite::Draw() {
    u32 animated = key->animated;
    Render(animated);
}

inline void BoardCursor::SetPlayer(bool first) {
    if (first) {
        player = 0;
    } else {
        player = 1;
    }
    Select(&lbl_1_data_1B1C[player]);
    Move(lbl_1_rodata_540);
}

inline void BoardPiece::Set(const BoardKey* table, s32 i) {
    index = i;
    Select(&table[i]);
}

inline void BoardCell::SetEdge(int slot, int entry) {
    BoardPiece& edge = edges[slot];
    edge.Set(boardEdgeSpriteKeys, entry);
}

inline void BoardCell::PlaceAll(const BoardCursorPosition& point) {
    const f32& x = point.x;
    const f32& y = point.y;
    Place(group, x, y);
    Place(animation, x, y);

    BoardPiece* edge;
    for (int j = 0; j < 3; ++j) {
        edge = &edges[j];
        Place(edge->group, x, y);
        Place(edge->animation, x, y);
    }
}

inline void BoardCell::UpdateEdges(bool clear) {
    for (int j = 0; j < 3; ++j) {
        if (*edges[j].flags & 4) {
            if (clear) {
                *edges[j].flags &= ~4;
            }
            *edges[j].flags |= 8;
        }
    }
}

inline void BoardScore::Tick(int player) {
    u8 time = seconds[player];
    if (time != 0) {
        --time;
    }
    seconds[player] = time;
    if (time < 10) {
        color[player] = labelRed;
    }
}

extern "C" void RefreshBoardCellSprites(BoardCell*);

inline void BoardGrid::CheckEdges(bool clear) {
    for (int i = 0; i < 54; ++i) {
        tiles[i].UpdateEdges(clear);
    }
}

inline void BoardGrid::Draw(BoardSprite& overlay) {
    if (visible) {
        BoardCell* cell;
        int j;
        for (int i = 0; i < 54; ++i) {
            cell = &tiles[i];
            RefreshBoardCellSprites(cell);
            cell->Draw();
            for (j = 0; j < 3; ++j) {
                cell->edges[j].Draw();
            }
        }
    }
    u32 animated = overlay.key->animated;
    overlay.Render(animated);
}

inline void BoardPlay::DrawBackdrop() {
    GXTexObj texture;
    InitAgcTexture(&texture, &boardSpriteAtlas, background.key->root, background.key->group, 0, 0);
    background.DrawTiled();
}

inline void BoardPlay::DrawPieces() {
    grid.Draw(overlay);
}

BoardCursor::BoardCursor() : BoardSprite(lbl_1_data_1B1C, 509.0f), player(0) {
    Move(lbl_1_rodata_540);
}

#ifndef AWL_HOST
extern u32 __OSBusClock : 0x800000F8;
#endif

extern "C" {
void SetBoardCursorPlayer(BoardCursor* self, bool first) {
    self->SetPlayer(first);
}

void ResetBoardDisplay(BoardPlay* self) {
    ResetBoardGrid(&self->grid);
    self->score.points[0] = 0;
    self->score.points[1] = 0;
    self->score.seconds[0] = 60;
    self->score.seconds[1] = 60;
    self->score.color[0] = labelBlack;
    self->score.color[1] = labelBlack;
    self->cursor.SetPlayer(false);
    self->turn = 0;
}

void UpdateBoardTurnTimer(BoardPlay* self) {
    OSStopStopwatch(self->stopwatch);
    f32 ticks = (f32)OSCheckStopwatch(self->stopwatch);
    ticks /= ((__OSBusClock / 4) / 1000);
    self->elapsed += ticks;
    OSResetStopwatch(self->stopwatch);
    OSStartStopwatch(self->stopwatch);
    if (self->elapsed >= 1000.0f) {
        self->elapsed -= 1000.0f;
        switch (self->turn) {
        case 0:
        case 3:
            break;
        case 1:
            self->score.Tick(0);
            break;
        case 2:
            self->score.Tick(1);
            break;
        }
    }
}

void BeginBoardCursorMove(BoardPlay* self) {
    BoardCursorPosition point;
    self->cursor.GetPosition(point);
    if (FindBoardEdgeAtCursor(&point) == self->target) {
        self->Idle();
    }
    self->destination.x =
        (self->target->first->point->x + self->target->second->point->x) / 2.0f;
    self->destination.y =
        (self->target->first->point->y + self->target->second->point->y) / 2.0f;
    if (self->destination.x < point.x) {
        self->left = true;
    } else {
        self->left = false;
    }
    if (self->destination.y < point.y) {
        self->up = true;
    } else {
        self->up = false;
    }
}

s32 UpdateBoardCursorMove(BoardPlay* self, StateEvent*) {
    BoardCursorPosition point;
    self->cursor.GetPosition(point);
    BoardEdge* edge = FindBoardEdgeAtCursor(&point);
    if (self->selected) {
        *self->selected->display &= ~4;
        *self->selected->display |= 8;
    }
    self->selected = edge;
    if (self->selected && !*self->selected->flags) {
        *self->selected->display |= 12;
    }
    if (self->selected == self->target) {
        self->Idle();
    }
    if (self->left) {
        point.x -= self->fast ? 6.0f : 3.0f;
        if (point.x <= self->destination.x) {
            point.x = self->destination.x;
        }
    } else {
        point.x += self->fast ? 6.0f : 3.0f;
        if (point.x >= self->destination.x) {
            point.x = self->destination.x;
        }
    }
    if (self->up) {
        point.y -= self->fast ? 6.0f : 3.0f;
        if (point.y <= self->destination.y) {
            point.y = self->destination.y;
        }
    } else {
        point.y += self->fast ? 6.0f : 3.0f;
        if (point.y >= self->destination.y) {
            point.y = self->destination.y;
        }
    }
    BoardSprite::Place(self->cursor.group, point.x, point.y);
    BoardSprite::Place(self->cursor.animation, point.x, point.y);
    return 0;
}

void BeginBoardTileBlink(BoardPlay* self) {
    u32 index = self->index;
    self->flags = *self->grid.tiles[index].flags;
    if (self->flags == 0) {
        self->Idle();
    }
    *self->grid.tiles[index].flags = 8;
    --self->count;
    self->phase = 0;
    self->timer = 0;
}

void RefreshBoardCellSprites(BoardCell* self) {
    if ((*self->flags & 8) && *self->flags != self->previous) {
        self->previous = *self->flags;
        switch ((s32)(self->previous & ~8)) {
        case 0: {
            s32 key = 3;
            if (self->up) {
                key = 0;
            }
            self->Set(boardTileSpriteKeys, key);
            break;
        }
        case 1:
            self->Set(boardTileSpriteKeys, self->up ? 1 : 4);
            break;
        case 2:
            self->Set(boardTileSpriteKeys, self->up ? 2 : 5);
            break;
        }
    }
    for (int i = 0; i < 3; ++i) {
        if ((*self->edges[i].flags & 8) && *self->edges[i].flags != self->edges[i].previous) {
            self->edges[i].previous = *self->edges[i].flags;
            switch (self->edges[i].previous & ~8) {
            case 0: {
                s32 key = 9;
                if (self->up) {
                    key = 0;
                }
                self->edges[i].Set(boardEdgeSpriteKeys, i + key);
                break;
            }
            case 1:
                self->edges[i].Set(boardEdgeSpriteKeys, i + (self->up ? 3 : 12));
                break;
            case 2:
                self->edges[i].Set(boardEdgeSpriteKeys, i + (self->up ? 6 : 15));
                break;
            case 4:
                self->edges[i].Set(boardEdgeSpriteKeys, i + (self->up ? 18 : 27));
                break;
            case 5:
                self->edges[i].Set(boardEdgeSpriteKeys, i + (self->up ? 21 : 30));
                break;
            case 6:
                self->edges[i].Set(boardEdgeSpriteKeys, i + (self->up ? 24 : 33));
                break;
            }
        }
    }
}

void InitializeBoardCellLayout(BoardCell* cells) {
    BoardTriangle* triangles = boardTriangles[0];
    bool* up;
    TileLayout* tile;
    int i;
    int index = 0;
    for (i = 0; i < 54; ++i) {
        tile = &lbl_1_data_1894[i];
        up = &tile->up;
        if (tile->up) {
            cells[i].Set(boardTileSpriteKeys, 0);
            cells[i].SetEdge(0, 0);
            cells[i].SetEdge(1, 1);
            cells[i].SetEdge(2, 2);
        } else {
            cells[i].Set(boardTileSpriteKeys, 3);
            cells[i].SetEdge(0, 9);
            cells[i].SetEdge(1, 10);
            cells[i].SetEdge(2, 11);
        }
        cells[i].up = *up;
        cells[i].PlaceAll(tile->point);
        cells[i].previous = 0;
        for (int j = 0; j < 3; ++j) {
            cells[i].edges[j].previous = 0;
        }
        while (!triangles[index].edges[0] || !triangles[index].edges[1] ||
               !triangles[index].edges[2]) {
            ++index;
        }
        BoardTriangle& triangle = triangles[index++];
        cells[i].flags = triangle.display;
        cells[i].edges[0].flags = triangle.edges[0]->display;
        if (cells[i].up) {
            cells[i].edges[1].flags = triangle.edges[1]->display;
            cells[i].edges[2].flags = triangle.edges[2]->display;
        } else {
            cells[i].edges[1].flags = triangle.edges[2]->display;
            cells[i].edges[2].flags = triangle.edges[1]->display;
        }
    }
}

s32 DrawBoardDisplay(BoardPlay* self) {
    DrawBoardScoreText(&self->score);
    BeginAgcDrawPass();
    self->DrawBackdrop();
    self->panel.Draw();
    self->score.DrawAt(boardScorePositions[0]);
    self->score.DrawAt(boardScorePositions[1]);
    self->cursor.Draw();
    self->DrawPieces();
    EndAgcDrawPass();
    return 0;
}
}

static inline bool Reveal(u32*& flags) {
    if (*flags & 16) {
        *flags &= ~16;
        *flags |= 8;
        return true;
    }
    return false;
}

extern "C" s32 UpdateBoardCaptureReveal(BoardPlay* self, StateEvent*) {
    switch (self->phase) {
    case 0:
        self->grid.CheckEdges(false);
        ++self->phase;
        self->timer = 0;
        break;
    case 1:
        if (self->timer < 30) {
            ++self->timer;
        } else {
            self->grid.CheckEdges(true);
            ++self->phase;
            self->cell = 0;
        }
        break;
    case 2:
        if (self->timer < 9) {
            ++self->timer;
        } else {
            self->timer = 0;
            while (self->cell < 54) {
                u32 index = self->cell;
                for (int j = 0; j < 3; ++j) {
                    Reveal(self->grid.tiles[index].edges[j].flags);
                }
                if (Reveal(self->grid.tiles[index].flags)) {
                    break;
                }
                ++self->cell;
            }
            if (self->cell >= 54) {
                self->Idle();
            } else {
                if (self->cursor.player == 0) {
                    ++self->score.points[0];
                } else {
                    ++self->score.points[1];
                }
                ++self->cell;
            }
        }
        break;
    }
    return 0;
}
