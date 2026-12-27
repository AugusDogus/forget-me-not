#include "game/ObjectTree.h"
#include "game/RoomObjects.h"

inline RoomObjectCursor::RoomObjectCursor(ObjectTreeData* tree) : depth(-1) {
    if (tree) {
        depth = 0;
        stack[0].node = &tree->root;
        stack[0].branch = 0;
        offset = 0;
    }
}

inline ObjectNode* RoomObjectCursor::Current() const {
    if (depth < 0) {
        return 0;
    }
    return stack[depth].node;
}

inline void RoomObjectCursor::Pop() {
    ObjectNode* node = stack[depth].node;
    if (node->Leaf()) {
        offset += node->count;
    }
    --depth;
    if (depth >= 0) {
        ++stack[depth].branch;
    }
}

inline void RoomObjectCursor::Next() {
    while (depth >= 0) {
        Frame& frame = stack[depth];
        while (frame.branch < 4) {
            ObjectNode* child = frame.node->Child(frame.branch);
            if (child) {
                Push(child);
                return;
            }
            ++frame.branch;
        }
        Pop();
    }
}

extern "C" const ObjectPoint* GetRoomObjectPoint(ObjectTreeData* tree, u32 index) {
    RoomObjectCursor cursor(tree);
    while (ObjectNode* node = (cursor++).Current()) {
        if (index < node->count) {
            return node->Point(index);
        }
        return 0;
    }
    return 0;
}

RoomObjectCursor RoomObjectCursor::operator++(int) {
    RoomObjectCursor previous = *this;
    do {
        Next();
    } while (depth >= 0 && !stack[depth].node->Leaf());
    return previous;
}
