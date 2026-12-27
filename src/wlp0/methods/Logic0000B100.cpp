#include "game/Field.h"
#include "game/Memory.h"
#include "game/VectorMath.h"
#include "wlp0/MiniCostume.h"
#ifdef AWL_HOST
#include "wlp0/states/ObjectSyoMini.h"
#endif

struct SyoMini;

extern "C" {
extern const Vec lbl_1_rodata_264, lbl_1_rodata_270;
void BuildTombPlayerPath(SyoMini*);
s32 EnterTombPlayerState(SyoMini*, s32);
void BeginShadowShader(s32);
void EndShadowShader();
}

#ifdef AWL_HOST
extern "C" s32 DrawTombPlayer(SyoMini*);
extern "C" s32 UpdateTombPlayer(ObjectSyoMini*, StateEvent*);
s32 SyoMini::BeginUpdate(u32) { return UpdateTombPlayer(this, NULL); }
s32 SyoMini::Draw(u32) { return DrawTombPlayer(this); }

SyoMini::SyoMini(s32 count) {
    SetPosition(lbl_1_rodata_264);
    direction = lbl_1_rodata_270;
#else
struct SyoMini : MiniActor, Task {
    SyoMini(s32 steps);
    virtual ~SyoMini();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

    s32 state;
    s32 resumeState, previous;
    MiniCostume costume;
    MiniMotion motion;
    MiniFace face;
    u8 field214[0x18];
    f32 angle;
    Vec drawPosition;
    Vec drawDirection;
    f32 pathLength;
    f32* distances;
    f32* angles;
    u32 step, segment;
    u32 steps;
};

SyoMini::SyoMini(s32 count) : MiniActor(1, 1, 0), state(3), face(0) {
    ActorLink<2>::SetPosition(lbl_1_rodata_264);
    CopyVector(&heading, &lbl_1_rodata_270);
#endif
    costume.Load(0);
    costume.Scale(0);
    motion.childStorage = new ("ObjectSyoMini.cpp", 156) u8[sizeof(ResidentChildModelStorage)];
#ifdef AWL_HOST
    motion.storage = motion.childStorage;
#endif
    const MotionStep* clip = tombMotionSequences[0];
    StartModelMotionSequence(&motion, &costume.model, GetMotionSlots(), clip, NULL);
    angle = 0.0f;
    CopyVector(&drawPosition, &lbl_1_rodata_264);
    CopyVector(&drawDirection, &lbl_1_rodata_270);
    steps = count;
    BuildTombPlayerPath(this);
    step = 0;
    segment = 0;
    EnterTombPlayerState(this, state);
    previous = state;
}

SyoMini::~SyoMini() {
    delete[] distances;
#ifdef AWL_HOST
    delete[] headings;
#else
    delete[] angles;
    distances = NULL;
    angles = NULL;
#endif
    ReleaseCharacterModel(&costume);
    delete[] motion.childStorage;
    motion.childStorage = NULL;
}

extern "C" void ResetTombPlayerPose(SyoMini* self) {
#ifdef AWL_HOST
    self->SetPosition(lbl_1_rodata_264);
    self->direction = lbl_1_rodata_270;
#else
    self->ActorLink<2>::SetPosition(lbl_1_rodata_264);
    CopyVector(&self->heading, &lbl_1_rodata_270);
#endif
    self->costume.model->Pose()->flags = 0;
    self->angle = 0.0f;
    CopyVector(&self->drawPosition, &lbl_1_rodata_264);
    CopyVector(&self->drawDirection, &lbl_1_rodata_270);
    self->step = 0;
    self->segment = 0;
    EnterTombPlayerState(self, 3);
}

extern "C" s32 DrawTombPlayer(SyoMini* self) {
    self->costume.SetDirection(self->drawDirection);
    self->costume.SetPosition(self->drawPosition);
    self->costume.model->Update();
    self->costume.ApplyFace(self->face);
    BeginShadowShader(1);
    self->costume.Draw();
    EndShadowShader();
    return 0;
}
