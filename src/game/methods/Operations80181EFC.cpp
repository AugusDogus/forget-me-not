#include "dolphin/gx.h"
#include "game/Agc.h"
#include "game/Field.h"
#include "game/FileManager.h"
#include "game/IdMapController.h"
#include "game/PathBlocks.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/Memory.h"
#include "sdk/boot.h"
#include <new>
#endif

#include "game/AgcWindow.h"

struct WindowAtlas;
extern "C" WindowAtlas* gWindowAtlas;

struct WindowAtlas : Singleton<WindowAtlas, &gWindowAtlas>, Agc {
    AgcHeader* data;
    TexturePalette* palette;

#ifdef AWL_HOST
    WindowAtlas() : Singleton<WindowAtlas, &gWindowAtlas>(this) {}
#endif
    virtual ~WindowAtlas();
};

#ifndef AWL_HOST
struct ScriptInstruction;

struct ScriptState {
    virtual ~ScriptState();
    virtual s32 Execute(s32 operand) = 0;

    s32 running;
    const ScriptInstruction* code;
    u32 pc;
    u32 codeCount;
    u32 stringCount;
    const u32* stringOffsets;
    const char* stringData;
    s32 stack[100];
    u8 depth;
    s32 shift;
    s32 vars[200];
    s32 base;
};

#endif

#include "game/RouteSearch.h"

typedef void (*ArrayCallback)(void*, s32);
extern "C" void __construct_array(void*, ArrayCallback, ArrayCallback, s32, s32);

template <class T, size_t N>
static inline void ConstructArray(T (&items)[N], ArrayCallback construct, ArrayCallback destroy) {
    __construct_array(items, construct, destroy, sizeof(T), N);
}

extern "C" {
void GXSetCullMode(GXCullMode);
void DestroyPathRecordBlocks(void*, s32);
void ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
WindowTimer* InitializeWindowTimer(WindowTimer*, u32);
u32 StartWindowTimer(WindowTimer*);
u32 FinishWindowTimer(WindowTimer*);
void ConstructRouteLink(void*, s32);
void InitPathRecordBlocks(void*, s32);
void* LoadManagedFile(FileManager*, const char*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
extern s32 lbl_802A96E0[];
extern s32 lbl_802A96EC[];
extern s32 lbl_802CA0D8[];
extern s32 lbl_802CA0E4[];
extern s32 lbl_802CA3A8[];
extern f32 lbl_80315600[7];
extern const char* lbl_803489B8;
extern const char* lbl_803489BC;
extern FileManager* gFilesAlias;
void* memset(void*, int, u32);

s32 RestoreDrawPassProjection() {
    GXSetProjectionv(lbl_80315600);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetCullMode(GX_CULL_BACK);
    GXSetAlphaCompare(GX_GREATER, 0x7F, GX_AOP_OR, GX_GREATER, 0x7F);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    return 0;
}

AgcWindow* ConstructAgcWindow(AgcWindow* window, u32 color, u32 root, WindowState state,
                              u32 duration, u8 alignment, f32 left, f32 top, f32 width,
                              f32 height, f32 depth) {
#ifdef AWL_HOST
    // Standalone menu captions use this constructor directly and draw through its vtable.
    new (window) AgcWindow;
#else
    Field<void*>(window, 0) = lbl_802CA0E4;
#endif
    window->left = left;
    window->top = top;
    window->width = width;
    window->height = height;
    window->depth = depth;
    window->color = color;
    window->root = root;
    window->state = state;
    window->alignment = alignment;
    window->visible = true;
    InitializeWindowTimer(&window->timer, duration);
    if (state == Opening || state == Closing) {
        StartWindowTimer(&window->timer);
    } else {
        FinishWindowTimer(&window->timer);
    }
    return window;
}

#ifdef AWL_HOST
// The LabelFrame constructor puts geometry before the window attributes.
AgcWindow* AwlConstructLabelFrame(AgcWindow* window, f32 left, f32 top, f32 width, f32 height, f32 depth,
                                  u32 color, u32 root, WindowState state, u32 duration, u8 alignment) {
    return ConstructAgcWindow(window, color, root, state, duration, alignment, left, top, width, height, depth);
}

void AwlCreateWindowAtlas(const char* source, int line) {
    WindowAtlas* atlas = new (source, line) WindowAtlas;
#else
WindowAtlas* ConstructWindowAtlas(WindowAtlas* atlas) {
    gWindowAtlas = atlas;
    ConstructAgcResource(atlas);
    Field<void*>(atlas, 0) = lbl_802CA0D8;
#endif
    atlas->data = NULL;
    atlas->palette = NULL;
    atlas->data = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, lbl_803489B8));
    LoadDisplayTexturePalette(&atlas->palette, lbl_803489BC);
    SetAgcResources(atlas, atlas->data, atlas->palette);
#ifndef AWL_HOST
    return atlas;
#endif
}

#ifndef AWL_HOST
ScriptState* ConstructScriptState(ScriptState* script) {
    Field<void*>(script, 0) = lbl_802CA3A8;
    script->running = 0;
    script->depth = 0;
    memset(script->stack, 0, sizeof(script->stack));
    script->shift = 1;
    return script;
}

static inline void InitPathOffsets(PathBlocks<u32>* offsets) {
    Field<void*>(offsets, 0) = lbl_802A96E0;
    offsets->offset = 0;
    offsets->count = 0;
    offsets->blocks = 0;
    offsets->first = NULL;
}
#endif

RouteSearch* ConstructRouteSearch(RouteSearch* search, const IdMapController* map) {
#ifdef AWL_HOST
    return new (search) RouteSearch(map);
#else
    Field<void*>(search, 0) = lbl_802A96EC;
    search->map = map;
    search->evaluator = NULL;
    search->start = 0;
    search->goal = 0;
    search->result = 0;
    search->phase = 0;
    search->current = 0;
    search->last = 0;
    InitPathOffsets(&search->path);
    ConstructArray(search->queues, &InitPathRecordBlocks, &DestroyPathRecordBlocks);
    InitPathOffsets(&search->visited);
    return search;
#endif
}

bool SetRouteSearchStart(RouteSearch* search, u32 offset) {
    search->start = offset;
    return search->ContainsNode(search->start);
}

bool SetRouteSearchGoal(RouteSearch* search, u32 offset) {
    search->goal = offset;
    return search->ContainsNode(search->goal);
}

PathRecord* ConstructPathRecord(PathRecord* record) {
#ifdef AWL_HOST
    return new (record) PathRecord;
#else
    record->node = 0;
    record->cost = 0.0f;
    ConstructArray(record->links, &ConstructRouteLink, NULL);
    return record;
#endif
}
}
