#ifndef WLP0_BOARD_SEARCH_H
#define WLP0_BOARD_SEARCH_H

#include "game/List.h"
#include "game/Singleton.h"
#include "wlp0/states/MiniStates8037E2B8.h"

struct BoardPoint {
    s16 q, r, s;
    f32 x, y;
};

struct BoardEdge;

struct BoardVertex {
    BoardPoint* point;
    u8 count;
    BoardEdge* edges[6];
};

struct BoardTriangle {
    u32* owner;
    u32* display;
    BoardEdge* edges[3];
    u8* visited;
};

// ConnectBoardEdges binds each edge to its entries in the board's parallel arrays.
struct BoardEdge {
    u32* flags;
    u32* display;
    BoardVertex* first;
    BoardVertex* second;
    BoardTriangle* faces[2];
    u8* marks[4];
    u8* changed;
    u8* result;
    u8* captureScore;
    u8* conversionScore;
    u8* moveScore;
    u8* pairScore;
    u8* pathLength;
    u8* counterScore;
    u8* counterPairScore;
    u8* group;
    u8 weight;
    u16* weightedScore;
};

struct EdgeLink : ListNode<EdgeLink> {
    EdgeLink();
    virtual ~EdgeLink();
    BoardEdge* edge;
    u8 used;

    static void Reset(EdgeLink* links, s32 i) {
        links[i].Detach();
        links[i].used = 0;
        links[i].edge = NULL;
    }
};

struct EdgeList : IntrusiveList<EdgeLink> {
    virtual ~EdgeList();

    ListNode<EdgeLink>* Begin() {
        return head.next;
    }

    ListNode<EdgeLink>* End() {
        return &tail;
    }
};

// A captured span stores its two endpoint coordinates in one axial row.
struct BorderLink : ListNode<BorderLink> {
    BorderLink();
    virtual ~BorderLink();
    s32 first;
    s32 last;
    u8 used;

    static void Reset(BorderLink* links, s32 i) {
        links[i].Detach();
        links[i].used = 0;
        links[i].first = 0;
        links[i].last = 0;
    }
};

struct BorderList : IntrusiveList<BorderLink> {
    BorderList();
    virtual ~BorderList();
};

template <class T, int Count> struct LinkPool {
    T links[Count];
    s32 cursor;

    LinkPool() {
        Clear();
    }

    T& operator[](s32 index) {
        return links[index];
    }

    T* Allocate() {
        s32 index;
        s32 wraps = 0;
        while (links[index = cursor].used) {
            if (index < Count - 1) {
                ++cursor;
            } else {
                if (wraps > 0) {
                    return NULL;
                }
                cursor = 0;
                ++wraps;
            }
        }
        T* result = &links[index];
        ++cursor;
        links[index].used = 1;
        return result;
    }

    void Clear() {
        cursor = 0;
        for (s32 i = 0; i < Count; ++i) {
            T::Reset(links, i);
        }
    }
};

typedef LinkPool<EdgeLink, 90> EdgePool;

struct BoardLoop {
    BoardEdge* origin;
    BoardVertex* start;
    BoardVertex* end;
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
#ifdef AWL_HOST
    void Initialize(BoardSnapshot* buffer);
    BoardSnapshot Pop();
    void Push(BoardSnapshot state);
#endif
};

struct Board;
extern Board* gBoardGame;

struct Board : Singleton<Board, &gBoardGame> {
    Board();
    bool red;
    bool simulate;
    s32 turns;
    EdgeList path;
    EdgePool pathPool;
    BorderList rows[3][7]; // Fixed r, s and q, respectively.
    LinkPool<BorderLink, 45> borderPool;
    BoardLoop loop;
    EdgeList inner, outer;
    EdgePool innerPool, outerPool;
    BoardHistory history;
    bool testing;
    BoardSnapshot snapshot;
    u32 scores[2];
    u32 captured;
    u32 converted;
    u32 maxCapture;
    u32 maxConversion;

#ifdef AWL_HOST
    ~Board();
    void Save();
    void Restore();
    s32 Sort(s32* values, s32 count);
    template <int Player> s32 Capture(BoardTriangle* cell);
    template <int Player> void Visit(BoardTriangle* cell, BoardEdge*& edge);
    template <int Axis, int Along, int Group> s32 Check(BoardEdge* edge);
    template <int Player> void Mark(BoardEdge* edge);
    void CompletePath();
    s32 Preview(BoardEdge* edge, bool first);
    s32 Test(BoardEdge* edge, bool first);
#endif
};

struct BoardMove : ListNode<BoardMove> {
    BoardMove();
    virtual ~BoardMove();
    BoardEdge* edge;
    u32 flags;
    u8 captureScore, conversionScore, used;

