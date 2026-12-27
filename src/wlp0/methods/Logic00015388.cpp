#include "game/Memory.h"
#include "game/Field.h"
#include "dolphin/os.h"
#include "wlp0/BoardSearch.h"

static inline const BoardPoint& Position(const BoardVertex* vertex) {
    return *vertex->point;
}

static inline void ReportLine(const char* format, BoardEdge* line) {
    OSReport(format, Position(line->first).x, Position(line->first).y,
             Position(line->second).x, Position(line->second).y);
}

static inline void ResetOuterNodes(Board* self) {
    self->outerPool.cursor = 0;
    for (s32 i = 0; i < 90; i++) {
        DetachBoardEdgeLink(&self->outerPool[i]);
        self->outerPool.links[i].used = 0;
        self->outerPool.links[i].edge = NULL;
    }
}

extern "C" {
void TraceBoardBorderEdge(Board* self, BoardEdge* line, BoardTriangle* from, u8 red) {
    ReportLine("Search Line: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n", line);
    if (*line->marks[0]) {
        return;
    }
    *line->marks[0] = 1;
    s32 i;
    if (red) {
        if (*line->flags == 9) {
            BoardTriangle* face = line->faces[0] == from ? line->faces[1] : line->faces[0];
            TraceBoardBorderFace(self, face, line, red);
        } else if (*line->flags == 13) {
            *line->display |= 4;
            *line->marks[1] = 0;
            ReportLine("Red Border: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n", line);
        } else if ((*line->flags & 3) == 3) {
            EdgeLink* node = self->innerPool.Allocate();
            node->edge = line;
            AppendBoardEdgeLink(&self->inner, node);
            ReportLine("Red Border: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n", line);
            BoardTriangle* face = line->faces[0] == from ? line->faces[1] : line->faces[0];
            if (CheckOpponentEnclosureAtFace(self, face, line, red)) {
                ListNode<EdgeLink>* it;
                *line->marks[1] = 1;
                ListNode<EdgeLink>* end = &self->outer.tail;
                s32 count = 0;
                for (it = self->outer.Begin(); it != end; it = it->next) {
                    count++;
                }
                BoardEdge** shared = new ("BoardGame.cpp", 280) BoardEdge*[count];
                s32 index = 0;
                for (it = self->outer.Begin(); it != end; it = it->next) {
                    shared[index] = it->value->edge;
                    *shared[index]->marks[0] = 1;
                    *shared[index]->marks[1] = 1;
                    index++;
                }
                ClearBoardEdgeList(&self->outer);
                ResetOuterNodes(self);
                for (i = 0; i < count; i++) {
                    ReportLine("Share Line: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n", shared[i]);
                    if (*shared[i]->faces[0]->owner == 1) {
                        TraceBoardBorderFace(self, shared[i]->faces[0], shared[i], red);
                    } else if (*shared[i]->faces[1]->owner == 1) {
                        TraceBoardBorderFace(self, shared[i]->faces[1], shared[i], red);
                    }
                }
                delete[] shared;
                ListNode<EdgeLink>* last = self->inner.tail.prev;
                DetachBoardEdgeLink(last);
                EdgeLink* removed = last->value;
                removed->edge = NULL;
                removed->used = 0;
            } else {
                *line->marks[1] = 0;
                ListNode<EdgeLink>* it = self->outer.Begin();
                ListNode<EdgeLink>* end = &self->outer.tail;
                for (; it != end; it = it->next) {
                    *it->value->edge->marks[0] = 1;
                    *it->value->edge->marks[1] = 0;
                    *it->value->edge->display |= 4;
                }
                ClearBoardEdgeList(&self->outer);
                ResetOuterNodes(self);
                ListNode<EdgeLink>* last = self->inner.tail.prev;
                *last->value->edge->display |= 4;
                DetachBoardEdgeLink(last);
                EdgeLink* removed = last->value;
                removed->edge = NULL;
                removed->used = 0;
            }
        }
    } else {
        if (*line->flags == 10) {
            BoardTriangle* face = line->faces[0] == from ? line->faces[1] : line->faces[0];
            TraceBoardBorderFace(self, face, line, red);
        } else if (*line->flags == 14) {
            *line->display |= 4;
            *line->marks[1] = 0;
            ReportLine("Blue Border: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n", line);
        } else if ((*line->flags & 3) == 3) {
            EdgeLink* node = self->innerPool.Allocate();
            node->edge = line;
            AppendBoardEdgeLink(&self->inner, node);
            ReportLine("Blue Border: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n", line);
            BoardTriangle* face = line->faces[0] == from ? line->faces[1] : line->faces[0];
            if (CheckOpponentEnclosureAtFace(self, face, line, red)) {
                ListNode<EdgeLink>* it;
                *line->marks[1] = 1;
                ListNode<EdgeLink>* end = &self->outer.tail;
                s32 count = 0;
                for (it = self->outer.Begin(); it != end; it = it->next) {
                    count++;
                }
                BoardEdge** shared = new ("BoardGame.cpp", 375) BoardEdge*[count];
                s32 index = 0;
                for (it = self->outer.Begin(); it != end; it = it->next) {
                    shared[index] = it->value->edge;
                    *shared[index]->marks[0] = 1;
                    *shared[index]->marks[1] = 1;
                    index++;
                }
                ClearBoardEdgeList(&self->outer);
                ResetOuterNodes(self);
                for (i = 0; i < count; i++) {
                    ReportLine("Share Line: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n", shared[i]);
                    if (*shared[i]->faces[0]->owner == 2) {
                        TraceBoardBorderFace(self, shared[i]->faces[0], shared[i], red);
                    } else if (*shared[i]->faces[1]->owner == 2) {
                        TraceBoardBorderFace(self, shared[i]->faces[1], shared[i], red);
                    }
                }
                delete[] shared;
                ListNode<EdgeLink>* last = self->inner.tail.prev;
                DetachBoardEdgeLink(last);
                EdgeLink* removed = last->value;
                removed->edge = NULL;
                removed->used = 0;
            } else {
                *line->marks[1] = 0;
                ListNode<EdgeLink>* it = self->outer.Begin();
                ListNode<EdgeLink>* end = &self->outer.tail;
                for (; it != end; it = it->next) {
                    *it->value->edge->marks[0] = 1;
                    *it->value->edge->marks[1] = 0;
                    *it->value->edge->display |= 4;
                }
                ClearBoardEdgeList(&self->outer);
                ResetOuterNodes(self);
                ListNode<EdgeLink>* last = self->inner.tail.prev;
                *last->value->edge->display |= 4;
                DetachBoardEdgeLink(last);
                EdgeLink* removed = last->value;
                removed->edge = NULL;
                removed->used = 0;
            }
        }
    }
}
}
