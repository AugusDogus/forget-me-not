#ifndef GAME_OBJECT_TREE_H
#define GAME_OBJECT_TREE_H

#include "dolphin/mtx.h"

struct ObjectPoint {
    u16 id;
    u16 field02;
    Mtx transform;
};

struct ObjectPosition {
    u16 id;
    u16 field02;
    Vec position;
};

struct ObjectNode {
    Vec bounds[2];
    ObjectNode* children[4];
    // Branch counts include all descendants. Only leaves store records.
    u32 count;
    union {
        ObjectPoint points[1];
        ObjectPosition positions[1];
    };

    void Relocate(u8* base);

    bool Leaf() const {
        return !children[0] && !children[1] && !children[2] && !children[3];
    }

    ObjectNode* Child(u32 index) const {
        switch (index) {
        case 0: return children[0];
        case 1: return children[1];
        case 2: return children[2];
        case 3: return children[3];
        default: return 0;
        }
    }

    const ObjectPoint* Point(u32 index) const {
        return points + index;
    }

    const ObjectPosition* Position(u32 index) const {
        return positions + index;
    }
};

struct ObjectTreeData {
    enum { Transforms = 1, Positions = 2 };

    u32 marker;
    u32 format;
    ObjectNode root;

    void Relocate();
};

struct ObjectTree {
    ObjectTree(void* data);
    ObjectTreeData* data;
    virtual ~ObjectTree();
};

#endif
