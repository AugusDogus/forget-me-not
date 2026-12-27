#include "game/List.h"
#include "game/Memory.h"

#ifdef AWL_HOST
#include "wlp0/BoardSearch.h"

typedef BoardEdge Edge;
typedef BoardTriangle Triangle;
typedef BorderLink Interval;
typedef EdgeLink PathNode;
#else
struct BoardPoint {
    s16 axis[3];
};

struct BoardVertex {
    BoardPoint* point;
};

struct Triangle;

struct Edge {
    u32* flags;
    u32* display;
    BoardVertex* first;
    BoardVertex* second;
    Triangle* faces[2];
    u8 field18[0x10];
    bool* changed;
    u8 field2C[4];
    u8* captureScore;
    u8* conversionScore;
};

struct Triangle {
    u32* owner;
    u32* display;
    Edge* edges[3];
    bool* visited;
};

struct Interval {
    u8 data[0x14];
    s32 first;
    s32 last;
};

struct PathNode {
    u8 data[0x14];
    Edge* edge;
};

struct BoardSnapshot {
    bool player;
    u32 firstScore;
    u32 secondScore;
    u32 edges[111];
    u32 triangles[66];
};

struct BoardHistory {
    BoardSnapshot* stack;
    s32 size;

    void Initialize(BoardSnapshot* buffer);
    BoardSnapshot Pop();
    void Push(BoardSnapshot state);
};

struct Board {
    bool red;
    bool simulate;
    u8 field02[6];
    IntrusiveList<PathNode> path;
    u8 pathPool[0x9DC];
    IntrusiveList<Interval> rows[3][7];
    u8 fieldDAC[0x19C0];
    BoardHistory history;
    bool testing;
    BoardSnapshot snapshot;
    u32 scores[2];
    u32 captured;
    u32 converted;
    u32 maxCapture;
    u32 maxConversion;

    void Save();
    void Restore();
    s32 Sort(s32* values, s32 count);
    template <int Player> s32 Capture(Triangle* cell);
    template <int Player> void Visit(Triangle* cell, Edge*& edge);
    template <int Axis, int Along, int Group> s32 Check(Edge* edge);
    template <int Player> void Mark(Edge* edge);
    void CompletePath();
    s32 Preview(Edge* edge, bool first);
    s32 Test(Edge* edge, bool first);
};
#endif

extern "C" {
extern u32 boardEdgeFlags[111];
extern u32 boardTriangleOwners[66];
void* memcpy(void*, const void*, size_t);
void ClearBoardTriangleVisitFlags();
}

void BoardHistory::Initialize(BoardSnapshot* buffer) {
    if (!buffer) {
        stack = new ("Stack.h", 39) BoardSnapshot[10];
    } else {
        stack = buffer;
    }
    size = 0;
}

void Board::Save() {
    snapshot.player = red;
    snapshot.firstScore = scores[0];
    snapshot.secondScore = scores[1];
    memcpy(snapshot.edges, boardEdgeFlags, sizeof(snapshot.edges));
    memcpy(snapshot.triangles, boardTriangleOwners, sizeof(snapshot.triangles));
    ClearBoardTriangleVisitFlags();
    history.Push(snapshot);
}

void Board::Restore() {
    snapshot = history.Pop();
    red = snapshot.player;
    scores[0] = snapshot.firstScore;
    scores[1] = snapshot.secondScore;
    memcpy(boardEdgeFlags, snapshot.edges, sizeof(snapshot.edges));
    memcpy(boardTriangleOwners, snapshot.triangles, sizeof(snapshot.triangles));
    ClearBoardTriangleVisitFlags();
}

BoardSnapshot BoardHistory::Pop() {
    --size;
    return stack[size];
}

void BoardHistory::Push(BoardSnapshot state) {
    stack[size] = state;
    ++size;
}

s32 Board::Sort(s32* values, s32 count) {
    for (s32 i = 1; i < count; ++i) {
        for (s32 j = 0; j < count - i; ++j) {
            if (values[j] > values[j + 1]) {
                s32 value = values[j];
                values[j] = values[j + 1];
                values[j + 1] = value;
            }
        }
    }
    return 0;
}

#ifndef AWL_HOST
struct IntervalList : IntrusiveList<Interval> {
    IntervalList();
};

IntervalList::IntervalList() {}
#endif

template <int Player> inline void Board::Visit(Triangle* cell, Edge*& edge) {
    if (edge->faces[0] != cell) {
        Capture<Player>(edge->faces[0]);
    }
    if (edge->faces[1] != cell) {
        Capture<Player>(edge->faces[1]);
    }
    if (edge->faces[0] && edge->faces[1] && *edge->faces[0]->owner == Player &&
        *edge->faces[1]->owner == Player) {
        *edge->flags = 8 | Player;
        if (!simulate) {
            *edge->display = 16 | Player;
        }
    }
}

