#include "wlp0/BoardSearch.h"

extern "C" {
s32 TraceBoardLoop(Board* self, BoardEdge* line, BoardVertex* from) {
    *line->marks[0] = 1;
    EdgeLink* node = self->pathPool.Allocate();
    node->edge = line;
    AppendBoardEdgeLink(&self->path, node);

    BoardVertex* vertex;
    if (line->first != from) {
        vertex = line->first;
    } else {
        vertex = line->second;
    }
    for (s32 i = 0; i < vertex->count; i++) {
        BoardEdge* next = vertex->edges[i];
        if (next == line || *next->flags == 0) {
            continue;
        }
        if (self->red) {
            if ((*next->flags & 3) == 2) {
                continue;
            }
        } else if ((*next->flags & 3) == 1) {
            continue;
        }
        if (!(*next->flags & 4)) {
            continue;
        }
        if (self->testing && *next->result == 2) {
            continue;
        }
        if (*next->marks[0]) {
            if (next == self->loop.origin && vertex == self->loop.end) {
                return 1;
            }
        } else if (TraceBoardLoop(self, next, vertex)) {
            return 1;
        }
    }
    DetachBoardEdgeLink(node);
    node->edge = NULL;
    node->used = 0;
    return 0;
}

s32 BuildBoardSpansByQ(Board*);
s32 BuildBoardSpansByR(Board*);
s32 BuildBoardSpansByS(Board*);
s32 CaptureRedBoardTriangles(Board*, BoardTriangle*);
s32 CaptureBlueBoardTriangles(Board*, BoardTriangle*);
void DetachBoardBorderLink(BorderLink*);

static inline void ResetSpans(Board* self) {
    self->borderPool.cursor = 0;
    for (s32 i = 0; i < 45; i++) {
        DetachBoardBorderLink(&self->borderPool[i]);
        self->borderPool.links[i].used = 0;
        self->borderPool.links[i].first = 0;
        self->borderPool.links[i].last = 0;
    }
}

s32 ResolveBoardCapture(Board* self) {
    s32 axis;
    s32 row;
    BuildBoardSpansByQ(self);
    BuildBoardSpansByR(self);
    BuildBoardSpansByS(self);
    ClearBoardTriangleVisitFlags();

    if (self->simulate) {
        self->captured = 0;
        self->converted = 0;
        self->maxCapture = 0;
        self->maxConversion = 0;
    }

    ListNode<EdgeLink>* end = &self->path.tail;
    ListNode<EdgeLink>* it;
    for (it = self->path.head.next; it != end; it = it->next) {
        if (self->red) {
            CaptureRedBoardTriangles(self, it->value->edge->faces[0]);
            CaptureRedBoardTriangles(self, it->value->edge->faces[1]);
        } else {
            CaptureBlueBoardTriangles(self, it->value->edge->faces[0]);
            CaptureBlueBoardTriangles(self, it->value->edge->faces[1]);
        }
    }
    for (it = self->path.head.next; it != end; it = it->next) {
        BoardEdge* line = it->value->edge;
        if ((*line->flags & 12) == 12) {
            if (self->red) {
                if (line->faces[0] && line->faces[1] && *line->faces[0]->owner == 1 &&
                    *line->faces[1]->owner == 1) {
                    *line->flags = 9;
                }
            } else {
                if (line->faces[0] && line->faces[1] && *line->faces[0]->owner == 2 &&
                    *line->faces[1]->owner == 2) {
                    *line->flags = 10;
                }
            }
        }
    }

    if (self->simulate) {
        if (self->captured) {
            for (it = self->path.head.next; it != end; it = it->next) {
                if (self->captured + self->maxCapture > *it->value->edge->captureScore) {
                    *it->value->edge->captureScore = self->captured + self->maxCapture;
                }
            }
        }
        if (self->converted) {
            for (it = self->path.head.next; it != end; it = it->next) {
                if (self->converted + self->maxConversion > *it->value->edge->conversionScore) {
                    *it->value->edge->conversionScore = self->converted + self->maxConversion;
                }
            }
        }
    }

    for (axis = 0; axis < 3; axis++) {
        for (row = 0; row < 4; row++) {
            ClearBoardBorderList(&self->rows[axis][row]);
        }
    }
    ResetSpans(self);
    return 0;
}
}
