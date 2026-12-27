#ifdef AWL_HOST
#include "game/ScriptState.h"
#endif
#include "game/Field.h"
#include "game/ObjectTree.h"

#ifdef AWL_HOST
extern "C" bool ActivateScriptTask(ScriptTask* self) {
    switch (self->status) {
#else
extern "C" bool ActivateScriptTask(void* self) {
    switch (Field<s32>(self, 0x52C)) {
#endif
    case 0:
    case 2:
#ifdef AWL_HOST
        self->status = ScriptTask::Running;
#else
        Field<s32>(self, 0x52C) = 1;
#endif
        // Fall through.
    case 1:
        return true;
    default:
        return false;
    }
}

#ifdef AWL_HOST
extern "C" s32 ExecuteScriptInstruction(ScriptState* self);

extern "C" s32 RunScriptUntilYield(ScriptState* self) {
    switch (self->running) {
#else
extern "C" s32 ExecuteScriptInstruction(void* self);

extern "C" s32 RunScriptUntilYield(void* self) {
    switch (Field<s32>(self, 4)) {
#endif
    case 0:
        break;
    case 1:
        while (!ExecuteScriptInstruction(self)) {
        }
        break;
    }
#ifdef AWL_HOST
    return self->running;
#else
    return Field<s32>(self, 4);
#endif
}

struct ObjectCountCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    ObjectCountCursor() : depth(-1) {}

    void Begin(ObjectNode* root) {
        depth = 0;
        stack[0].node = root;
        stack[0].branch = 0;
        offset = 0;
    }

    void Push(ObjectNode* node) {
        ++depth;
        stack[depth].node = node;
        stack[depth].branch = 0;
    }

    ObjectNode* Current() const {
        if (depth < 0) {
            return 0;
        }
        return stack[depth].node;
    }

    void Pop() {
        ObjectNode* node = stack[depth].node;
        if (node->Leaf()) {
            offset += node->count;
        }
        --depth;
        if (depth >= 0) {
            ++stack[depth].branch;
        }
    }

    void Next() {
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
};

extern "C" s32 CountObjectTreePointsById(ObjectTreeData* tree, u16 id) {
    ObjectCountCursor cursor;
    s32 count = 0;
    for (cursor.Begin(&tree->root); cursor.depth >= 0; cursor.Next()) {
        if (cursor.stack[cursor.depth].node->Leaf()) {
            ObjectNode* node = cursor.Current();
            for (u32 i = 0; i < node->count; ++i) {
                if (node->points[i].id == id) {
                    ++count;
                }
            }
        }
    }
    return count;
}
