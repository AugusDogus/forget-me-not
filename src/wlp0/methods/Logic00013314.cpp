#include "wlp0/BoardSearch.h"

extern "C" {
BoardPoint lbl_1_bss_30[37];
s32 boardVertexIndices[64];
BoardVertex boardVertices[37];
BoardEdge boardEdges[3][37];
BoardTriangle boardTriangles[6][11];
u8 lbl_1_bss_3478[6][11];
u32 boardTriangleOwners[6][11];
u32 lbl_1_bss_35C4[6][11];
u32 boardEdgeFlags[3][37];
u32 lbl_1_bss_3888[3][37];
u8 lbl_1_bss_3A44[3][37];
u8 lbl_1_bss_3AB4[3][37];
u8 boardEdgeMarkLayers[4][3][37];
u8 lbl_1_bss_3CE0[3][37];
u8 lbl_1_bss_3D50[3][37];
u8 lbl_1_bss_3DC0[3][37];
u8 lbl_1_bss_3E30[3][37];
u8 lbl_1_bss_3EA0[3][37];
u8 lbl_1_bss_3F10[3][37];
u8 lbl_1_bss_3F80[3][37];
u8 lbl_1_bss_3FF0[3][37];
u16 lbl_1_bss_4060[3][37];
}

static const u8 groups[3][30] = {
    {13, 13, 13, 12, 5, 5, 8, 12, 3,  2, 3, 8, 12, 3,  1,
     1,  4,  9,  11, 4, 2, 4, 9,  11, 6, 6, 9, 16, 16, 16},
    {14, 7, 7, 8, 14, 5,  3,  3, 8, 14, 5,  2,  1,  3,  8,
     11, 4, 1, 2, 6,  17, 11, 4, 4, 6,  17, 11, 10, 10, 17},
    {7,  7, 7, 18, 12, 3, 3,  5, 18, 12, 3, 1,  2,  5,  18,
     15, 6, 2, 1,  4,  9, 15, 6, 4,  4,  9, 15, 10, 10, 10},
};

extern "C" void InitializeBoardVertices() {
    s32 count = 0;
    s32 row = 0;
    BoardPoint* point = lbl_1_bss_30;
    BoardVertex* vertex = boardVertices;
    s32* indices = boardVertexIndices;
    s32 width;
    s32 i;
    for (width = 4; width <= 7; ++width, indices += 8, ++row) {
        for (i = 0; i < width; ++i) {
            point->q = i + 4 - width;
            point->r = width - 7;
            point->s = 3 - i;
            point->x = -192.0f + (32.0f * (3 - row) + 2.0f * (32.0f * i));
            point->y = -152.0f + 56.0f * row;
            vertex->point = point;
            indices[i + 1] = count;
            ++count;
            ++vertex;
            ++point;
        }
    }
    for (width = 6; width > 3; --width, indices += 8, ++row) {
        for (i = 0; i < width; ++i) {
            point->q = i - 3;
            point->r = 7 - width;
            point->s = width - i - 4;
            point->x = -192.0f + (32.0f * (row - 3) + 2.0f * (32.0f * i));
            point->y = -152.0f + 56.0f * row;
            vertex->point = point;
            indices[i + 1] = count;
            ++count;
            ++vertex;
            ++point;
        }
    }
}

template <int dir> static inline void ConnectEdge(s32 center, s32 neighbor) {
    if (neighbor != -1) {
        boardEdges[dir][center].first = &boardVertices[center];
        boardVertices[center].edges[boardVertices[center].count] = &boardEdges[dir][center];
        ++boardVertices[center].count;
        boardEdges[dir][center].second = &boardVertices[neighbor];
        boardVertices[neighbor].edges[boardVertices[neighbor].count] = &boardEdges[dir][center];
        ++boardVertices[neighbor].count;
    }
}

