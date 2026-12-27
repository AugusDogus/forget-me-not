#include "game/DisplayObject.h"
#include "game/Item.h"
#include "game/MapWorld.h"
#include "game/OrbitCamera.h"
#include "game/State.h"
#include "game/FieldActor.inl"
#include "game/ActorSpeed.h"
#include "game/VectorMath.h"

namespace Cast {
struct Pool {
    Pool();
    u8** slots;
    u32 capacity, stride;
    u8* storage;
    bool ownsSlots, ownsStorage;
    u16 head, tail;
    u8 field16[0x20 - 0x16];

    virtual ~Pool();
};

static Pool actorPool;
static Pool displayPool;

extern "C" void ReleaseRingBufferStorage(Pool*);

inline Pool::~Pool() {
    ReleaseRingBufferStorage(this);
}

struct Binding {
    u8 fields[0xC];
    Vec* position;
    Vec* rotation;
};

struct Model {
    void PlayClip(s32 clip, s32 variant);
    virtual void Release();
    virtual void Update();
    virtual bool Visible(Vec*, Vec*, const Vec&, const Vec&, f32);
    s32 field04;
    s32 variant;
    u8 loaded;
    u8 fields0D[0x58 - 0xD];
    s32 field58;
    u8 fields5C[0x90 - 0x5C];
    Binding* binding;
    u8 fields94[0x15C - 0x94];
    bool enabled;
};

struct Path {
    Path();
    virtual ~Path();
    void Reset();
    void Begin(void*, u8, f32);
    void SetPosition(Vec*);
    void Advance(s32);
    Vec* Position();
    Vec* Rotation();
    bool Finished();
    u8 fields[0x6C];
};

inline Turn::Turn() : angle(0.0f), speed(0.0f) {}

struct Actor : PositionedActor, Task, ListNode<Actor> {
    Actor(s32);
    virtual ~Actor();
    virtual s32 Kind();
    virtual s32 GroupId();
    virtual void Play(s32, f32);
    virtual void PlayPlayer(s32, f32);
    virtual void PlayKind27(s32, f32);
    virtual void PlayActor(s32, f32);
    virtual void PlayGroup(s32, f32);
    virtual void PlayVariant(s32, f32);
    virtual void PlayLargeAnimal(s32, f32);
    virtual void PlaySmallAnimal(s32, f32);
    virtual void PlayGroup17(s32, f32);
    virtual void PlayGroup16(s32, f32);
    virtual void PlayClip(s32);
    virtual f32 Speed() const;
    virtual void SetMotion(s32);
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual s32 Receive(ItemMessage*);
    static void operator delete(void* object);

    s32 id;
    Model* model;
    f32 speed;
    s32 item;
    s32 fieldE0;
    GplInstance* held;
    u32 fieldE8;
    Vec* displayPosition;
    bool flagF0, suppress, ownsModel;
    u8 fieldF3;
    Path path;
    Vec pathData[8];
    u8 moving;
    Turn turn;
    s32 state;

    f32 HorizontalDistance(const Vec* point) const;
    f32 Bearing(const Vec* point) const;
    void SetItem(s32 item);
    void PlayAnimation(s32 clip);

    void Init();
    s32 BeginInit(u32 events);
    s32 TickInit(u32 events);
    s32 EndInit(u32 events);
    void Idle();
    s32 BeginIdle(u32 events);
    s32 TickIdle(u32 events);
    s32 EndIdle(u32 events);
    void BeginPath();
    s32 FollowPath(u32 events);
    s32 EndPath(u32 events);
    s32 FinishPath(u32 events);
    void StartTurn();
    s32 UpdateTurn(u32 events);
    s32 EndTurn(u32 events);
    s32 FinishTurn(u32 events);
    void StartClip();
    s32 UpdateClip(u32 events);
    s32 EndClip(u32 events);
    s32 FinishClip(u32 events);

    void Enter(s32 next);
    s32 ClipCategory();

