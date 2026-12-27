#include "wlp0/BoardSearch.h"

extern "C" u8 BoardEdgesShareQRange(Board*, BoardEdge* a, BoardEdge* b) {
    const BoardPoint* startA = a->first->point;
    const BoardPoint* endA = a->second->point;
    const BoardPoint* startB = b->first->point;
    const BoardPoint* endB = b->second->point;

    s16 maxA = (s16)(startA->q > endA->q ? startA->q : endA->q);
    s16 minA = (s16)(startA->q > endA->q ? endA->q : startA->q);
    s16 maxB = (s16)(startB->q > endB->q ? startB->q : endB->q);
    s16 minB = (s16)(startB->q > endB->q ? endB->q : startB->q);

    if (maxA == maxB && minA == minB) {
        return 1;
    }
    return 0;
}

extern "C" u8 BoardEdgesShareRRange(Board*, BoardEdge* a, BoardEdge* b) {
    const BoardPoint* startA = a->first->point;
    const BoardPoint* endA = a->second->point;
    const BoardPoint* startB = b->first->point;
    const BoardPoint* endB = b->second->point;

    s16 maxA = (s16)(startA->r > endA->r ? startA->r : endA->r);
    s16 minA = (s16)(startA->r > endA->r ? endA->r : startA->r);
    s16 maxB = (s16)(startB->r > endB->r ? startB->r : endB->r);
    s16 minB = (s16)(startB->r > endB->r ? endB->r : startB->r);

    if (maxA == maxB && minA == minB) {
        return 1;
    }
    return 0;
}

extern "C" u8 BoardEdgesShareSRange(Board*, BoardEdge* a, BoardEdge* b) {
    const BoardPoint* startA = a->first->point;
    const BoardPoint* endA = a->second->point;
    const BoardPoint* startB = b->first->point;
    const BoardPoint* endB = b->second->point;

    s16 maxA = (s16)(startA->s > endA->s ? startA->s : endA->s);
    s16 minA = (s16)(startA->s > endA->s ? endA->s : startA->s);
    s16 maxB = (s16)(startB->s > endB->s ? startB->s : endB->s);
    s16 minB = (s16)(startB->s > endB->s ? endB->s : startB->s);

    if (maxA == maxB && minA == minB) {
        return 1;
    }
    return 0;
}

extern "C" BoardVertex* FindMatchingBoardEndpointByQ(Board*, BoardEdge* a, BoardEdge* b) {
    if (a->first == b->first || a->first == b->second) {
        return a->first;
    }
    if (a->second == b->first || a->second == b->second) {
        return a->second;
    }

    const BoardPoint* startA = a->first->point;
    const BoardPoint* endA = a->second->point;
    const BoardPoint* startB = b->first->point;
    const BoardPoint* endB = b->second->point;
    if (startA->q == startB->q || startA->q == endB->q) {
        return a->first;
    }
    if (endA->q == startB->q || endA->q == endB->q) {
        return a->second;
    }
    return NULL;
}

extern "C" BoardVertex* FindMatchingBoardEndpointByR(Board*, BoardEdge* a, BoardEdge* b) {
    if (a->first == b->first || a->first == b->second) {
        return a->first;
    }
    if (a->second == b->first || a->second == b->second) {
        return a->second;
    }

    const BoardPoint* startA = a->first->point;
    const BoardPoint* endA = a->second->point;
    const BoardPoint* startB = b->first->point;
    const BoardPoint* endB = b->second->point;
    if (startA->r == startB->r || startA->r == endB->r) {
        return a->first;
    }
    if (endA->r == startB->r || endA->r == endB->r) {
        return a->second;
    }
    return NULL;
}

extern "C" BoardVertex* FindMatchingBoardEndpointByS(Board*, BoardEdge* a, BoardEdge* b) {
    if (a->first == b->first || a->first == b->second) {
        return a->first;
    }
    if (a->second == b->first || a->second == b->second) {
        return a->second;
    }

    const BoardPoint* startA = a->first->point;
    const BoardPoint* endA = a->second->point;
    const BoardPoint* startB = b->first->point;
    const BoardPoint* endB = b->second->point;
    if (startA->s == startB->s || startA->s == endB->s) {
        return a->first;
    }
    if (endA->s == startB->s || endA->s == endB->s) {
        return a->second;
    }
    return NULL;
}
