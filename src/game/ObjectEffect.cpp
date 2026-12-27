#include "game/ActorModel.h"
#include "game/Camera.h"
#include "game/Directions.h"
#include "game/FieldActor.inl"
#include "game/Frame.h"
#include "game/Memory.h"
#include "game/RoomActors.h"
#include "game/RoomGroup.h"

enum {
    EffectManagerId = 1976,
    EffectActorType = 12,
    ClearEffects = 38
};

struct EffectManager;
EffectManager* gEffectManager;

struct EffectManager : Singleton<EffectManager, &gEffectManager> {
    AnimationBank* grassAnimation;
    ActorModel* grassModel;
    TexturePalette* brownPalette;
    AnimationBank* cricketAnimation;
    ActorModel* cricketModel;
    s32 bank;

    EffectManager();
    ~EffectManager();
    void Load();
    void Clear();
    void Create(s32, Vec*, Vec*, Vec*, Vec*, f32);
    void CreateOnJoint(s32, ActorModel*, u32, Vec*, Vec*, f32);
};

struct ItemMessage {
    s32 sender;
    s32 kind;
    void* data;
    s32 item;
    s32 target;
    s32 type;
    s32 group;
    s32 room;
    Vec position;
    f32 radius;

    ItemMessage(s32 sender, s32 kind, s32 type)
        : sender(sender), kind(kind), data(NULL), item(0), target(-1), type(type), group(-1),
          room(0), position(origin), radius(0.0f) {}

    virtual ~ItemMessage() {}
    s32 Send();
};

struct ParticleHandle;

struct ParticleBank {
    void* commands;
    void* textures;
    void* references;
    void* forms;

    void Clear();
    s32 Load(const char*);
    ParticleHandle Start(s32, s32, s32, bool);
};

struct ObjectEffect : PositionedActor, Task {
    AnimationBank* animation;
    ActorModel* model;
    bool finished;

    ObjectEffect(s32, AnimationBank*, ActorModel*, Vec*, Vec*, TexturePalette*);
    virtual ~ObjectEffect();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 Receive(ItemMessage*);
    static void operator delete(void*);
    static void* operator new(size_t, const char*, s32);
};

struct CricketEffect : ObjectEffect {
    s32 stage;

    CricketEffect(s32 id, AnimationBank* bank, ActorModel* source, Vec* position, Vec* facing)
        : ObjectEffect(id, bank, source, position, facing, NULL), stage(0) {}

    virtual ~CricketEffect();
    virtual s32 Draw(u32);
};

struct EffectEntry {
    enum Flags {
        Follow = 1,
        UseTransform = 2,
        KillFamily = 4
    };

    u8 index;
    u8 flags;
};

#ifdef AWL_HOST
#include "sdk/particles.h"
#else
struct ParticleGenerator {
    u8 data[0x19];
    u8 bank;
    u8 field1A[2];
    u16 id;
};
#endif

struct ParticleHandle {
    ParticleGenerator* generator;
    bool infinite;
    union {
        Vec initialVelocity;
    };

    explicit ParticleHandle(ParticleGenerator*);
    bool IsFinished() const;
    void SetPosition(f32, f32, f32);
    void Face(const Vec*);
    void SetTransform(const Mtx);
};

struct ParticleEffect : PositionedActor, Task {
    u32 endTime;
    const EffectEntry* entry;
    ParticleHandle particle;
    u16 generatorId;

    ParticleEffect(s32, const EffectEntry*);
    ParticleEffect(s32, const EffectEntry*, const ParticleHandle&, Vec*, Vec*, Vec*, Vec*, f32);
    ParticleEffect(s32, const EffectEntry*, const ParticleHandle&, Mtx, Vec*, Vec*, f32);
    virtual ~ParticleEffect();
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    void Stop();
    void SetTransform(const Mtx, const Vec*, const Vec*);
    void SetTransform(const Vec*, const Vec*, const Vec*, const Vec*);
    virtual s32 Receive(ItemMessage*);
    static void* operator new(size_t, const char*, s32);
    static void operator delete(void*);
};

struct LinkedEffect : ParticleEffect {
    Vec* position;
    Vec* facing;
    Vec offset;
    Vec direction;

