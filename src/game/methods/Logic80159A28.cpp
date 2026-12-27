#include "game/ActorTarget.h"
#include "game/ActorModel.h"
#include "game/Directions.h"
#include "game/Geometry.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/Task.h"
#include "game/VectorMath.h"

namespace Wildlife {

struct EventTarget {
    virtual ~EventTarget() {}

    virtual void Describe(void*);
};

struct ActorId : EventTarget, ActorIdentity {
    ActorId() { group = type = id = -1; }

    virtual ~ActorId() {}

    virtual void OnEvent(void*);
};

template <s32 N> struct ActorLink : ListNode<ActorLink<N> >, virtual ActorId {
    s32 SetPosition(Vec*);
    s32 SetLocation(s32, Vec*);
};

struct PositionedActor : ActorLink<0>, ActorLink<1>, ActorLink<2> {
    ActorTransform transform;

    PositionedActor(s32 id, s32 type, s32 group);
    virtual ~PositionedActor();
};

struct Actor;

struct Object : MapObjectBase {
    Object() : actor(NULL) {}

    virtual ~Object() {}

    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx world, Mtx inv);
    Actor* actor;
};

struct ModelDraw : DrawTask {
    virtual ~ModelDraw() {}

    void* context;
};

struct Model {
    s32 field00;
    ActorModel* model;
    u8 field08[8];
    TexturePalette* palette;
    u8 field14[0x14];
    ModelDraw draw;
};

struct Animation {
    Animation();
    ~Animation();
    u8 data[0xD0];
};

struct TextureSequence;
extern "C" void SetPetOrWildAnimalEyeExpression(TextureSequence*, s32, s32);

struct TextureSequence {
    s32 frame;
    const s32* textures;
    void* data;
    u32 field0C;
    f32 time;
    f32 speed;

    explicit TextureSequence(s32 id) : data(NULL), time(0.0f), speed(1.0f) {
        SetPetOrWildAnimalEyeExpression(this, id, 0);
    }
};

struct Motion {
    bool visible, moving, field02;
    s32 response, previousResponse;
    s32 room;
    u8 kind;
    s32 mode;
    u32 state, previousState, phase;
    s32 timer, cooldown, angle;
    Vec heading, location, target, offset;
    u32 field60;
    u8 variant, alternate;
};

// The actor ID is selected at field creation from the five IDs beginning at 0x2C.
enum Species { Species44 = 0x2C, Species45, Species46, Species47, Species48 };

struct Actor : PositionedActor, Task {
    Actor(Species species, s32 id);
    virtual ~Actor();
    virtual s32 Tick(u32);
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 LateUpdate(u32);

    bool active;
    Motion motion;
    s32 species;
    Object object;
    Model body;
    Animation animation;
    u8 clips[5];
    TextureSequence texture;
    Object* collision;
};

struct OcclusionManager;

extern "C" {
extern const Vec wildlifeHomePositions[5];
extern u8* gEventManager;
extern OcclusionManager* gOcclusionManager;
extern s32 lbl_80348878, lbl_8034887C;

f64 atan2(f64, f64);
AnimationBank* GetMotionSlots();
s32 SelectLizardMotion(u8*, u32, u8);
s32 SelectMouseMotion(u8*, u32);
s32 SelectTanukiMotion(u8*, u32, u8, u8);
s32 SelectTurtleMotion(u8*, u32, u8);
s32 SelectOwlMotion(u8*, u32);
void CreateCharacterModel(Model*, s32, s32);
void ReleaseCharacterModel(Model*);
f32 GetCharacterModelScale(s32);
void ApplyAnimalEyeTexture(TextureSequence*, ActorModel*, TexturePalette*);
void AdvanceAnimalEyeAnimation(TextureSequence*);
bool IsActorControlledByEvent(void*, s32);
void RegisterActorShadowDraw(Model*);
bool IsWildlifeVisible(Actor*);
void UpdateWildlifeBehavior(Actor*);
u8 GetWildlifeTextureFrame(Actor*, Motion*);
void StartModelMotionSequence(Animation*, ActorModel**, AnimationBank*, s32, s32);
bool IsCurrentMotionFinished(Animation*);
void UpdateMotionSequence(Animation*);
bool AreBoundsVisible(OcclusionManager*, const Bounds*);
}

static inline s32 Mode(s32 species) {
    switch (species) {
    case Species44:
        return 0;
    case Species45:
        return 1;
    case Species46:
        return 2;
    case Species47:
        return 3;
    case Species48:
        return 4;
    default:
        return 6;
    }
}

