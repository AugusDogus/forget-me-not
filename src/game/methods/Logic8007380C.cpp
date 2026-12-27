#include "dolphin/types.h"
#include "game/CharacterProfile.h"

struct IndexList10 {
    void* vtable;
    u32 count;
    u32 indices[10];
};

extern "C" IndexList10* AppendResidentTargetRuleCandidate(IndexList10* self, const u32* index) {
    self->indices[self->count] = *index;
    ++self->count;
    return self;
}

struct IndexList16 {
    void* vtable;
    u32 count;
    u32 indices[16];
};

extern "C" IndexList16* AppendResidentMotionRuleCandidate(IndexList16* self, const u32* index) {
    self->indices[self->count] = *index;
    ++self->count;
    return self;
}
