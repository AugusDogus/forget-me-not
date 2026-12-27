#include "dolphin/os.h"
#include "wlp0/BoardSearch.h"

extern "C" void TraceBoardBorderFace(Board* self, BoardTriangle* face, BoardEdge* from, u8 red) {
    if (face == NULL || *face->visited) {
        return;
    }
    *face->visited = 1;
    if (face->edges[0] != from) {
        TraceBoardBorderEdge(self, face->edges[0], face, red);
    }
    if (face->edges[1] != from) {
        TraceBoardBorderEdge(self, face->edges[1], face, red);
    }
    if (face->edges[2] != from) {
        TraceBoardBorderEdge(self, face->edges[2], face, red);
    }
}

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

static inline s32 CheckOtherFace(Board* self, BoardEdge* line, BoardTriangle* from, u8 red) {
    *line->marks[1] = CheckOpponentEnclosureAtFace(
        self, line->faces[0] == from ? line->faces[1] : line->faces[0], line, red);
    return *line->marks[1];
}

static inline void AddSharedEdge(Board* self, BoardEdge* line) {
    EdgeLink* node = self->outerPool.Allocate();
    ReportLine("Add Share Line: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n", line);
    node->edge = line;
    AppendBoardEdgeLink(&self->outer, node);
}

extern "C" s32 CheckOpponentEnclosureAtEdge(Board* self, BoardEdge* line, BoardTriangle* from, u8 red) {
    ReportLine("SearchOppEnvelop: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n", line);
    if (*line->marks[0]) {
        return *line->marks[1];
    }
    *line->marks[0] = 1;
    *line->marks[1] = 1;
    if (red) {
        if (*line->flags == 10) {
            return CheckOtherFace(self, line, from, red);
        }
        if (*line->flags == 14) {
            *line->marks[1] = 0;
            ListNode<EdgeLink>* end = &self->outer.tail;
            for (ListNode<EdgeLink>* it = self->outer.head.next; it != end; it = it->next) {
                ReportLine("Share Border Lines: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n",
                           it->value->edge);
                *it->value->edge->marks[0] = 1;
                *it->value->edge->marks[1] = 0;
                *it->value->edge->display |= 4;
            }
            ClearBoardEdgeList(&self->outer);
            ResetOuterNodes(self);
            return 0;
        }
        if ((*line->flags & 3) == 3) {
            AddSharedEdge(self, line);
            return 1;
        }
    } else {
        if (*line->flags == 9) {
            return CheckOtherFace(self, line, from, red);
        }
        if (*line->flags == 13) {
            *line->marks[1] = 0;
            ListNode<EdgeLink>* end = &self->outer.tail;
            for (ListNode<EdgeLink>* it = self->outer.head.next; it != end; it = it->next) {
                ReportLine("Share Border Lines: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n",
                           it->value->edge);
                *it->value->edge->marks[0] = 1;
                *it->value->edge->marks[1] = 0;
                *it->value->edge->display |= 4;
            }
            ClearBoardEdgeList(&self->outer);
            ResetOuterNodes(self);
            return 0;
        }
        if ((*line->flags & 3) == 3) {
            AddSharedEdge(self, line);
            return 1;
        }
    }
    // The opponent search expects an interior, border or shared line. Other types
    // leave r3 from the first OSReport call. The caller tests it only for zero.
#ifdef AWL_HOST
    // OSReport returns with vprintf's nonzero character count in r3.
    return 1;
#endif
}