extern "C" void ConnectBoardEdges() {
    s32 dir, i;
    s32 row = 0;
    for (dir = 0; dir < 3; ++dir) {
        for (i = 0; i < 37; ++i) {
            for (s32 j = 0; j < 4; ++j) {
                boardEdges[dir][i].marks[j] = &boardEdgeMarkLayers[j][dir][i];
            }
            boardEdges[dir][i].flags = &boardEdgeFlags[dir][i];
            boardEdges[dir][i].display = &lbl_1_bss_3888[dir][i];
            boardEdges[dir][i].changed = &lbl_1_bss_3A44[dir][i];
            boardEdges[dir][i].result = &lbl_1_bss_3AB4[dir][i];
            boardEdges[dir][i].captureScore = &lbl_1_bss_3CE0[dir][i];
            boardEdges[dir][i].conversionScore = &lbl_1_bss_3D50[dir][i];
            boardEdges[dir][i].moveScore = &lbl_1_bss_3DC0[dir][i];
            boardEdges[dir][i].pairScore = &lbl_1_bss_3E30[dir][i];
            boardEdges[dir][i].pathLength = &lbl_1_bss_3EA0[dir][i];
            boardEdges[dir][i].counterScore = &lbl_1_bss_3F10[dir][i];
            boardEdges[dir][i].counterPairScore = &lbl_1_bss_3F80[dir][i];
            boardEdges[dir][i].group = &lbl_1_bss_3FF0[dir][i];
            boardEdges[dir][i].weightedScore = &lbl_1_bss_4060[dir][i];
        }
    }

    // The seven rows have 4, 5, 6, 7, 6, 5 and 4 vertices.
    for (s32 width = 4; width <= 6; ++width, ++row) {
        for (i = 0; i < width; ++i) {
            const s32* line = &boardVertexIndices[row * 8];
            s32 side = line[i];
            s32 center = line[i + 1];
            s32 left = line[i + 9];
            s32 right = line[i + 10];
            ConnectEdge<0>(center, side);
            ConnectEdge<1>(center, left);
            ConnectEdge<2>(center, right);
        }
    }
    for (s32 width = 7; width > 3; --width, ++row) {
        for (i = 0; i < width; ++i) {
            const s32* line = &boardVertexIndices[row * 8];
            s32 side = line[i + 2];
            s32 center = line[i + 1];
            s32 left = line[i + 8];
            s32 right = line[i + 9];
            ConnectEdge<0>(center, side);
            ConnectEdge<1>(center, left);
            ConnectEdge<2>(center, right);
        }
    }

    for (dir = 0; dir < 3; ++dir) {
        s32 index = 0;
        for (i = 0; i < 37; ++i) {
            if (boardEdges[dir][i].first && boardEdges[dir][i].second) {
                *boardEdges[dir][i].group = groups[dir][index++];
            }
        }
    }
}

extern "C" void LinkBoardTriangles() {
    s32 row, col;
    for (row = 0; row < 6; ++row) {
        for (col = 0; col < 11; ++col) {
            boardTriangles[row][col].owner = &boardTriangleOwners[row][col];
            boardTriangles[row][col].display = &lbl_1_bss_35C4[row][col];
            boardTriangles[row][col].visited = &lbl_1_bss_3478[row][col];
        }
    }

    // Horizontal edges separate adjacent rows of triangles.
    for (s32 i = 0; i < 37; ++i) {
        if (boardEdges[0][i].first && boardEdges[0][i].second) {
            const BoardPoint* a = boardEdges[0][i].first->point;
            const BoardPoint* b = boardEdges[0][i].second->point;
            s32 q0 = a->q;
            s32 q1 = b->q;
            s32 q = q0 < q1 ? q0 : q1;
            row = a->r + 3;
            col = row + 2 * q + 3;
            if (row > 0) {
                boardTriangles[row - 1][col].edges[0] = &boardEdges[0][i];
                boardEdges[0][i].faces[0] = &boardTriangles[row - 1][col];
            }
            if (row < 6) {
                boardTriangles[row][col].edges[0] = &boardEdges[0][i];
                boardEdges[0][i].faces[1] = &boardTriangles[row][col];
            }
        }
    }

    // Diagonals separate columns. Each pass requires the previous sides to be linked.
    for (s32 i = 0; i < 37; ++i) {
        if (boardEdges[1][i].first && boardEdges[1][i].second) {
            const BoardPoint* a = boardEdges[1][i].first->point;
            const BoardPoint* b = boardEdges[1][i].second->point;
            s32 q = b->q;
            if (a->q < q) {
                q = a->q;
            }
            s32 r = b->r;
            if (a->r < r) {
                r = a->r;
            }
            row = r + 3;
            col = row + 2 * q + 4;
            if (col < 11 && boardTriangles[row][col].edges[0]) {
                boardEdges[1][i].faces[0] = &boardTriangles[row][col];
                boardTriangles[row][col].edges[1] = &boardEdges[1][i];
            }
            if (col > 0 && boardTriangles[row][col - 1].edges[0]) {
                boardTriangles[row][col - 1].edges[1] = &boardEdges[1][i];
                boardEdges[1][i].faces[1] = &boardTriangles[row][col - 1];
            }
        }
    }

    for (s32 i = 0; i < 37; ++i) {
        if (boardEdges[2][i].first && boardEdges[2][i].second) {
            const BoardPoint* a = boardEdges[2][i].first->point;
            const BoardPoint* b = boardEdges[2][i].second->point;
            s32 r = b->r;
            if (a->r < r) {
                r = a->r;
            }
            row = r + 3;
            col = row + 2 * a->q + 3;
            if (col < 11 && boardTriangles[row][col].edges[0] && boardTriangles[row][col].edges[1]) {
                boardEdges[2][i].faces[0] = &boardTriangles[row][col];
                boardTriangles[row][col].edges[2] = &boardEdges[2][i];
            }
            if (col > 0 && boardTriangles[row][col - 1].edges[0] &&
                boardTriangles[row][col - 1].edges[1]) {
                boardTriangles[row][col - 1].edges[2] = &boardEdges[2][i];
                boardEdges[2][i].faces[1] = &boardTriangles[row][col - 1];
            }
        }
    }
}