    LinkedEffect(s32, const EffectEntry*, const ParticleHandle&, Vec*, Vec*, Vec*, Vec*, f32);
    virtual ~LinkedEffect();
    virtual s32 BeginUpdate(u32);
};

struct JointEffect : ParticleEffect {
    ActorModel* model;
    u32 joint;
    Vec offset;
    Vec direction;

    JointEffect(s32, const EffectEntry*, const ParticleHandle&, ActorModel*, u32, Vec*, Vec*, f32);
    virtual ~JointEffect();
    virtual s32 BeginUpdate(u32);
};

struct SharedEffect : ParticleEffect {
    SharedEffect(s32, const EffectEntry*);
    virtual ~SharedEffect();
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
};

// The four model effects follow the thirty particle generators.
enum EffectKind { Grass = 30, BrownGrass, MoleCricket, MovingCricket, EffectCount };

static const EffectEntry effectEntries[EffectCount] = {
    {0, 0},
    {1, EffectEntry::Follow},
    {2, EffectEntry::Follow},
    {3, 0},
    {4, EffectEntry::Follow},
    {5, EffectEntry::Follow},
    {6, EffectEntry::Follow | EffectEntry::UseTransform | EffectEntry::KillFamily},
    {7, EffectEntry::Follow | EffectEntry::UseTransform},
    {8, EffectEntry::Follow},
    {9, EffectEntry::Follow | EffectEntry::UseTransform | EffectEntry::KillFamily},
    {10, EffectEntry::Follow | EffectEntry::KillFamily},
    {11, EffectEntry::Follow | EffectEntry::UseTransform | EffectEntry::KillFamily},
    {12, EffectEntry::Follow | EffectEntry::KillFamily},
    {13, EffectEntry::Follow | EffectEntry::KillFamily},
    {14, EffectEntry::Follow | EffectEntry::KillFamily},
    {15, EffectEntry::KillFamily},
    {16, EffectEntry::KillFamily},
    {17, EffectEntry::Follow | EffectEntry::UseTransform | EffectEntry::KillFamily},
    {18, EffectEntry::Follow},
    {19, EffectEntry::Follow},
    {20, EffectEntry::Follow | EffectEntry::UseTransform | EffectEntry::KillFamily},
    {21, EffectEntry::Follow | EffectEntry::UseTransform | EffectEntry::KillFamily},
    {22, EffectEntry::Follow | EffectEntry::KillFamily},
    {23, EffectEntry::Follow},
    {24, EffectEntry::Follow},
    {25, EffectEntry::Follow},
    {26, EffectEntry::Follow},
    {27, EffectEntry::Follow},
    {28, EffectEntry::Follow},
    {29, EffectEntry::Follow | EffectEntry::UseTransform | EffectEntry::KillFamily},
};

static const Vec sharedEffectOffset = {0.0f, 0.6f, 0.0f};

extern "C" {
f64 atan2(f64, f64);
void psKillAllParticles();
void psKillAllGenerators();
extern ParticleBank* gParticleManager;
void psKillGenerator(ParticleGenerator*);
#ifdef AWL_HOST
void psKillFamily(u16, s32);
#else
void psKillFamily(u16, u8);
#endif
}

#ifdef AWL_HOST
#include "game/ObjectPool.h"
struct EffectPool : ObjectPool {
    void Initialize(u8** slots, u32 capacity, u32 stride, u8* storage) {
        InitializeRingBuffer(this, slots, capacity, stride, storage);
    }
    void Clear() { ReleaseRingBufferStorage(this); }
    void* Allocate(const char*, s32) { return AllocateRingBufferSlot(this); }
    bool Release(void* memory) { return FreeRingBufferSlot(this, static_cast<u8*>(memory)); }
};
#else
struct EffectPool {
    u8** slots;
    u32 capacity;
    u32 stride;
    u8* storage;
    bool ownsSlots;
    bool ownsStorage;
    u16 head;
    u16 tail;
    u8 field16[0xA];

    EffectPool();
    virtual ~EffectPool() { Clear(); }
    void Initialize(u8**, u32, u32, u8*);
    void Clear();
    void* Allocate(const char*, s32);
    bool Release(void*);
};
#endif

static EffectPool effectPool;

inline void* ObjectEffect::operator new(size_t, const char* file, s32 line) {
    return effectPool.Allocate(file, line);
}

