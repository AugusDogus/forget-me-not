#include "game/DisplayObject.h"
#include "game/Item.h"
#include "game/MapWorld.h"
#include "game/OrbitCamera.h"
#include "game/State.h"
#include "game/FieldActor.inl"
#include "game/ActorSpeed.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/EventCharacter.h"
#include "game/List.inl"
#include "game/RingBuffer.h"
#include "game/SaveGame.h"
#endif

namespace Cast {
#ifdef AWL_HOST
typedef RingBuffer Pool;
// Both the character constructors and EventManager use these same pools.
extern "C" {
Pool lbl_802F320C;
Pool lbl_802F323C;
Path* SetWaypointPathData(Path*, const Vec*, u32, f32);
}
static Pool& actorPool = lbl_802F320C;
static Pool& displayPool = lbl_802F323C;

union ActorStorage {
    u8 actor[sizeof(Actor)];
    u8 resident[sizeof(Resident)];
    u8 group[sizeof(GroupActor)];
    u8 small[sizeof(SmallActor)];
    u8 visitor[sizeof(Visitor)];
    u8 extra[sizeof(Extra)];
};
extern "C" const u32 AwlEventActorSize = sizeof(ActorStorage);

extern "C" void DetachEventActorNode(ListNode<Actor>* node) {
    node->Detach();
}
#else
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
} // namespace Cast
#include "game/EventCharacter.h"
namespace Cast {
#endif

struct ClipRule {
    bool (*test)(s32);
    s32 category;
};

struct ClipRules {
    ClipRule rules[4];
};

#ifndef AWL_HOST
struct PlayerAppearance {
    u8 data[0x11CC4];
    s32 first;
    s32 second;
};
#endif

extern "C" {
#ifndef AWL_HOST
extern PlayerAppearance* gSaveGame;
#endif
void PlaceItemModel(GplInstance**, void*);
void LoadChapterCharacterModel(s32);
void ReleaseChapterCharacterModel(s32);
void InitializeActorDisplay(Model*, s32, s32);
Model* FindSelectedResidentModel(void*, s32, bool);
void DisableEventActor(Actor*);
#ifdef AWL_HOST
u8* AllocateRingBufferSlot(Pool*);
bool FreeRingBufferSlot(Pool*, u8*);
#else
void* AllocateRingBufferSlot(Pool*, const char*, s32);
void FreeRingBufferSlot(Pool*, void*);
#endif
bool IsStandardCharacterId(s32);
bool IsPetActorId(s32);
bool IsCompanionActorId(s32);
bool IsAdditionalEventCharacterId(s32);
f64 atan2(f64, f64);
f32 WrapEventActorBearing(f32);
f32 WrapAngleRadians(f32);
s32 SetActorPosition(ItemGroup59&, Vec*);
void SetItemDisplayModel(const ItemInfo**, GplInstance**);
#ifdef AWL_HOST
Model* PlayEventActor37DefaultMotion(Actor*, f32);
const MotionStep* GetMotionBankEntry(s32, s32);
void PlayDogActionMotionAtSpeed(Model*, s32, f32, s32);
void PlayIndexedActorMotionAtSpeed(Model*, s32, s32, s32, f32);
void PlayActorMotionSequenceAtSpeed(Model*, const MotionStep*, f32);
#else
s32 GetMotionBankEntry(s32, s32);
void PlayDogActionMotionAtSpeed(Model*, s32, s32, f32);
void PlayIndexedActorMotionAtSpeed(Model*, s32, s32, s32, f32);
void PlayActorMotionSequenceAtSpeed(Model*, s32, f32);
#endif
extern void* gResidentManager;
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
#ifdef AWL_HOST
    FreeRingBufferSlot(&actorPool, static_cast<u8*>(object));
#else
    FreeRingBufferSlot(&actorPool, object);
#endif
}

#ifdef AWL_HOST
void* Actor::operator new(size_t size, const char*, s32) throw() {
    return size <= actorPool.stride ? AllocateRingBufferSlot(&actorPool) : NULL;
}
#endif

Actor::Actor(s32 character)
    : PositionedActor(character + 320, 1, 0), ListNode<Actor>(this), id(character),
      speed(1.0f), item(0), carried(0), held(NULL), heldModel(0), displayPosition(NULL),
      flagF0(false), suppress(false), ownsModel(false), waypointCount(0) {
    if (id >= 39) {
        return;
    }
    model = FindSelectedResidentModel(gResidentManager, character, false);
    if (!model->active) {
        ownsModel = true;
        LoadChapterCharacterModel(id);
        InitializeActorDisplay(model, id, -1);
    }
    model->locked = false;
#ifdef AWL_HOST
    PlaceItemModel(&held, AllocateRingBufferSlot(&displayPool));
#else
    PlaceItemModel(&held, AllocateRingBufferSlot(&displayPool, "ObjectEventCharacter.cpp", 240));
#endif
    DisableEventActor(this);
}

Actor::~Actor() {
#ifdef AWL_HOST
    FreeRingBufferSlot(&displayPool, reinterpret_cast<u8*>(held));
#else
    FreeRingBufferSlot(&displayPool, held);
#endif
    held = NULL;
    if (model) {
        model->locked = false;
        switch (id) {
        case 0:
#ifdef AWL_HOST
            if (item != gSaveGame->player.item || carried != gSaveGame->player.carried) {
                model->playback.first = NULL;
#else
            if (item != gSaveGame->first || carried != gSaveGame->second) {
                model->field58 = 0;
#endif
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
#ifdef AWL_HOST
    Binding* binding = static_cast<Binding*>(model->playback.effect);
#else
    Binding* binding = model->binding;
#endif
    if (binding) {
        binding->position = &position;
        binding->rotation = &direction;
    }
}

GroupActor::GroupActor(s32 id, s32 kind, u8 variant, s32 group, u8 option, u8 clip)
    : Actor(id), kind(kind), group(group), variant(variant), option(option), clip(clip) {
    Model* actor = GetAnimalModelSlot(gResidentManager, id);
    model = actor;
    if (!model->active) {
        ownsModel = true;
        LoadLivestockModelSlot(actor, id, kind, group);
    }
    EnterEventActorState(this, 0);
}

SmallActor::SmallActor(s32 id, s32 group, u8 option) : Actor(id), group(group), option(option) {
    Model* actor = GetAnimalModelSlot(gResidentManager, id);
    model = actor;
    if (!model->active) {
        ownsModel = true;
        LoadBirdModelSlot(actor, group);
    }
    EnterEventActorState(this, 0);
}

Visitor::Visitor(s32 id) : Actor(id) {
    Model* actor = FindDogModelSlot(gResidentManager, id);
    model = actor;
    if (!model->active) {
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
    if (!model->active) {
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
    bool previous = model->locked;
    model->locked = false;
#ifdef AWL_HOST
    PlayDogActionMotionAtSpeed(model, clip, rate, 0);
#else
    PlayDogActionMotionAtSpeed(model, clip, 0, rate);
#endif
    model->locked = previous;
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

#ifdef AWL_HOST
    Vec minimum = BoundsMin(), maximum = BoundsMax();
    if (model->Update(point, &direction, &minimum, &maximum, 0.0f)) {
#else
    if (model->Visible(point, &direction, BoundsMin(), BoundsMax(), 0.0f)) {
#endif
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
#ifdef AWL_HOST
    SetWaypointPathData(&path, pathData, waypointCount, magnitude);
#else
    path.Begin(pathData, waypointCount, magnitude);
#endif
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

#ifndef AWL_HOST
inline
#endif
void Actor::Enter(s32 next) {
    state = next;
    (this->*states[state].enter)();
}

s32 Actor::EndPath(u32 events) {
    if (path.Finished()) {
        path.Reset();
        waypointCount = 0;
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

#ifdef AWL_HOST
// This vtable slot receives the selected clip, but actor 37 has one motion.
void Actor::PlayGroup16(s32, f32 speed) {
    PlayEventActor37DefaultMotion(this, speed);
}
#endif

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

#ifndef AWL_HOST
inline void Model::PlayClip(s32 clip, s32 variant) {
    PlayActorMotionSequenceAtSpeed(this, GetMotionBankEntry(clip, variant), 1.0f);
}
#endif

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
#ifdef AWL_HOST
        PlayActorMotionSequenceAtSpeed(model, GetMotionBankEntry(clip, variant), 1.0f);
#else
        model->PlayClip(clip, variant);
#endif
    }
}
} // namespace Cast
