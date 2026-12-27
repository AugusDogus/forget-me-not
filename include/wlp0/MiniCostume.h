#ifndef WLP0_MINI_COSTUME_H
#define WLP0_MINI_COSTUME_H

#include "game/Camera.h"
#include "game/FaceAnimation.h"
#include "game/Motion.h"
#include "game/ResidentSlot.h"
#include "game/Task.h"

struct FrameArchive;
struct FrameTrack;
struct MotionSlot;
struct MiniCostume;
struct MiniMotion;
struct MiniFace;

extern "C" {
double atan2(double, double);
MtxPtr GetCameraView(Camera*);
extern const MotionStep* tombMotionSequences[4];
extern const MotionStep* drinkMotionSequences[4];
void CreateCharacterModel(MiniCostume*, s32, void*);
void ReleaseCharacterModel(MiniCostume*);
f32 GetCharacterModelScale(s32);
void RegisterActorShadowDraw(MiniCostume*);
MotionSlot* GetMotionSlots();
void StartModelMotionSequence(MiniMotion*, ActorModel**, MotionSlot*, const MotionStep*, MiniFace*);
void SetCharacterFaceExpression(MiniFace*, s32);
void ApplyCharacterFaceTextures(MiniFace*, ActorModel*, TexturePalette*, TexturePalette*, TexturePalette*);
}

// These actor and link names are used by the minigame module's constructor and vtable imports.
struct ActorIds {
    virtual ~ActorIds() {}
    virtual s32 Handle(void*);
};

struct ActorIdentity : ActorIds {
    ActorIdentity() : id(-1), type(-1), group(-1) {}

    virtual ~ActorIdentity() {}
    virtual void Describe(void*);

    s32 id, type, group;
};

template <int Index> struct ActorLink : ListNode<ActorLink<Index> >, virtual ActorIdentity {
    void SetPosition(const Vec& point);
};

struct MiniActor : ActorLink<0>, ActorLink<1>, ActorLink<2> {
    MiniActor(s32 id, s32 type, s32 group);
    virtual ~MiniActor();
    IntrusiveList<ActorLink<2> >* rooms;
    Vec position;
    Vec heading;
    s32 room;
    f32 cosine;
    f32 rangeSquared;

    Vec Position() const { return position; }
    Vec Heading() const { return heading; }

    void SetHeading(f32 x, f32 y, f32 z) {
        heading.x = x;
        heading.y = y;
        heading.z = z;
    }
};

struct MiniDraw : DrawTask {
    MiniCostume* costume;
};

struct MiniCostume {
    Skeleton* skeleton;
    ActorModel* model;
    GplResource* geometry;
    TexturePalette* base;
    TexturePalette* eyes;
    TexturePalette* mouth;
    TexturePalette* extra;
    FrameArchive* animation;
    u32 field20;
    GplInstance* object;
    MiniDraw shadow;

    void Load(s32 index) {
        CreateCharacterModel(this, index, NULL);
        model->Pose()->flags = 0;
    }

    void Scale(s32 index) {
        f32 scale = GetCharacterModelScale(index);
        model->Pose()->SetScale(scale, scale, scale);
    }

    void SetDirection(const Vec& direction) {
        f32 yaw = (f32)atan2(direction.x, direction.z);
        model->Pose()->SetEuler(0.0f, 57.29578f * yaw, 0.0f);
    }

    void SetPosition(const Vec& position) {
        model->Pose()->SetTranslation(position.x, position.y, position.z);
    }

    void UpdatePosition(const Vec& position) {
        SetPosition(position);
        model->Update();
    }

    void ApplyFace(MiniFace& face) {
        ApplyCharacterFaceTextures(&face, model, eyes, mouth, NULL);
    }

    void Draw() {
        model->Draw(GetCameraView(gCamera), 0);
    }
};

struct MiniMotion : ResidentPlayback {
    MiniMotion();
    ~MiniMotion();

    // CreateModel packs the child model, playback, nodes and texture overrides here.
    u8* childStorage;
};

struct MiniFaceChannel {
    MiniFaceChannel() : track(NULL), time(0.0f), speed(1.0f) {}

    FrameTrack* track;
    u32 start;
    f32 time;
    f32 speed;
};

struct MiniFace {
    MiniFace() : expression(-1), animation(NULL), character(-1), speaking(false) {}

    MiniFace(s32 actor) : expression(-1), animation(NULL), character(actor), speaking(false) {
        SetCharacterFaceExpression(this, 0);
    }

    AnimationPair current;
    s32 expression;
    FrameArchive* animation;
    s32 character;
    MiniFaceChannel eyes, mouth;
    bool speaking;
};

#ifdef AWL_HOST
#include "game/FieldActor.h"
struct MiniGuide : PositionedActor, Task {
#else
struct MiniGuide : MiniActor, Task {
#endif
    MiniGuide();
    virtual ~MiniGuide();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

    MiniCostume costume;
    MiniMotion motion;
    MiniFace face;
    bool enabled;
};

#ifdef AWL_HOST
#include "wlp0/states/ObjectSyoDrink.h"

struct DrinkGuide : ObjectSyoDrink {
    DrinkGuide();
    virtual ~DrinkGuide();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);

    MiniCostume costume;
    MiniMotion motion;
    MiniFace face;
    Vec target;
    f32 remaining;

    void Stand();
    void SetPosition(const Vec&);
};

struct DrinkPlayer : ObjectSyoDrink {
    void Enter(s32 next);
    void UpdateAngle(bool raise);
    void Correct(u32 joint, f32 x);
    void Apply(f32 lower, f32 upper);
    void ReturnTo(s32 next);
#else
struct DrinkPlayer : MiniActor, Task {
#endif
    DrinkPlayer(s32 slot);
    virtual ~DrinkPlayer();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

#ifndef AWL_HOST
    s32 state;
#endif
    s32 savedAction, previous;
    s32 expression;
    s32 index;
    s32 action;
    MiniCostume costume;
    MiniMotion motion;
    MiniFace face;
    GplInstance* item;
    u8 field224[8];
    u32 frame, stage;
    f32 angle, step;
    u32 ticks, pause;
};

#endif