inline void* ParticleEffect::operator new(size_t, const char* file, s32 line) {
    return effectPool.Allocate(file, line);
}

static inline s32 FirstEffectId() {
    return EffectManagerId + 1;
}

static inline s32 NextEffectId() {
    static s32 id = FirstEffectId();
    if (++id > 2977) {
        id = FirstEffectId();
    }
    return id;
}

inline void ObjectEffect::operator delete(void* object) {
    effectPool.Release(object);
}

inline void ParticleEffect::operator delete(void* object) {
    effectPool.Release(object);
}

EffectManager::EffectManager()
    : Singleton(this), grassAnimation(NULL), grassModel(NULL), brownPalette(NULL),
      cricketAnimation(NULL), cricketModel(NULL) {
    effectPool.Initialize(NULL, 100, sizeof(JointEffect), NULL);
    Load();
}

EffectManager::~EffectManager() {
    psKillAllParticles();
    psKillAllGenerators();
    Clear();
    ReleaseModel(&grassModel);
    CloseAnimation(&grassAnimation);
    CloseTexturePalette(&brownPalette);
    ReleaseModel(&cricketModel);
    CloseAnimation(&cricketAnimation);
#ifdef AWL_HOST
    AwlClearParticleBank(bank);
#else
    gParticleManager[bank].Clear();
#endif
    effectPool.Clear();
}

void EffectManager::Load() {
    LoadModel(&grassModel, "ha_karitori.act");
    LoadAnimation(&grassAnimation, "ha_karitori.anm");
    LoadTexturePalette(&brownPalette, "ha_karitori_brown.tpl");
    LoadModel(&cricketModel, "molecricket.act");
    LoadAnimation(&cricketAnimation, "molecricket.anm");
    bank = gParticleManager->Load("common");
    TaskManager* tasks = gTasks;
    tasks->Register(new ("ObjectEffect.cpp", 336) SharedEffect(NextEffectId(), &effectEntries[9]),
                    0xd000);
}

void EffectManager::Create(s32 kind, Vec* position, Vec* facing, Vec* offset, Vec* direction,
                           f32 time) {
    if ((!position && !offset) || (!facing && !direction)) {
        return;
    }
    Task* task;
    switch (kind) {
    case Grass:
        task = new ("ObjectEffect.cpp", 356)
            ObjectEffect(NextEffectId(), grassAnimation, grassModel, position, facing, NULL);
        break;
    case BrownGrass:
        task = new ("ObjectEffect.cpp", 359)
            ObjectEffect(NextEffectId(), grassAnimation, grassModel, position, facing, brownPalette);
        break;
    case MoleCricket:
        task = new ("ObjectEffect.cpp", 363) ObjectEffect(
            NextEffectId(), cricketAnimation, cricketModel, position, facing, NULL);
        break;
    case MovingCricket:
        task = new ("ObjectEffect.cpp", 366)
            CricketEffect(NextEffectId(), cricketAnimation, cricketModel, position, facing);
        break;
    default: {
        const EffectEntry* entry = &effectEntries[kind];
        ParticleHandle particle =
            gParticleManager->Start(0, bank, entry->index, entry->flags & EffectEntry::UseTransform);
        if (!particle.generator) {
            return;
        }
        if (!(entry->flags & EffectEntry::Follow)) {
            task = new ("ObjectEffect.cpp", 379) ParticleEffect(
                NextEffectId(), entry, particle, position, facing, offset, direction, time);
        } else {
            task = new ("ObjectEffect.cpp", 383) LinkedEffect(
                NextEffectId(), entry, particle, position, facing, offset, direction, time);
        }
        break;
    }
    }
    if (task) {
        gTasks->Register(task, 0xd000);
    }
}

