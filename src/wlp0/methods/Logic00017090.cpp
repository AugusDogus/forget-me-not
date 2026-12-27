#include "game/List.h"
#include "game/Memory.h"

struct BoardPoint {
    s16 axis[3];
};

struct BoardVertex {
    BoardPoint* point;
};

struct Triangle;

struct Edge {
    u32* state;
    u32* display;
    BoardVertex* start;
    BoardVertex* end;
    Triangle* first;
    Triangle* second;
    u8 field18[0x10];
    bool* changed;
    u8 field2C[4];
    u8* value;
    u8* weight;
};

struct Triangle {
    u32* owner;
    u32* display;
    Edge* edges[3];
    bool* visited;
};

struct Interval {
    u8 data[0x14];
    s32 min;
    s32 max;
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
    bool player;
    bool simulate;
    u8 field02[6];
    IntrusiveList<PathNode> path;
    u8 field34[0x9DC];
    IntrusiveList<Interval> ranges[3][7];
    u8 fieldDAC[0x19C0];
    BoardHistory history;
    bool testing;
    BoardSnapshot snapshot;
    u32 scores[2];
    u32 captured;
    u32 converted;
    u32 maxValue;
    u32 maxWeight;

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
    snapshot.player = player;
    snapshot.firstScore = scores[0];
    snapshot.secondScore = scores[1];
    memcpy(snapshot.edges, boardEdgeFlags, sizeof(snapshot.edges));
    memcpy(snapshot.triangles, boardTriangleOwners, sizeof(snapshot.triangles));
    ClearBoardTriangleVisitFlags();
    history.Push(snapshot);
}

void Board::Restore() {
    snapshot = history.Pop();
    player = snapshot.player;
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

struct IntervalList : IntrusiveList<Interval> {
    IntervalList();
};

IntervalList::IntervalList() {}

template <int Player> inline void Board::Visit(Triangle* cell, Edge*& edge) {
    if (edge->first != cell) {
        Capture<Player>(edge->first);
    }
    if (edge->second != cell) {
        Capture<Player>(edge->second);
    }
    if (edge->first && edge->second && *edge->first->owner == Player &&
        *edge->second->owner == Player) {
        *edge->state = 8 | Player;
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
    if (*cell->owner == 0 && (*cell->edges[0]->state & mask) == mask &&
        (*cell->edges[1]->state & mask) == mask && (*cell->edges[2]->state & mask) == mask) {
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
    if (simulate && *edge->state != (12 | Player)) {
        *edge->changed = true;
    }

    if (*edge->state == (4 | Player)) {
        *edge->state = 8 | Player;
    } else if (*edge->state == (4 | (3 - Player))) {
        *edge->state = 8 | Player;
        if (!simulate) {
            *edge->display = 16 | Player;
        } else {
            if (*edge->weight > maxWeight) {
                maxWeight = *edge->weight;
            }
            if (*edge->value > maxValue) {
                maxValue = *edge->value;
            }
            ++converted;
        }
    } else {
        *edge->state |= 8 | Player;
    }
}

template <int Axis, int Along, int Group> s32 Board::Check(Edge* edge) {
    BoardPoint* start = edge->start->point;
    BoardPoint* end = edge->end->point;
    s32 row = start->axis[Axis] + 3;
    ListNode<Interval>* tail = &ranges[Group][row].tail;
    for (ListNode<Interval>* node = ranges[Group][row].head.next; node != tail; node = node->next) {
        Interval* range = node->value;
        if (start->axis[Along] <= range->max && start->axis[Along] >= range->min &&
            end->axis[Along] <= range->max && end->axis[Along] >= range->min) {
            if (player) {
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

extern "C" {
s32 FindBoardLoop(Board*, Edge*);
void ClearBoardEdgeList(IntrusiveList<PathNode>*);
void ResetBoardEdgePool(void*);
void ResolveBoardCapture(Board*);
}

inline void Board::CompletePath() {
    ListNode<PathNode>* node = path.head.next;
    ListNode<PathNode>* tail = &path.tail;
    for (; node != tail; node = node->next) {
        if (player) {
            *node->value->edge->state |= 13;
        } else {
            *node->value->edge->state |= 14;
        }
    }
    ResolveBoardCapture(this);
    ClearBoardEdgeList(&path);
    ResetBoardEdgePool(field34);
}

s32 Board::Preview(Edge* edge, bool first) {
    simulate = true;
    Save();
    if (*edge->state) {
        return -1;
    }
    player = first;
    if (player) {
        *edge->state = 5;
    } else {
        *edge->state = 6;
    }

    if (!FindBoardLoop(this, edge)) {
        ClearBoardEdgeList(&path);
        ResetBoardEdgePool(field34);
        return 0;
    }
    CompletePath();
    return 1;
}

s32 Board::Test(Edge* edge, bool first) {
    Save();
    player = first;
    if (!edge) {
        return -1;
    }
    if (player) {
        *edge->state = 5;
    } else {
        *edge->state = 6;
    }

    testing = true;
    if (!FindBoardLoop(this, edge)) {
        ClearBoardEdgeList(&path);
        ResetBoardEdgePool(field34);
        testing = false;
        return 0;
    }
    testing = false;
    CompletePath();
    return 1;
}
