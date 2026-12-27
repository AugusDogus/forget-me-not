#include "dolphin/gx.h"
#include "game/Agc.h"
#include "game/Field.h"
#include "game/FileManager.h"
#include "game/IdMapController.h"
#include "game/PathBlocks.h"
#include "game/Virtual.h"

struct WindowTimer {
    u32 current, end, start, duration;
};

enum WindowState { Opening, Closing, Open, Closed };

struct AgcWindow {
    virtual ~AgcWindow();
    virtual void Draw(Agc* atlas);

    f32 left, top, width, height, depth;
    u32 color;
    u32 root;
    WindowState state;
    u8 alignment;
    bool visible;
    WindowTimer timer;
};

struct WindowAtlas;
extern "C" WindowAtlas* gWindowAtlas;

struct WindowAtlas : Singleton<WindowAtlas, &gWindowAtlas>, Agc {
    AgcHeader* data;
    TexturePalette* palette;

    virtual ~WindowAtlas();
};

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

struct RouteSearch {
    virtual ~RouteSearch();

    const IdMapController* map;
    Method1<0, 0xC, f32, u32>* evaluator;
    u32 start, goal;
    s32 result, phase;
    u32 current, last;
    PathBlocks<u32> path;
    PathBlocks<PathRecord> queues[3];
    PathBlocks<u32> visited;

    bool ContainsNode(const u32& offset) const {
        return map->resource->nodeCount > offset / sizeof(PathNode);
    }
};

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
    Field<void*>(window, 0) = lbl_802CA0E4;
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

WindowAtlas* ConstructWindowAtlas(WindowAtlas* atlas) {
    gWindowAtlas = atlas;
    ConstructAgcResource(atlas);
    Field<void*>(atlas, 0) = lbl_802CA0D8;
    atlas->data = NULL;
    atlas->palette = NULL;
    atlas->data = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, lbl_803489B8));
    LoadDisplayTexturePalette(&atlas->palette, lbl_803489BC);
    SetAgcResources(atlas, atlas->data, atlas->palette);
    return atlas;
}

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

RouteSearch* ConstructRouteSearch(RouteSearch* search, const IdMapController* map) {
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
    record->node = 0;
    record->cost = 0.0f;
    ConstructArray(record->links, &ConstructRouteLink, NULL);
    return record;
}
}
