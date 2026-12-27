#include "wlp0/BoardCursor.h"
#include "wlp0/BoardSearch.h"

static inline bool Contains(BoardTriangle* t, const BoardCursorPosition* cursor) {
    BoardCursorPosition a, b, c;
    a.x = t->edges[0]->first->point->x - cursor->x;
    a.y = t->edges[0]->first->point->y - cursor->y;
    b.x = t->edges[0]->second->point->x - cursor->x;
    b.y = t->edges[0]->second->point->y - cursor->y;
    if (t->edges[0]->first == t->edges[1]->first || t->edges[0]->second == t->edges[1]->first) {
        c.x = t->edges[1]->second->point->x - cursor->x;
        c.y = t->edges[1]->second->point->y - cursor->y;
    } else {
        c.x = t->edges[1]->first->point->x - cursor->x;
        c.y = t->edges[1]->first->point->y - cursor->y;
    }
    s32 ab = a.x * b.y - a.y * b.x;
    s32 bc = b.x * c.y - b.y * c.x;
    s32 ca = c.x * a.y - c.y * a.x;
    if (ab >= 0 && bc >= 0 && ca >= 0) {
        return true;
    }
    if (ab <= 0 && bc <= 0 && ca <= 0) {
        return true;
    }
    return false;
}

extern "C" BoardTriangle* FindBoardTriangleAtCursor(const BoardCursorPosition* cursor) {
    f32 limit = GetBoardHalfWidthAtY(cursor->y);
    if (cursor->x < -limit || cursor->x > limit) {
        return NULL;
    }
    for (s32 row = 0; row < 6; ++row) {
        for (s32 i = 0; i < 11; ++i) {
            if (boardTriangles[row][i].edges[0] && boardTriangles[row][i].edges[1] &&
                boardTriangles[row][i].edges[2] && Contains(&boardTriangles[row][i], cursor)) {
                return &boardTriangles[row][i];
            }
        }
    }
    return NULL;
}

extern "C" BoardEdge* FindNearestBoardTriangleEdge(BoardTriangle* t, const BoardCursorPosition* cursor) {
    BoardEdge *edgeB, *edgeA;
    edgeA = t->edges[0];
    edgeB = t->edges[1];
    BoardCursorPosition a, b, c;
    if (edgeA->first == edgeB->first || edgeA->first == edgeB->second) {
        a.x = edgeA->first->point->x;
        a.y = edgeA->first->point->y;
    } else {
        a.x = edgeA->second->point->x;
        a.y = edgeA->second->point->y;
    }
    BoardEdge* edgeC = t->edges[2];
    if (edgeB->first == edgeC->first || edgeB->first == edgeC->second) {
        b.x = edgeB->first->point->x;
        b.y = edgeB->first->point->y;
    } else {
        b.x = edgeB->second->point->x;
        b.y = edgeB->second->point->y;
    }
    if (edgeC->first == edgeA->first || edgeC->first == edgeA->second) {
        c.x = edgeC->first->point->x;
        c.y = edgeC->first->point->y;
    } else {
        c.x = edgeC->second->point->x;
        c.y = edgeC->second->point->y;
    }
    f32 da = (a.x - cursor->x) * (a.x - cursor->x) + (a.y - cursor->y) * (a.y - cursor->y);
    f32 db = (b.x - cursor->x) * (b.x - cursor->x) + (b.y - cursor->y) * (b.y - cursor->y);
    f32 dc = (c.x - cursor->x) * (c.x - cursor->x) + (c.y - cursor->y) * (c.y - cursor->y);
    if ((da <= 0.01f && da >= -0.01f) || (db <= 0.01f && db >= -0.01f) ||
        (dc <= 0.01f && dc >= -0.01f)) {
        return NULL;
    }
    if (db > da && db > dc) {
        return edgeA;
    }
    if (dc > da && dc > db) {
        return edgeB;
    }
    if (da > db && da > dc) {
        return edgeC;
    }
    return NULL;
}

extern "C" BoardEdge* FindBoardEdgeAtCursor(const BoardCursorPosition* cursor) {
    BoardTriangle* t = FindBoardTriangleAtCursor(cursor);
    if (t == NULL) {
        return NULL;
    }
    return FindNearestBoardTriangleEdge(t, cursor);
}
