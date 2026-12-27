#include "game/ActorTarget.h"
#include "game/ActorModel.h"
#include "game/ActorMovement.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/Geometry.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/Task.h"
#include "game/VectorMath.h"

extern "C" void* __memcpy(void*, const void*, u32);

#ifdef AWL_HOST
#include "game/WildlifeActor.h"
#include "game/SaveGame.h"
#include "game/EventInterpreter.h"
#else
namespace Wildlife {
typedef s32 Clip;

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
    Species species;
    Object object;
    Model body;
    Animation animation;
    u8 clips[5];
    TextureSequence texture;
    Object* collision;
};

} // namespace Wildlife
#endif

namespace Wildlife {
struct OcclusionManager;

extern "C" {
extern const Vec wildlifeHomePositions[5];
#ifndef AWL_HOST
extern u8* gEventManager;
#endif
extern OcclusionManager* gOcclusionManager;
extern s32 lbl_80348878, lbl_8034887C;

f64 atan2(f64, f64);
AnimationBank* GetMotionSlots();
#ifndef AWL_HOST
Clip SelectLizardMotion(u8*, u32, u8);
Clip SelectTanukiMotion(u8*, u32, u8, u8);
Clip SelectTurtleMotion(u8*, u32, u8);
#endif
Clip SelectMouseMotion(u8*, u32);
Clip SelectOwlMotion(u8*, u32);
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
#ifdef AWL_HOST
void StartModelMotionSequence(Animation*, ActorModel**, AnimationBank*, Clip, void*);
void ConstructMotionSequence(Animation*);
void ReleaseMotionModels(Animation*);
s32 SetActorPosition(ItemGroup59*, Vec*);
s32 SetActorLocation(ItemGroup59*, s32, Vec*);
void SetPetOrWildAnimalEyeExpression(TextureSequence*, s32, s32);
#else
void StartModelMotionSequence(Animation*, ActorModel**, AnimationBank*, s32, s32);
#endif
bool IsCurrentMotionFinished(Animation*);
void UpdateMotionSequence(Animation*);
bool AreBoundsVisible(OcclusionManager*, const Bounds*);
}

static inline s32 Mode(Species species) {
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

static inline void SelectClip(Actor* self, Motion& motion, Clip& clip) {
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

extern "C" s32 BeginWildlifeActorUpdate(PositionedActor* actor, u32 events) {
    Clip clip;
    Actor* self = static_cast<Actor*>(actor);
    if (!self->active) {
        gTasks->UpdateQueue::Register(self, 0x2003);
        return 0;
    }
    if (!(events & 0x800)) {
        if (events & 4) {
            if (self->motion.timer > 0)
                --self->motion.timer;
            if (self->motion.cooldown > 0)
                --self->motion.cooldown;
        }
        UpdateWildlifeBehavior(self);
#ifdef AWL_HOST
        self->Step();
#else
        Field<ActorMovement>(self, 0).Step();
#endif
    }
#ifdef AWL_HOST
    SetActorPosition(self, &self->motion.location);
    CopyVector(&self->direction, &self->motion.heading);
#else
    self->ActorLink<2>::SetPosition(&self->motion.location);
    CopyVector(&self->transform.direction, &self->motion.heading);
#endif
    gTasks->UpdateQueue::Register(self, 0x2003);
    if (self->motion.phase < 3) {
        UpdateMotionSequence(&self->animation);
    }
    if (self->motion.phase == 1 && IsCurrentMotionFinished(&self->animation)) {
        self->motion.phase = 3;
    }
    if (self->motion.state != self->motion.previousState) {
        self->body.model->Pose()->flags = 0;
        SelectClip(self, self->motion, clip);
        StartModelMotionSequence(&self->animation, &self->body.model, GetMotionSlots(), clip, 0);
        self->motion.previousState = self->motion.state;
    }
    AdvanceAnimalEyeAnimation(&self->texture);
    RegisterActorShadowDraw(&self->body);
    return 0;
}

#ifdef AWL_HOST
typedef SaveGame WildlifeSave;
#else
struct WildlifeSave {
    u8 data[0x27E54];
    s32 spouse;
    u8 field27E58[0x29C78 - 0x27E58];
    Vec positions[130];
    s32 rooms[130];
};
#endif

struct ScorePair {
    u32 outer, inner;
};

struct ResidentPair {
    s32 outer, inner;
};

extern "C" {
extern const ScorePair lbl_8034CF60;
extern const ResidentPair lbl_8034B798;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern s32 lbl_802C6080[37];
// Each wildlife mode has an outer radius followed by an inner radius.
extern const f32 lbl_802558E4[10];
extern s32 lbl_80348880, lbl_80348884;
u32 ResidentProfileValue(const ResidentSave*, s32);
bool ChooseWildlifeIdleAction(Actor*);
bool ChooseWildlifeOuterResponse(Actor*, s32, u32);
bool ChooseWildlifeInnerResponse(Actor*, s32, u32);
}

static inline WildlifeSave* GetSave() {
    return static_cast<WildlifeSave*>(gSaveGame);
}

struct ResidentSearch {
    WildlifeSave* data;

    ResidentSearch() : data(GetSave()) {}

    const ResidentSave* Resident(s32 id) const {
        return SavedResident(data, id);
    }
};

static inline s32 FindResident(const Actor* self, f32 radius) {
    Vec position;
    __memcpy(&position, &self->motion.location, sizeof(Vec));

    const ResidentSearch search;
    const WildlifeSave* save = search.data;
    s32 species, room;
    u32 lowest = 50;
    s32 id;
    s32 result = -1;

    species = self->species;
    room = self->motion.room;

    // Slot zero follows the spouse. The remaining slots contain IDs 2 through 37.
    lbl_802C6080[0] = save->spouse;
    for (u32 i = 0; i < 37; ++i) {
        id = lbl_802C6080[i];
        if (room == save->rooms[id] && PSVECDistance(&position, &save->positions[id]) < radius) {
            u32 score = ResidentProfileValue(search.Resident(id), species);
            if (lowest > score) {
                lowest = score;
                result = id;
            }
        }
    }
    return result;
}

#ifdef __MWERKS__
#pragma push
#pragma opt_propagation off
#endif

extern "C" void UpdateWildlifeBehavior(Actor* self) {
    void* save = gSaveGame;
    ScorePair scores = lbl_8034CF60;
    ResidentPair residents = lbl_8034B798;

    residents.outer = FindResident(self, lbl_802558E4[self->motion.mode << 1]);
    if (residents.outer != -1) {
        scores.outer = ResidentProfileValue(SavedResident(save, residents.outer), self->species);
    }

    const s32 firstRange = self->motion.mode << 1;
    residents.inner = FindResident(self, lbl_802558E4[firstRange + 1]);
    if (residents.inner != -1) {
        scores.inner = ResidentProfileValue(SavedResident(save, residents.inner), self->species);
    }

    self->motion.previousResponse = self->motion.response;
    if (residents.inner != -1) {
        self->motion.response = 2;
    } else if (residents.outer != -1) {
        self->motion.response = 1;
    } else if (self->motion.cooldown > 0) {
        self->motion.response = 1;
    } else {
        self->motion.response = 0;
    }

    if (self->motion.previousResponse < self->motion.response || self->motion.timer == 0) {
        self->motion.moving = false;
        s32 minimum = lbl_80348880;
        s32 wait = minimum + NextRandom() % (lbl_80348884 - minimum + 1);
        self->motion.timer = wait + 7;
        switch (self->motion.response) {
        default:
            ChooseWildlifeIdleAction(self);
            break;
        case 0:
            ChooseWildlifeIdleAction(self);
            break;
        case 1:
            ChooseWildlifeOuterResponse(self, residents.outer, scores.outer);
            break;
        case 2:
            ChooseWildlifeInnerResponse(self, residents.inner, scores.inner);
            break;
        }
    }
}

#ifdef __MWERKS__
#pragma pop
#endif
} // namespace Wildlife
