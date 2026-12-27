#include "game/IdMapController.h"

void IdCandidates::Reset() {
    count = 0;
}

void IdCandidates::Append(const u32& key) {
    keys[count] = key;
    ++count;
}

const IdResource* IdMapController::Info() const {
    return resource;
}

const PathNode* IdMapController::NodeAt(u32 offset) const {
    return reinterpret_cast<const PathNode*>(offset + resource->nodeOffset + reinterpret_cast<const u8*>(resource));
}

const IdPair* IdMapController::PairAt(u32 offset) const {
    return reinterpret_cast<const IdPair*>(offset + resource->offset + reinterpret_cast<const u8*>(resource));
}

IdRecord::IdRecord() : map(0), key(-1) {}