    void Reset() {
        Reset(this, 0);
    }

    static void Reset(BoardMove* entries, s32 i) {
        entries[i].Detach();
        entries[i].used = 0;
        entries[i].edge = NULL;
        entries[i].conversionScore = 0;
        entries[i].flags = 0;
        entries[i].captureScore = 0;
    }
};

struct BoardPair : ListNode<BoardPair> {
    BoardPair();
    virtual ~BoardPair();
    BoardEdge* first;
    BoardEdge* second;
    u32 flags;
    u8 captureScore, conversionScore, used;

    void Reset() {
        Reset(this, 0);
    }

    static void Reset(BoardPair* entries, s32 i) {
        entries[i].Detach();
        entries[i].used = 0;
        entries[i].second = NULL;
        entries[i].first = NULL;
        entries[i].conversionScore = 0;
        entries[i].flags = 0;
        entries[i].captureScore = 0;
    }
};

template <class T> struct MoveList : IntrusiveList<T> {
    ListNode<T>* Begin() {
        return this->head.next;
    }

    ListNode<T>* End() {
        return &this->tail;
    }

#ifdef AWL_HOST
    virtual ~MoveList() {}
#else
    virtual ~MoveList();
#endif
    u32 count;
    u32 field30;

    void Clear() {
        this->ClearLinks();
        count = 0;
    }
};

template <class T, int Count> struct SearchResults {
    MoveList<T> list;
    LinkPool<T, Count> pool;
    u32 maximum;

    void Append(T* move) {
        if (maximum < move->captureScore) {
            maximum = move->captureScore;
        }
        list.Append(move);
        ++list.count;
    }
};

struct BoardSearch;
extern BoardSearch* gBoardSearch;

// State table callbacks receive the task through its dispatch prefix.
struct BoardSearchState : MiniStates8037E2B8 {
    s32 previous;
    u8 groupWeights[18];
    BoardEdge* selected;
    s32 progress[8];
    u8 field8C;
    bool red;
    u32 longest;
    u32 depth;

    // The first result set holds this player's moves and the second holds replies.
    SearchResults<BoardMove, 90> moves[2];
    SearchResults<BoardPair, 8100> pairs[2];
    MoveList<BoardPair> pairsC;
    LinkPool<BoardPair, 8100> pairPoolC;
    LinkPool<BoardMove, 90> temporary;
    MoveList<BoardMove> listA, listB, listC, listD, pending;
};

extern "C" {
extern BoardEdge boardEdges[3][37];
extern BoardTriangle boardTriangles[6][11];
BoardEdge* GetBoardEdge(Board*, s32, s32);
BoardEdge* GetUnclaimedBoardEdge(Board*, s32, s32);
void ResetBoardGame(Board*);
void ClearBoardEdgeMarkLayer(s32);
void ClearBoardTriangleVisitFlags();
void ResetBoardEdgePool(EdgePool*);
void DetachBoardEdgeLink(ListNode<EdgeLink>*);
void ClearBoardEdgeList(EdgeList*);
void AppendBoardEdgeLink(EdgeList*, EdgeLink*);
void ClearBoardBorderList(BorderList*);
s32 FindBoardLoop(Board*, BoardEdge*);
s32 TraceBoardLoop(Board*, BoardEdge*, BoardVertex*);
s32 ResolveBoardCapture(Board*);
void TraceBoardBorderFace(Board*, BoardTriangle*, BoardEdge*, u8);
void TraceBoardBorderEdge(Board*, BoardEdge*, BoardTriangle*, u8);
s32 CheckOpponentEnclosureAtFace(Board*, BoardTriangle*, BoardEdge*, u8);
s32 CheckOpponentEnclosureAtEdge(Board*, BoardEdge*, BoardTriangle*, u8);
s32 PlayBoardMove(Board*, BoardEdge*, bool);
s32 SimulateBoardEdgePlacement(Board*, BoardEdge*, bool);
void UndoSimulatedBoardMove(Board*);
void ClearBoardEdgeChangeFlags();
void ClearBoardEdgeConversionScores();
void UpdateBoardEdgeWeights(BoardSearchState*);
bool SearchSingleBoardMoves(BoardSearchState*, BoardEdge*, bool);
bool SearchBoardMovePairs(BoardSearchState*, BoardEdge*, bool);
void DetachBoardMoveNode(BoardMove*);
void AppendBoardMove(IntrusiveList<BoardMove>*, BoardMove*);
void ChooseBestBoardMove(BoardSearchState*);
bool CollectBoardLoopMoves(BoardSearchState*, BoardEdge*, BoardVertex*, bool);
bool CollectBoardPairCompletions(BoardSearchState*, BoardEdge*, BoardVertex*, bool);
}

#endif