void EffectManager::CreateOnJoint(s32 kind, ActorModel* model, u32 joint, Vec* offset,
                                  Vec* direction, f32 time) {
    if (!model) {
        return;
    }
    Mtx matrix;
    model->JointMatrix(joint, matrix);
    switch (kind) {
    case Grass:
    case BrownGrass:
    case MoleCricket: {
        Vec position;
        Vec facing = unitZ;
        position.x = matrix[0][3];
        position.y = matrix[1][3];
        position.z = matrix[2][3];
        PSMTXMultVecSR(matrix, &facing, &facing);
        if (offset) {
            PSVECAdd(offset, &position, &position);
        }
        if (direction) {
            PSVECAdd(direction, &facing, &facing);
        }
        Create(kind, NULL, NULL, &position, &facing, time);
        break;
    }
    default: {
        const EffectEntry* entry = &effectEntries[kind];
        ParticleHandle particle =
            gParticleManager->Start(0, bank, entry->index, entry->flags & EffectEntry::UseTransform);
        if (!particle.generator) {
            return;
        }
        Task* task;
        if (!(entry->flags & EffectEntry::Follow)) {
            task = new ("ObjectEffect.cpp", 445)
                ParticleEffect(NextEffectId(), entry, particle, matrix, offset, direction, time);
        } else {
            task = new ("ObjectEffect.cpp", 449) JointEffect(
                NextEffectId(), entry, particle, model, joint, offset, direction, time);
        }
        if (task) {
            gTasks->Register(task, 0xd000);
        }
        break;
    }
    }
}

void EffectManager::Clear() {
    ItemMessage message(EffectManagerId, ClearEffects, EffectActorType);
    message.Send();
}

ObjectEffect::ObjectEffect(s32 id, AnimationBank* bank, ActorModel* source, Vec* position,
                           Vec* facing, TexturePalette* palette)
    : PositionedActor(id, EffectActorType, 0), animation(NULL), model(NULL), finished(false) {
    animation = bank;
    CloneModel(&model, &source);
    model->SetAnimation(bank, 0, 0, 0.0f);
    model->SetLoop(false);
    if (palette) {
        model->SetTexture(255, palette->Entry(0));
    }
    model->Pose()->flags = 0;
    if (facing) {
        f32 yaw = atan2(facing->x, facing->z);
        model->Pose()->SetEuler(0.0f, 57.29578f * yaw, 0.0f);
    }
    if (position) {
        model->Pose()->SetTranslation(position->x, position->y, position->z);
    }
    model->Update();
}

CricketEffect::~CricketEffect() {}

ObjectEffect::~ObjectEffect() {
    ReleaseModel(&model);
}

s32 ObjectEffect::BeginUpdate(u32) {
    finished = model->Advance();
    model->Update();
    gTasks->DrawQueue::Register(this, 0x2065);
    return 0;
}

s32 ObjectEffect::Draw(u32) {
    model->Draw(gCamera->View(), 0);
    if (finished) {
        delete this;
    }
    return 0;
}

s32 ObjectEffect::Receive(ItemMessage* event) {
    if (event->sender != EffectManagerId) {
        return 3;
    }
    switch (event->kind) {
    case ClearEffects:
        delete this;
        return 0;
    }
    return 3;
}

struct ItemDialog {
    u8 data[0x48];
    s32 status;

    bool IsClear() const {
        return status == 0;
    }
};

extern "C" ItemDialog* gDialogTask;

s32 CricketEffect::Draw(u32) {
    model->Draw(gCamera->View(), 0);

    // Stage four destroys the effect, so only these four stages can reach Draw.
    enum LiveStage { Forward, WaitForSet, WaitForClear, Reverse };

    bool advance;
    s32 current = stage;
    switch (static_cast<LiveStage>(current)) {
    case Forward:
        advance = finished;
        break;
    case WaitForSet:
        advance = !gDialogTask->IsClear();
        break;
    case WaitForClear:
        advance = gDialogTask->IsClear();
        break;
    case Reverse:
        advance = finished;
        break;
    }
    if (advance) {
        switch (stage = current + 1) {
        case Reverse:
            model->SetRate(-1.0f);
            break;
        case 4:
            delete this;
            break;
        }
    }
    return 0;
}

LinkedEffect::~LinkedEffect() {}

JointEffect::~JointEffect() {}

SharedEffect::~SharedEffect() {}

LinkedEffect::LinkedEffect(s32 id, const EffectEntry* entry, const ParticleHandle& handle,
                           Vec* point, Vec* axis, Vec* shift, Vec* look, f32 duration)
    : ParticleEffect(id, entry, handle, point, axis, shift, look, duration), position(point),
      facing(axis), offset(*(shift == NULL ? &origin : shift)),
      direction(*(look == NULL ? &origin : look)) {}