static inline void SelectClip(Actor* self, Motion& motion, s32& clip) {
    // The field selects one of the five wildlife IDs 0x2C through 0x30.
    switch (motion.mode) {
    case 3:
        clip = SelectTurtleMotion(&self->clips[0], motion.state, motion.alternate);
        break;
    case 4:
        clip = SelectOwlMotion(&self->clips[2], motion.state);
        break;
    case 0:
        clip = SelectLizardMotion(&self->clips[1], motion.state, motion.alternate);
        break;
    case 2:
        clip = SelectTanukiMotion(&self->clips[3], motion.state, motion.alternate, motion.variant);
        break;
    case 1:
        clip = SelectMouseMotion(&self->clips[4], motion.state);
        break;
    }
}

Actor::Actor(Species speciesId, s32 actorId)
    : PositionedActor(actorId, 1, 0), species(speciesId), texture(speciesId) {
    active = true;
    Motion& m = motion;
    m.visible = true;
    m.moving = false;
    m.mode = Mode(species);
    m.room = 1;
    m.kind = m.mode;
    CopyVector(&m.location, &wildlifeHomePositions[m.mode]);
    if (m.mode != 4) {
        m.location.y = gMapWorld->GroundHeight(&m.location);
    }
    ActorLink<2>::SetPosition(&m.location);
    ActorLink<2>::SetLocation(m.room, &m.location);
    m.timer = 0;
    m.cooldown = 0;
    m.field02 = false;
    m.variant = 0;
    m.alternate = 0;
    m.response = 0;
    m.previousResponse = 0;
    m.state = 0;
    m.previousState = m.state;
    m.phase = 0;
    SetPetOrWildAnimalEyeExpression(&texture, species, GetWildlifeTextureFrame(this, &m));
    if (m.mode == 4) {
        CopyVector(&m.heading, &unitZ);
    } else {
        Mtx rotation;
        Vec direction;
        s32 minimum = lbl_80348878;
        s32 degrees = minimum + NextRandom() % (lbl_8034887C - minimum + 1);
        PSMTXRotRad(rotation, 'y', 0.017453292f * degrees);
        PSMTXMultVec(rotation, &unitZ, &direction);
        CopyVector(&m.heading, &direction);
    }
    s32 angle = 57.29578f * static_cast<f32>(atan2(m.heading.x, m.heading.z));
    while (angle < 0) {
        angle += 360;
    }
    angle %= 360;
    m.angle = angle;
    CopyVector(&transform.direction, &m.heading);
    CreateCharacterModel(&body, species, 0);
    body.model->Pose()->flags = 0;
    s32 clip;
    SelectClip(this, m, clip);
    StartModelMotionSequence(&animation, &body.model, GetMotionSlots(), clip, 0);
    ApplyAnimalEyeTexture(&texture, body.model, body.palette);
    CopyVector(&m.target, &origin);
    CopyVector(&m.offset, &origin);
    object.ConfigureById(species);
    object.actor = this;
    object.Attach();
    collision = &object;
}

Actor::~Actor() {
    ReleaseCharacterModel(&body);
    object.Detach();
}

extern "C" s32 PrepareWildlifeActorDraw(Actor* self, u32) {
    if (IsActorControlledByEvent(gEventManager + 0x60, self->species))
        return 0;
    f32 dx = self->transform.direction.x;
    f32 dz = self->transform.direction.z;
    f32 x = self->transform.position.x;
    f32 y = self->transform.position.y;
    f32 z = self->transform.position.z;
    f32 scale = GetCharacterModelScale(self->species);
    f32 angle = atan2(dx, dz);
    self->body.model->Pose()->SetEuler(0.0f, 57.29578f * angle, 0.0f);
    self->body.model->Pose()->SetTranslation(x, y, z);
    self->body.model->Pose()->SetScale(scale, scale, scale);
    self->body.model->Update();
    self->motion.visible = IsWildlifeVisible(self);
    if (!self->active)
        return 0;
    if (!self->motion.visible)
        return 0;
    gTasks->DrawQueue::Register(self, 0x2003);
    return 0;
}

extern "C" bool IsWildlifeVisible(Actor* self) {
    Vec low = {-1.0f, 0.0f, -1.0f};
    Vec high = {1.0f, 2.0f, 1.0f};
    Vec minimum, maximum;
    PSVECAdd(&self->motion.location, &low, &minimum);
    PSVECAdd(&self->motion.location, &high, &maximum);
    Bounds bounds(minimum.x, minimum.y, minimum.z, maximum.x, maximum.y, maximum.z);
    return AreBoundsVisible(gOcclusionManager, &bounds);
}
} // namespace Wildlife