    void PlayMovement(s32 clip, f32 rate) {
        bool enabled = true;
        if (!suppress) {
            Play(clip, rate);
            if (clip == 0) {
                enabled = false;
            }
        }
        model->enabled = enabled;
    }

    void ReleaseModel() {
        if (ownsModel) {
            ownsModel = false;
            model->Release();
        }
    }
};

struct Resident : Actor {
    Resident(s32 id, u8 variant);
    virtual ~Resident();
    virtual void PlayPlayer(s32, f32);
    u8 variant;
};

struct GroupActor : Actor {
    GroupActor(s32 id, s32 kind, u8 variant, s32 group, u8 option, u8 clip);
    virtual ~GroupActor();
    virtual s32 Kind();
    virtual void Play(s32, f32);
    virtual void PlayKind27(s32, f32);
    virtual void PlayActor(s32, f32);
    virtual void PlayGroup(s32, f32);
    virtual f32 Speed() const;
    virtual void SetMotion(s32);
    s32 kind, group;
    u8 variant, option, clip;
};

struct SmallActor : Actor {
    SmallActor(s32 id, s32 group, u8 option);
    virtual ~SmallActor();
    virtual s32 GroupId();
    virtual void Play(s32, f32);
    virtual void PlayVariant(s32, f32);
    virtual f32 Speed() const;
    virtual void SetMotion(s32);
    s32 group;
    u8 option;
};

struct Visitor : Actor {
    Visitor(s32 id);
    virtual ~Visitor();
    virtual void Play(s32, f32);
    virtual void PlayLargeAnimal(s32, f32);
    virtual void SetMotion(s32);
};

struct Extra : Actor {
    Extra(s32 id);
    virtual ~Extra();
    virtual void Play(s32, f32);
    virtual void PlaySmallAnimal(s32, f32);
    virtual void SetMotion(s32);
};

typedef StateEntry<Actor, 4, void (Actor::*)(), s32 (Actor::*)(u32)> ActorState;

struct ClipRule {
    bool (*test)(s32);
    s32 category;
};

struct ClipRules {
    ClipRule rules[4];
};

struct PlayerAppearance {
    u8 data[0x11CC4];
    s32 first;
    s32 second;
};

extern "C" {
extern PlayerAppearance* gSaveGame;
void PlaceItemModel(GplInstance**, void*);
void LoadChapterCharacterModel(s32);
void ReleaseChapterCharacterModel(s32);
void InitializeActorDisplay(Model*, s32, s32);
Model* FindSelectedResidentModel(void*, s32, bool);
void DisableEventActor(Actor*);
void* AllocateRingBufferSlot(Pool*, const char*, s32);
bool IsStandardCharacterId(s32);
bool IsPetActorId(s32);
bool IsCompanionActorId(s32);
bool IsAdditionalEventCharacterId(s32);
f64 atan2(f64, f64);
f32 WrapEventActorBearing(f32);
f32 WrapAngleRadians(f32);
s32 SetActorPosition(ItemGroup59&, Vec*);
void SetItemDisplayModel(const ItemInfo**, GplInstance**);
s32 GetMotionBankEntry(s32, s32);
void PlayDogActionMotionAtSpeed(Model*, s32, s32, f32);
void PlayIndexedActorMotionAtSpeed(Model*, s32, s32, s32, f32);
void PlayActorMotionSequenceAtSpeed(Model*, s32, f32);
extern void* gResidentManager;
void FreeRingBufferSlot(Pool*, void*);
Model* GetAnimalModelSlot(void*, s32);
Model* FindDogModelSlot(void*, s32);
Model* GetCatModelSlot(void*, s32);
void LoadLivestockModelSlot(Model*, s32, s32, s32);
void LoadBirdModelSlot(Model*, s32);
void LoadDogModelSlot(Model*, s32, s32);
void LoadCatModelSlot(Model*, s32);
void LoadDogModel(s32);
void LoadDogPalettes(s32);
void ReleaseDogPalettes(s32);
void ReleaseDogModel(s32);
s32 EnterEventActorState(Actor*, s32);
}

const ClipRules clipRules = {{
    {IsStandardCharacterId, 9},
    {IsPetActorId, 8},
    {IsCompanionActorId, 10},
    {IsAdditionalEventCharacterId, 17},
}};

s32 Actor::ClipCategory() {
    ClipRules clips = clipRules;
    switch (id) {
    case 0:
        return 1;
    case 37:
        return 16;
    case 44:
        return 11;
    case 45:
        return 12;
    case 46:
        return 13;
    case 47:
        return 14;
    case 48:
        return 15;
    }
    u32 character = id;
    for (u32 i = 0; i < 4; ++i) {
        if (clips.rules[i].test(character)) {
            return clips.rules[i].category;
        }
    }
    switch (Kind()) {
    case 24:
    case 25:
    case 26:
        return 5;
    case 27:
        return 2;
    case 4:
    case 5:
    case 10:
    case 11:
    case 16:
    case 17:
    case 22:
    case 23:
        return 4;
    default:
        return 3;
    case 29:
        switch (GroupId()) {
        case 3:
        case 4:
            return 7;
        case 5:
        default:
            return 6;
        case 6:
            return 0;
        }
    }
}

ActorState states[] = {
    {&Actor::Init, {&Actor::BeginInit, &Actor::TickInit, &Actor::EndInit}},
    {&Actor::Idle, {&Actor::BeginIdle, &Actor::TickIdle, &Actor::EndIdle}},
    {&Actor::BeginPath, {&Actor::FollowPath, &Actor::EndPath, &Actor::FinishPath}},
    {&Actor::StartTurn, {&Actor::UpdateTurn, &Actor::EndTurn, &Actor::FinishTurn}},
    {&Actor::StartClip, {&Actor::UpdateClip, &Actor::EndClip, &Actor::FinishClip}},
};

inline void Actor::operator delete(void* object) {
    FreeRingBufferSlot(&actorPool, object);
}

Actor::Actor(s32 character)
    : PositionedActor(character + 320, 1, 0), ListNode<Actor>(this), id(character),
      speed(1.0f), item(0), fieldE0(0), held(NULL), fieldE8(0), displayPosition(NULL),
      flagF0(false), suppress(false), ownsModel(false), moving(0) {
    if (id >= 39) {
        return;
    }
    model = FindSelectedResidentModel(gResidentManager, character, false);
    if (!model->loaded) {
        ownsModel = true;
        LoadChapterCharacterModel(id);
        InitializeActorDisplay(model, id, -1);
    }
    model->enabled = false;
    PlaceItemModel(&held, AllocateRingBufferSlot(&displayPool, "ObjectEventCharacter.cpp", 240));
    DisableEventActor(this);
}

Actor::~Actor() {
    FreeRingBufferSlot(&displayPool, held);
    held = NULL;
    if (model) {
        model->enabled = false;
        switch (id) {
        case 0:
            if (item != gSaveGame->first || fieldE0 != gSaveGame->second) {
                model->field58 = 0;
            }
            break;
        }
        if (ownsModel) {
            ownsModel = false;
            model->Release();
            ReleaseChapterCharacterModel(id);
        }
    }
}

Resident::Resident(s32 id, u8 variant) : Actor(id), variant(variant) {
    Binding* binding = model->binding;
    if (binding) {
        binding->position = &position;
        binding->rotation = &direction;
    }
}

GroupActor::GroupActor(s32 id, s32 kind, u8 variant, s32 group, u8 option, u8 clip)
    : Actor(id), kind(kind), group(group), variant(variant), option(option), clip(clip) {
    Model* actor = GetAnimalModelSlot(gResidentManager, id);
    model = actor;
    if (!model->loaded) {
        ownsModel = true;
        LoadLivestockModelSlot(actor, id, kind, group);
    }
    EnterEventActorState(this, 0);
}

SmallActor::SmallActor(s32 id, s32 group, u8 option) : Actor(id), group(group), option(option) {
    Model* actor = GetAnimalModelSlot(gResidentManager, id);
    model = actor;
    if (!model->loaded) {
        ownsModel = true;
        LoadBirdModelSlot(actor, group);
    }
    EnterEventActorState(this, 0);
}

Visitor::Visitor(s32 id) : Actor(id) {
    Model* actor = FindDogModelSlot(gResidentManager, id);
    model = actor;
    if (!model->loaded) {
        s32 character;
        switch (id) {
        default:
            character = 39;
            break;
        case 76:
            character = 40;
            break;
        }
        ownsModel = true;
        LoadDogModel(character);
        LoadDogPalettes(character);
        LoadDogModelSlot(actor, this->id, -1);
        this->id = character;
    }
    EnterEventActorState(this, 0);
}

Extra::Extra(s32 id) : Actor(id) {
    Model* actor = GetCatModelSlot(gResidentManager, id);
    model = actor;
    if (!model->loaded) {
        LoadCatModelSlot(actor, id);
    }
    EnterEventActorState(this, 0);
}

f32 Actor::Speed() const {
    return ActorSpeed(id).Get();
}

f32 GroupActor::Speed() const {
    return ActorSpeed(kind, ActorSpeed::Group).Get();
}

f32 SmallActor::Speed() const {
    return ActorSpeed(group, ActorSpeed::SmallGroup).Get();
}

Resident::~Resident() {}

GroupActor::~GroupActor() {
    ReleaseModel();
}

SmallActor::~SmallActor() {
    ReleaseModel();
}

Visitor::~Visitor() {
    if (ownsModel) {
        s32 character = id;
        ownsModel = false;
        model->Release();
        ReleaseDogPalettes(character);
        ReleaseDogModel(character);
    }
}

Extra::~Extra() {
    ReleaseModel();
}

f32 Actor::HorizontalDistance(const Vec* point) const {
    const Vec* origin = &position;
    Vec flat;
    flat.x = point->x;
    flat.y = origin->y;
    flat.z = point->z;
    return PSVECDistance(origin, &flat);
}

f32 Actor::Bearing(const Vec* point) const {
    Vec delta;
    PSVECSubtract(point, &position, &delta);
    return WrapEventActorBearing(atan2(delta.x, delta.z));
}

void Actor::SetItem(s32 value) {
    item = value;
    s32 current = item;
    if (current == NoItem) {
        held->Initialize();
        return;
    }
    const ItemInfo* info = itemTable;
    info += current;
    SetItemDisplayModel(&info, &held);
}

void Visitor::PlayLargeAnimal(s32 clip, f32 rate) {
    bool previous = model->enabled;
    model->enabled = false;
    PlayDogActionMotionAtSpeed(model, clip, 0, rate);
    model->enabled = previous;
}

s32 Actor::BeginUpdate(u32 events) {
    if (events & 0x400) {
        return 0;
    }
    return (this->*states[state].handlers[0])(events);
}

s32 Actor::Tick(u32 events) {
    if (events & 0x400) {
        return 0;
    }
    return (this->*states[state].handlers[1])(events);
}

s32 Actor::EndUpdate(u32 events) {
    if (events & 0x400) {
        return 0;
    }
    return (this->*states[state].handlers[2])(events);
}

static inline Vec BoundsMin() {
    Vec point = {-1.0f, 0.0f, -1.0f};
    return point;
}

static inline Vec BoundsMax() {
    Vec point = {1.0f, 2.0f, 1.0f};
    return point;
}

s32 Actor::LateUpdate(u32 events) {
    if (events & 0x400) {
        return 0;
    }
    Vec* point;
    if (displayPosition == 0) {
        point = &position;
    } else {
        point = displayPosition;
    }

    if (model->Visible(point, &direction, BoundsMin(), BoundsMax(), 0.0f)) {
        TaskManager::Instance()->DrawQueue::Register(this, 0x2003);
    }
    return 0;
}

void Actor::BeginPath() {
    s32 clip = 1;
    f32 magnitude;
    if (speed < 0.0f) {
        clip = 6;
        magnitude = -1.0f * speed;
    } else {
        magnitude = speed;
        switch (id) {
        case 0:
            if (speed >= 5.4f) {
                clip = 2;
            }
            break;
        }
    }
    path.Reset();
    path.Begin(pathData, moving, magnitude);
    path.SetPosition(&position);
    PlayMovement(clip, magnitude / 1.5f);
}

s32 Actor::FollowPath(u32 events) {
    TaskManager::Instance()->UpdateQueue::Register(this, 0x1000);
    path.Advance(1);
    Vec point;
    CopyVector(&point, path.Position());
    point.y = gMapWorld->GroundHeight(&point);
    SetActorPosition(*this, &point);
    CopyVector(&point, path.Rotation());
    if (speed < 0.0f) {
        point.x *= -1.0f;
        point.z *= -1.0f;
    }
    CopyVector(&direction, &point);
    return 0;
}

inline void Actor::Enter(s32 next) {
    state = next;
    (this->*states[state].enter)();
}

s32 Actor::EndPath(u32 events) {
    if (path.Finished()) {
        path.Reset();
        moving = 0;
        // The path state runs the idle entry callback twice on completion.
        if (state == 2) {
            Enter(1);
        }
        Enter(1);
    }
    return 0;
}

s32 Actor::UpdateTurn(u32 events) {
    TaskManager::Instance()->UpdateQueue::Register(this, 0x1000);
    turn.Advance(turn.angle, turn.speed);
    turn.rotation.x = WrapAngleRadians(turn.rotation.x);
    turn.rotation.y = WrapAngleRadians(turn.rotation.y);
    Vec dir;
    turn.Direction(&dir);
    CopyVector(&direction, &dir);
    return 0;
}

void Actor::PlayAnimation(s32 clip) {
    suppress = false;
    EnterEventActorState(this, 4);
    switch (ClipCategory()) {
    case 0:
    default:
        Play(clip, 1.0f);
        break;
    case 1:
        PlayPlayer(clip, 1.0f);
        break;
    case 2:
        PlayKind27(clip, 1.0f);
        break;
    case 3:
    case 4:
        PlayActor(clip, 1.0f);
        break;
    case 5:
        PlayGroup(clip, 1.0f);
        break;
    case 6:
    case 7:
        PlayVariant(clip, 1.0f);
        break;
    case 8:
        PlayLargeAnimal(clip, 1.0f);
        break;
    case 10:
        PlaySmallAnimal(clip, 1.0f);
        break;
    case 16:
        PlayGroup16(clip, 1.0f);
        break;
    case 17:
        PlayGroup17(clip, 1.0f);
        break;
    }
}

inline void Model::PlayClip(s32 clip, s32 variant) {
    PlayActorMotionSequenceAtSpeed(this, GetMotionBankEntry(clip, variant), 1.0f);
}

void Actor::PlayClip(s32 variant) {
    s32 clip;
    switch (ClipCategory()) {
    default:
    case 0:
    case 1:
    case 9:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        clip = 74;
        break;
    case 2:
        clip = 60;
        break;
    case 3:
        clip = 59;
        break;
    case 4:
        clip = 58;
        break;
    case 5:
        clip = 61;
        break;
    case 6:
        clip = 62;
        break;
    case 7:
        clip = 63;
        break;
    case 8:
        clip = 65;
        break;
    case 10:
        clip = 66;
        break;
    }
    if (clip == 74) {
        PlayIndexedActorMotionAtSpeed(model, id, model->variant, variant, 1.0f);
    } else {
        model->PlayClip(clip, variant);
    }
}
} // namespace Cast