JointEffect::JointEffect(s32 id, const EffectEntry* entry, const ParticleHandle& handle,
                         ActorModel* source, u32 index, Vec* shift, Vec* look, f32 duration)
    : ParticleEffect(id, entry, handle, NULL, NULL, shift, look, duration), model(source),
      joint(index), offset(*(shift == NULL ? &origin : shift)),
      direction(*(look == NULL ? &origin : look)) {
    BeginUpdate(0);
}

SharedEffect::SharedEffect(s32 id, const EffectEntry* config) : ParticleEffect(id, config) {}

ParticleEffect::ParticleEffect(s32 id, const EffectEntry* config, const ParticleHandle& handle,
                               Vec* position, Vec* facing, Vec* offset, Vec* direction,
                               f32 duration)
    : PositionedActor(id, EffectActorType, 0),
      endTime(duration <= 0.0f ? 0 : GetFrameTime() + static_cast<u32>(1000.0f * duration)),
      entry(config), particle(handle),
      generatorId(handle.generator == NULL ? 0xffff : handle.generator->id) {
    SetTransform(position, offset, facing, direction);
}

ParticleEffect::ParticleEffect(s32 id, const EffectEntry* config, const ParticleHandle& handle,
                               Mtx matrix, Vec* offset, Vec* direction, f32 duration)
    : PositionedActor(id, EffectActorType, 0),
      endTime(duration <= 0.0f ? 0 : GetFrameTime() + static_cast<u32>(1000.0f * duration)),
      entry(config), particle(handle),
      generatorId(handle.generator == NULL ? 0xffff : handle.generator->id) {
    SetTransform(matrix, offset, direction);
}

ParticleEffect::ParticleEffect(s32 id, const EffectEntry* config)
    : PositionedActor(id, EffectActorType, 0), endTime(0), entry(config), particle(NULL), generatorId(0xffff) {}

ParticleEffect::~ParticleEffect() {}

s32 ParticleEffect::BeginUpdate(u32) {
    return 0;
}

inline void ParticleEffect::Stop() {
    if (!(entry->flags & EffectEntry::KillFamily)) {
        psKillGenerator(particle.generator);
    } else {
#ifdef AWL_HOST
        psKillFamily(particle.generator->id, particle.generator->link);
#else
        psKillFamily(particle.generator->id, particle.generator->bank);
#endif
    }
}

s32 ParticleEffect::Tick(u32 events) {
    if (generatorId != particle.generator->id) {
        delete this;
    } else if (events & 0x100) {
        delete this;
    } else if (particle.IsFinished()) {
        delete this;
    } else if (endTime != 0 && endTime < GetFrameTime()) {
        Stop();
        delete this;
    }
    return 0;
}

s32 ParticleEffect::Receive(ItemMessage* event) {
    if (event->sender != EffectManagerId) {
        return 3;
    }
    switch (event->kind) {
    case ClearEffects:
        delete this;
        return 0;
    }
    return 3;
}

static inline const Vec* Sum(const Vec* a, const Vec* b, Vec& out) {
    const Vec* result;
    if (!a) {
        result = b;
    } else if (!b) {
        result = a;
    } else {
        result = &out;
        PSVECAdd(a, b, &out);
    }
    return result;
}

void ParticleEffect::SetTransform(const Mtx matrix, const Vec* offset, const Vec*) {
    Mtx transform;
    if (!offset) {
        PSMTXCopy(matrix, transform);
    } else {
        Vec shift;
        PSMTXMultVecSR(matrix, offset, &shift);
        PSMTXTransApply(matrix, transform, shift.x, shift.y, shift.z);
    }
    particle.SetTransform(transform);
}

static inline void SetFacing(ParticleHandle& particle, const Vec* facing, const Vec* direction) {
    Vec axis;
    const Vec* forward = Sum(facing, direction, axis);
    if (forward) {
        particle.Face(forward);
    }
}

static inline void ApplyTransform(ParticleHandle& particle, const Vec* position, const Vec* offset,
                                  const Vec* forward, Vec& rotated) {
    Vec transformed, location;
    if (!forward) {
        const Vec* point = Sum(position, offset, location);
        if (point) {
            particle.SetPosition(point->x, point->y, point->z);
        }
    } else {
        Mtx rotation;
        const Vec* shift;
        if (!offset) {
            shift = NULL;
        } else {
            PSMTXRotRad(rotation, 'Y', atan2(forward->x, forward->z));
            PSMTXMultVecSR(rotation, offset, &rotated);
            shift = &rotated;
        }
        const Vec* point = Sum(position, shift, transformed);
        if (point) {
            particle.SetPosition(point->x, point->y, point->z);
        }
        SetFacing(particle, forward, NULL);
    }
}