template <int Player> s32 Board::Capture(Triangle* cell) {
    if (!cell) {
        return 0;
    }
    if (*cell->visited) {
        return 1;
    }
    if (*cell->owner == 3 - Player) {
        return 1;
    }
    *cell->visited = true;
    s32 y = Check<1, 0, 0>(cell->edges[0]);
    s32 z = Check<2, 0, 1>(cell->edges[1]);
    s32 x = Check<0, 1, 2>(cell->edges[2]);

    const u32 mask = 8 | Player;
    if (*cell->owner == 0 && (*cell->edges[0]->flags & mask) == mask &&
        (*cell->edges[1]->flags & mask) == mask && (*cell->edges[2]->flags & mask) == mask) {
        *cell->owner = Player;
        if (!simulate) {
            *cell->display = 16 | Player;
        } else {
            ++scores[Player - 1];
            ++captured;
        }
    }
    if (y) {
        Visit<Player>(cell, cell->edges[0]);
    }
    if (z) {
        Visit<Player>(cell, cell->edges[1]);
    }
    if (x) {
        Visit<Player>(cell, cell->edges[2]);
    }
    return 0;
}

template s32 Board::Capture<1>(Triangle*);
template s32 Board::Capture<2>(Triangle*);

template <int Player> inline void Board::Mark(Edge* edge) {
    if (simulate && *edge->flags != (12 | Player)) {
        *edge->changed = true;
    }

    if (*edge->flags == (4 | Player)) {
        *edge->flags = 8 | Player;
    } else if (*edge->flags == (4 | (3 - Player))) {
        *edge->flags = 8 | Player;
        if (!simulate) {
            *edge->display = 16 | Player;
        } else {
            if (*edge->conversionScore > maxConversion) {
                maxConversion = *edge->conversionScore;
            }
            if (*edge->captureScore > maxCapture) {
                maxCapture = *edge->captureScore;
            }
            ++converted;
        }
    } else {
        *edge->flags |= 8 | Player;
    }
}

#ifdef AWL_HOST
static inline s16 Coordinate(const BoardPoint* point, int axis) {
    return axis == 0 ? point->q : axis == 1 ? point->r : point->s;
}
#endif

template <int Axis, int Along, int Group> s32 Board::Check(Edge* edge) {
    BoardPoint* start = edge->first->point;
    BoardPoint* end = edge->second->point;
#ifdef AWL_HOST
    s32 row = Coordinate(start, Axis) + 3;
#else
    s32 row = start->axis[Axis] + 3;
#endif
    ListNode<Interval>* tail = &rows[Group][row].tail;
    for (ListNode<Interval>* node = rows[Group][row].head.next; node != tail; node = node->next) {
        Interval* range = node->value;
#ifdef AWL_HOST
        if (Coordinate(start, Along) <= range->last && Coordinate(start, Along) >= range->first &&
            Coordinate(end, Along) <= range->last && Coordinate(end, Along) >= range->first) {
#else
        if (start->axis[Along] <= range->last && start->axis[Along] >= range->first &&
            end->axis[Along] <= range->last && end->axis[Along] >= range->first) {
#endif
            if (red) {
                Mark<1>(edge);
            } else {
                Mark<2>(edge);
            }
            return 1;
        }
    }
    return 0;
}

template s32 Board::Check<0, 1, 2>(Edge*);
template s32 Board::Check<1, 0, 0>(Edge*);
template s32 Board::Check<2, 0, 1>(Edge*);

#ifndef AWL_HOST
extern "C" {
s32 FindBoardLoop(Board*, Edge*);
void ClearBoardEdgeList(IntrusiveList<PathNode>*);
void ResetBoardEdgePool(void*);
void ResolveBoardCapture(Board*);
}
#endif

inline void Board::CompletePath() {
    ListNode<PathNode>* node = path.head.next;
    ListNode<PathNode>* tail = &path.tail;
    for (; node != tail; node = node->next) {
        if (red) {
            *node->value->edge->flags |= 13;
        } else {
            *node->value->edge->flags |= 14;
        }
    }
    ResolveBoardCapture(this);
    ClearBoardEdgeList(&path);
    ResetBoardEdgePool(&pathPool);
}

s32 Board::Preview(Edge* edge, bool first) {
    simulate = true;
    Save();
    if (*edge->flags) {
        return -1;
    }
    red = first;
    if (red) {
        *edge->flags = 5;
    } else {
        *edge->flags = 6;
    }

    if (!FindBoardLoop(this, edge)) {
        ClearBoardEdgeList(&path);
        ResetBoardEdgePool(&pathPool);
        return 0;
    }
    CompletePath();
    return 1;
}

s32 Board::Test(Edge* edge, bool first) {
    Save();
    red = first;
    if (!edge) {
        return -1;
    }
    if (red) {
        *edge->flags = 5;
    } else {
        *edge->flags = 6;
    }

    testing = true;
    if (!FindBoardLoop(this, edge)) {
        ClearBoardEdgeList(&path);
        ResetBoardEdgePool(&pathPool);
        testing = false;
        return 0;
    }
    testing = false;
    CompletePath();
    return 1;
}
