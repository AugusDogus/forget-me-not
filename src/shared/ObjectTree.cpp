#include "game/ObjectTree.h"

ObjectTree::ObjectTree(void* buffer) {
    data = static_cast<ObjectTreeData*>(buffer);
    data->Relocate();
}

void ObjectTreeData::Relocate() {
    if (marker != 0xFFFFFFFF) {
        marker = 0xFFFFFFFF;
        root.Relocate(reinterpret_cast<u8*>(this));
    }
}

// OQT child offsets are relative to the beginning of the file. Sparse
// branches are valid, so each child must be checked individually.
void ObjectNode::Relocate(u8* base) {
    const unsigned long address = reinterpret_cast<unsigned long>(base);
    if (children[0]) {
        children[0] = reinterpret_cast<ObjectNode*>(reinterpret_cast<unsigned long>(children[0]) + address);
        children[0]->Relocate(base);
    }
    if (children[1]) {
        children[1] = reinterpret_cast<ObjectNode*>(reinterpret_cast<unsigned long>(children[1]) + address);
        children[1]->Relocate(base);
    }
    if (children[2]) {
        children[2] = reinterpret_cast<ObjectNode*>(reinterpret_cast<unsigned long>(children[2]) + address);
        children[2]->Relocate(base);
    }
    if (children[3]) {
        children[3] = reinterpret_cast<ObjectNode*>(reinterpret_cast<unsigned long>(children[3]) + address);
        children[3]->Relocate(base);
    }
}

ObjectTree::~ObjectTree() {}