inline void ParticleEffect::SetTransform(const Vec* position, const Vec* offset, const Vec* facing,
                                         const Vec* direction) {
    Vec rotated;
    Vec axis;
    const Vec* forward;
    if (!facing) {
        forward = direction;
    } else if (!direction) {
        forward = facing;
    } else {
        forward = &axis;
        PSVECAdd(facing, direction, &axis);
    }
    ApplyTransform(particle, position, offset, forward, rotated);
}

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/SaveGame.h"
#include "game/Scene.h"

extern "C" {
bool IsEventActorVisible(EventInterpreter*, s32);
bool IsActorControlledByEvent(EventInterpreter*, s32);
Vec* GetEventSceneActorFacing(EventInterpreter*, s32);
Vec* GetEventSceneActorPosition(EventInterpreter*, s32);
}
#else
struct EventScene {
    bool IsVisible(s32);
    bool IsControlled(s32);
    Vec* Facing(s32);
    Vec* Position(s32);
};

struct EventManager {
    u8 data[0x60];
    EventScene scene;
};

extern EventManager* gEventManager;

struct SaveData {
    u8 data[0x2a2a4];
    RoomId room;
};

extern SaveData* gSaveGame;

struct RoomData {
    u8 data[0x68];
    RoomId room;
};

extern RoomData* gSceneController;
#endif

s32 LinkedEffect::BeginUpdate(u32) {
    SetTransform(position, &offset, facing, &direction);
    return 0;
}

s32 JointEffect::BeginUpdate(u32) {
    Mtx matrix;
    model->JointMatrix(joint, matrix);
    SetTransform(matrix, &offset, &direction);
    return 0;
}

s32 SharedEffect::BeginUpdate(u32) {
    EventManager* events = gEventManager;
    Vec* facing;
    Vec* offsetPtr;
    Vec* position;
    bool visible;
#ifdef AWL_HOST
    if (IsEventActorVisible(&events->script, 5)) {
        visible = true;
    } else if (IsActorControlledByEvent(&events->script, 5)) {
#else
    if (events->scene.IsVisible(5)) {
        visible = true;
    } else if (events->scene.IsControlled(5)) {
#endif
        visible = false;
    } else {
#ifdef AWL_HOST
        if (gSaveGame->rooms[5] == gSceneController->currentMode &&
            SavedResident(gSaveGame, 5)->taskType != 1) {
#else
        RoomId room = gSceneController->room;
        if (gSaveGame->room == room &&
            static_cast<s32>(SavedResident(gSaveGame, 5)->field00[6]) != 1) {
#endif
            visible = true;
        } else {
            visible = false;
        }
    }
    bool expired = !particle.generator || generatorId != particle.generator->id ||
                   particle.IsFinished();
    if (!visible) {
        if (!expired) {
            Stop();
        }
    } else {
        if (expired) {
            particle =
                gParticleManager->Start(0, 0, entry->index, entry->flags & EffectEntry::UseTransform);
            if (particle.generator) {
                generatorId = particle.generator->id;
            } else {
                generatorId = 0xffff;
            }
        }
#ifdef AWL_HOST
        facing = GetEventSceneActorFacing(&events->script, 5);
#else
        facing = events->scene.Facing(5);
#endif
        Vec offset = sharedEffectOffset;
        offsetPtr = &offset;
#ifdef AWL_HOST
        position = GetEventSceneActorPosition(&events->script, 5);
#else
        position = events->scene.Position(5);
#endif
        SetTransform(position, offsetPtr, facing, NULL);
    }
    return 0;
}

s32 SharedEffect::Tick(u32) {
    return 0;
}

#ifdef AWL_HOST
#include "sdk/world.h"

EffectManager* AwlCreateWorldEffects() {
    return new ("SceneWorldMap.cpp", 110) EffectManager;
}

void AwlDestroyWorldEffects(EffectManager* object) {
    delete object;
}
#endif
