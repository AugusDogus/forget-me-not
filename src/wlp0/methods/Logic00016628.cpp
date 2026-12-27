#include "wlp0/BoardSearch.h"

struct BoardRow {
    s32 count;
    s32 values[6];
};

extern "C" {
void* memset(void*, int, unsigned long);
u8 IsBoardEdgeAtFixedQ(Board*, const BoardEdge*);
u8 BoardEdgesShareQRange(Board*, BoardEdge*, BoardEdge*);
BoardVertex* FindMatchingBoardEndpointByQ(Board*, BoardEdge*, BoardEdge*);
u8 IsBoardEdgeAtFixedR(Board*, const BoardEdge*);
u8 BoardEdgesShareRRange(Board*, BoardEdge*, BoardEdge*);
BoardVertex* FindMatchingBoardEndpointByR(Board*, BoardEdge*, BoardEdge*);
u8 IsBoardEdgeAtFixedS(Board*, const BoardEdge*);
u8 BoardEdgesShareSRange(Board*, BoardEdge*, BoardEdge*);
BoardVertex* FindMatchingBoardEndpointByS(Board*, BoardEdge*, BoardEdge*);
s32 SortBoardSpanEndpoints(Board*, s32*, s32);
void AppendBoardSpan(BorderList*, BorderLink*);

s32 BuildBoardSpansByQ(Board* self) {
    ListNode<EdgeLink>* current;
    ListNode<EdgeLink>* start;
    ListNode<EdgeLink>* next;
    ListNode<EdgeLink>* end;
    BoardRow rows[7];
    memset(rows, 0, sizeof(rows));

    current = self->path.head.next;
    end = &self->path.tail;
    while (IsBoardEdgeAtFixedQ(self, current->value->edge)) {
        current = current->next;
    }
    start = current;
    next = current->next;
    for (;;) {
        while (IsBoardEdgeAtFixedQ(self, next->value->edge)) {
            next = next->next;
            if (next == end) {
                next = self->path.head.next;
            }
        }
        if (!BoardEdgesShareQRange(self, current->value->edge, next->value->edge)) {
            BoardVertex* vertex =
                FindMatchingBoardEndpointByQ(self, current->value->edge, next->value->edge);
            BoardRow* row = &rows[vertex->point->q + 3];
            row->values[row->count] = vertex->point->r;
            row->count++;
        }
        if (next == start) {
            break;
        }
        current = next;
        next = next->next;
        if (next == end) {
            next = self->path.head.next;
        }
    }
    for (s32 i = 0; i < 7; i++) {
        BorderList* list = &self->rows[2][i];
        ClearBoardBorderList(list);
        BoardRow* row = &rows[i];
        if (row->count > 0) {
            SortBoardSpanEndpoints(self, row->values, row->count);
            for (s32 j = 0; j < row->count; j += 2) {
                BorderLink* span = self->borderPool.Allocate();
                span->first = row->values[j];
                span->last = row->values[j + 1];
                AppendBoardSpan(list, span);
            }
        }
    }
    return 0;
}

s32 BuildBoardSpansByR(Board* self) {
    ListNode<EdgeLink>* current;
    ListNode<EdgeLink>* start;
    ListNode<EdgeLink>* next;
    ListNode<EdgeLink>* end;
    BoardRow rows[7];
    memset(rows, 0, sizeof(rows));

    current = self->path.head.next;
    end = &self->path.tail;
    while (IsBoardEdgeAtFixedR(self, current->value->edge)) {
        current = current->next;
    }
    start = current;
    next = current->next;
    for (;;) {
        while (IsBoardEdgeAtFixedR(self, next->value->edge)) {
            next = next->next;
            if (next == end) {
                next = self->path.head.next;
            }
        }
        if (!BoardEdgesShareRRange(self, current->value->edge, next->value->edge)) {
            BoardVertex* vertex =
                FindMatchingBoardEndpointByR(self, current->value->edge, next->value->edge);
            BoardRow* row = &rows[vertex->point->r + 3];
            row->values[row->count] = vertex->point->q;
            row->count++;
        }
        if (next == start) {
            break;
        }
        current = next;
        next = next->next;
        if (next == end) {
            next = self->path.head.next;
        }
    }
    for (s32 i = 0; i < 7; i++) {
        BorderList* list = &self->rows[0][i];
        ClearBoardBorderList(list);
        BoardRow* row = &rows[i];
        if (row->count > 0) {
            SortBoardSpanEndpoints(self, row->values, row->count);
            for (s32 j = 0; j < row->count; j += 2) {
                BorderLink* span = self->borderPool.Allocate();
                span->first = row->values[j];
                span->last = row->values[j + 1];
                AppendBoardSpan(list, span);
            }
        }
    }
    return 0;
}

s32 BuildBoardSpansByS(Board* self) {
    ListNode<EdgeLink>* current;
    ListNode<EdgeLink>* start;
    ListNode<EdgeLink>* next;
    ListNode<EdgeLink>* end;
    BoardRow rows[7];
    memset(rows, 0, sizeof(rows));

    current = self->path.head.next;
    end = &self->path.tail;
    while (IsBoardEdgeAtFixedS(self, current->value->edge)) {
        current = current->next;
    }
    start = current;
    next = current->next;
    for (;;) {
        while (IsBoardEdgeAtFixedS(self, next->value->edge)) {
            next = next->next;
            if (next == end) {
                next = self->path.head.next;
            }
        }
        if (!BoardEdgesShareSRange(self, current->value->edge, next->value->edge)) {
            BoardVertex* vertex =
                FindMatchingBoardEndpointByS(self, current->value->edge, next->value->edge);
            BoardRow* row = &rows[vertex->point->s + 3];
            row->values[row->count] = vertex->point->q;
            row->count++;
        }
        if (next == start) {
            break;
        }
        current = next;
        next = next->next;
        if (next == end) {
            next = self->path.head.next;
        }
    }
    for (s32 i = 0; i < 7; i++) {
        BorderList* list = &self->rows[1][i];
        ClearBoardBorderList(list);
        BoardRow* row = &rows[i];
        if (row->count > 0) {
            SortBoardSpanEndpoints(self, row->values, row->count);
            for (s32 j = 0; j < row->count; j += 2) {
                BorderLink* span = self->borderPool.Allocate();
                span->first = row->values[j];
                span->last = row->values[j + 1];
                AppendBoardSpan(list, span);
            }
        }
    }
    return 0;
}
}
