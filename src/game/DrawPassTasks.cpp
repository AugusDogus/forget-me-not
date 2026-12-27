#include "game/Task.h"

extern "C" {
s32 BeginPerspectiveDrawPass();
s32 RestoreDrawPassProjection();
s32 DisableDrawPassCulling();
s32 RestoreDrawPassCulling();
s32 BeginTranslucentDrawPass();
s32 RestoreDrawPassViewport();
}

// Keep the base task's inline virtual table beside the six pass tables.
inline void DrawTask::Unlink() {
    Detach();
}

struct ProjectionPass : DrawTask {
    s32 Draw(u32);
};

struct RestoreProjectionPass : DrawTask {
    s32 Draw(u32);
};

struct DisableCullPass : DrawTask {
    s32 Draw(u32);
};

struct RestoreCullPass : DrawTask {
    s32 Draw(u32);
};

struct TranslucentPass : DrawTask {
    s32 Draw(u32);
};

struct RestoreViewportPass : DrawTask {
    s32 Draw(u32);
};

// Each registered destructor record precedes its task in gDrawPasses.
static ProjectionPass projection;
static RestoreProjectionPass restoreProjection;
static DisableCullPass disableCull;
static RestoreCullPass restoreCull;
static TranslucentPass translucent;
static RestoreViewportPass restoreViewport;

#ifdef AWL_HOST
// Native destructors have their own registration table, separate from the tasks.
DrawTask* const* DrawPassTasks() {
    static DrawTask* const passes[] = {
        &projection, &restoreProjection, &disableCull, &restoreCull, &translucent, &restoreViewport
    };
    return passes;
}
#endif

s32 ProjectionPass::Draw(u32) {
    return BeginPerspectiveDrawPass();
}

s32 RestoreProjectionPass::Draw(u32) {
    return RestoreDrawPassProjection();
}

s32 DisableCullPass::Draw(u32) {
    return DisableDrawPassCulling();
}

s32 RestoreCullPass::Draw(u32) {
    return RestoreDrawPassCulling();
}

s32 TranslucentPass::Draw(u32) {
    return BeginTranslucentDrawPass();
}

s32 RestoreViewportPass::Draw(u32) {
    return RestoreDrawPassViewport();
}
