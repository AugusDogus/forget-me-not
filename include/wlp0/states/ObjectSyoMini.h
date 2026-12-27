#ifndef WLP0_STATES_OBJECTSYOMINI_H
#define WLP0_STATES_OBJECTSYOMINI_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
#include "wlp0/MiniCostume.h"

struct ObjectSyoMini : PositionedActor, Task {
    ObjectSyoMini() : PositionedActor(1, 1, 0), state(3), action(3), previous(3), face(0) {}
    s32 state, action, previous;
    MiniCostume costume;
    MiniMotion motion;
    MiniFace face;
    f32 angle;
    Vec drawPosition, drawDirection;
    f32 length;
    f32* distances;
    f32* headings;
    u32 step, segment, steps;

    void EnterMove();
    void PlaceOnPath();
    void SetPosition(const Vec& point);
    Vec OffsetPoint(f32 amount);
#else
struct ObjectSyoMini : StateObject<0xBC> {
#endif
    s32 fn_1_BAA4();
    s32 fn_1_BAB0(StateEvent*);
    s32 PauseTombPlayer();
    s32 HoldPausedTombPlayer(StateEvent*);
    s32 BeginTombPlayerResume();
    s32 UpdateTombPlayerResume(StateEvent*);
    s32 EnterTombPlayerReady();
    s32 UpdateTombPlayerReady(StateEvent*);
    s32 BeginTombPlayerStep();
    s32 UpdateTombPlayerStep(StateEvent*);
    s32 BeginTombPlayerStepBack();
    s32 UpdateTombPlayerStepBack(StateEvent*);
};

#ifdef AWL_HOST
struct SyoMini : ObjectSyoMini {
    explicit SyoMini(s32 count);
    virtual ~SyoMini();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
};

struct MiniAction : Task {
    s32 state;
#else
struct MiniAction : StateObject<0x4C> {
#endif
    s32 HideTombGhost();
    s32 fn_1_CEE4(StateEvent*);
    s32 StartTombGhostFadeIn();
    s32 UpdateTombGhostFadeIn(StateEvent*);
    s32 StartTombGhostFadeOut();
    s32 UpdateTombGhostFadeOut(StateEvent*);
    s32 MarkTombGhostVisible();
    s32 fn_1_D038(StateEvent*);
    s32 HoldTombGhostForDialogue();
    s32 fn_1_D04C(StateEvent*);
};

#ifdef AWL_HOST
struct MiniBillboard {
    MiniBillboard();
    ~MiniBillboard();
    void SetBounds(f32 left, f32 top, f32 right, f32 bottom);

    s32 mode;
    Vec position, rotation, scale;
    f32 bounds[4];
    GXColor color;
    GXTexObj texture;
    f32 uv[4];
};

struct MiniGhost : MiniAction {
    MiniGhost();
    virtual ~MiniGhost();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);

    bool active;
    Vec position;
    u32 timer;
    MiniBillboard sprite;
    TexturePalette* palette;
    u8 alpha;
};
#endif
extern StateEntry<ObjectSyoMini, 2> objectSyoMiniTable0[];
extern StateEntry<MiniAction, 2> objectSyoMiniTable1[];

#endif
