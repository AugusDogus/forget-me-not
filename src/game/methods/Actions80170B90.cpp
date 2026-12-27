#include "game/Field.h"
#include "game/FishingMotion.h"
#include "game/Memory.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/FishingManager.h"
#endif

struct Task;
struct TaskManager;

extern "C" {
s32 PlaySoundEffect(void*, s32, s32);
FishingTask* ConstructFishingTask(void*, s32);
void RegisterScheduledTask(TaskManager*, Task*, u32);
extern void* gSoundManager;
extern TaskManager* gTasksAlias;

void PlayBobberSplashSound(FishingTask*) {
    PlaySoundEffect(gSoundManager, 0x12C, 0);
}

void PlayFishSplashSound() {
    PlaySoundEffect(gSoundManager, 0x129, 0);
}

void BeginFishingBobberSettling(FishingTask* self) {
    self->mode = 1;
#ifdef AWL_HOST
    self->motion.onWater = true;
#else
    self->onWater = true;
#endif
    self->phase = 1440;
}

s32 CheckFishingBobberSettled(FishingTask* self) {
    if (self->phase <= 0) {
        ChangeFishingBobberState(self, 3);
    }
    return 0;
}

s32 CheckBobberNibbleFinished(FishingTask* self) {
    if (self->phase < 360) {
        return 0;
    }
    ChangeFishingBobberState(self, 3);
    return 0;
}

s32 CheckBobberBiteFinished(FishingTask* self) {
    if (self->phase < 260) {
        return 0;
    }
    ChangeFishingBobberState(self, 3);
    return 0;
}

#ifdef AWL_HOST
s32 TryStartFishingCast(FishingManager* self) {
    if (self->state != FishingCatch::Idle) return 0;
    self->state = FishingCatch::Casting;
    PrepareFishingCast(self);
    return 1;
}

void CreateFishingActor(FishingManager* self) {
    DeleteFishingActor(self);
    self->fish = new ("FishingManager.cpp", 202) FishingTask;
    gTasks->Register(self->fish, 0x9000);
}
#else
s32 TryStartFishingCast(FishingManager* self) {
    if (Field<FishingCatch::State>(self, 0x88) != FishingCatch::Idle) {
        return 0;
    }
    Field<FishingCatch::State>(self, 0x88) = FishingCatch::Casting;
    PrepareFishingCast(self);
    return 1;
}

void CreateFishingActor(FishingManager* self) {
    if (Field<FishingTask*>(self, 0x50)) {
        DeleteFishingActor(self);
    }
    void* storage = operator new(0x338, "FishingManager.cpp", 202);
    FishingTask* actor = static_cast<FishingTask*>(storage);
    if (actor) {
        actor = ConstructFishingTask(storage, 1);
    }
    Field<FishingTask*>(self, 0x50) = actor;
    u8* task = reinterpret_cast<u8*>(Field<FishingTask*>(self, 0x50));
    if (task) {
        task += 0x70;
    }
    RegisterScheduledTask(gTasksAlias, reinterpret_cast<Task*>(task), 0x9000);
}
#endif

}

#include "game/GameTime.h"
#include "game/Preload.h"
#include "game/Scene.h"

#ifndef AWL_HOST
struct FishingView : OrbitCamera, Task {
    FishingView();
    virtual ~FishingView();
    virtual s32 BeginUpdate(u32 events);

    FishingViewMotion motion;
};

struct FishingManager : Task {
    FishingView* view;
    FishingTask* fish;
    FishingCatch cast;
    Vec direction;
};
#endif

extern "C" {
void LoadFishingCatchModel(FishingTask*, u32);
void GXLoadTexObjPreLoaded(GXTexObj*, GXTexRegion*, GXTexMapID);
void HSD_PadRumbleRemoveAll();
u32 GetGameTimeChapter(const GameTime*);
void ResetChapterStartScene(u32);
bool RequestChapterStartEvent(void*);
void ClearPackedArray(PackedArray*);
extern void* gEventManager;
extern GameTime* gClockAlias;

void ChooseFishForArea(FishingManager* self) {
    FishingCatch& cast = self->cast;
    cast.species = RollFishSpecies(self, cast.area);
    cast.fishIndex = RollFishSize(self, cast.species);
    if (self->fish) {
        LoadFishingCatchModel(self->fish, cast.fishIndex);
    }
}

void SetFishingCastView(FishingManager* self) {
#ifdef AWL_HOST
    self->view->mode = 0;
    CopyVector(&self->view->direction, &self->direction);
#else
    self->view->motion.mode = 0;
    CopyVector(&self->view->motion.direction, &self->direction);
#endif
}

void BindPreloadedTexture(PreloadTexture* self, GXTexMapID map) {
    GXLoadTexObjPreLoaded(&self->texture, &self->region, map);
}

void InitializePreloadBank(PreloadBank* self, u32 base, u32 capacity) {
    self->base = base;
    self->capacity = capacity;
    self->used = 0;
}

u32 AllocatePreloadBankSpace(PreloadBank* self, u32 size) {
    u32 offset = self->used;
    self->used += size;
    return self->base + offset;
}

void StopAllRumble() {
    HSD_PadRumbleRemoveAll();
}

void PrepareChapterOpening(SceneController* self) {
    self->restrictTasks = true;
    RequestChapterStartEvent(gEventManager);
}

void FinishChapterOpening(SceneController* self) {
    self->restrictTasks = false;
    ClearPackedArray(&gTasksAlias->blocked);
    ResetChapterStartScene(GetGameTimeChapter(gClockAlias));
}
}

struct ArenaBlock {
    enum State { Unused, Free, Used, Marked };

    u8* base;
    u32 size;
    ArenaBlock* next;
    State state;
    u32 stamp;

    virtual ~ArenaBlock();
};

struct MemoryArena {
    u8* base;
    u32 size;
    ArenaBlock* blocks;
    u16 count;
    ArenaBlock* first;
    ArenaBlock* last;
    ArenaBlock* spare;
    bool marked;
};

#ifdef AWL_HOST
#include "game/RingBuffer.h"
#else
struct RingBuffer {
    u8** slots;
    u32 capacity;
    u32 stride;
    u8* storage;
    bool ownsSlots;
    bool ownsStorage;
    u16 head;
    u16 tail;
};
#endif

extern "C" {
void ResetMemoryArena(MemoryArena*);

void* TakeLowArenaBlock(ArenaBlock* self, bool marked) {
    self->state = !marked ? ArenaBlock::Used : ArenaBlock::Marked;
    return self->base;
}

void* TakeHighArenaBlock(ArenaBlock* self, bool marked) {
    self->state = !marked ? ArenaBlock::Used : ArenaBlock::Marked;
    return self->base - self->size;
}

void InitializeMemoryArena(MemoryArena* self, u8* base, u32 size, ArenaBlock* blocks, u16 count) {
    self->base = base;
    self->size = size;
    self->blocks = blocks;
    self->count = count;
    ResetMemoryArena(self);
}

ArenaBlock* PopSpareArenaBlock(MemoryArena* self) {
    ArenaBlock* block = self->spare;
    if (block) {
        self->spare = block->next;
    }
    return block;
}

u8* GetHighArenaBlockAddress(const ArenaBlock* self) {
    return self->base - self->size;
}

void ReleaseRingBufferStorage(RingBuffer* self) {
    if (self->ownsSlots) {
        delete[] self->slots;
        self->slots = NULL;
        self->ownsSlots = false;
    }
    if (self->ownsStorage) {
        delete[] self->storage;
        self->storage = NULL;
        self->ownsStorage = false;
    }
}
}

namespace {
inline void OrderBounds(f32& min, f32& max) {
    if (min > max) {
        f32 previous = min;
        min = max;
        max = previous;
    }
}
} // namespace

#ifdef AWL_HOST
extern "C" void SetOrbitCameraBounds(OrbitView* self, Vec* first, Vec* second) {
#else
extern "C" void SetOrbitCameraBounds(OrbitCamera* self, Vec* first, Vec* second) {
#endif
    CopyVector(&self->minimum, first);
    CopyVector(&self->maximum, second);
    OrderBounds(self->minimum.x, self->maximum.x);
    OrderBounds(self->minimum.y, self->maximum.y);
    OrderBounds(self->minimum.z, self->maximum.z);
}

extern "C" {
void __dl__FPv(void*);
MotionBlend* ConstructMotionBlend(MotionBlend*);
void DestroyMotionBlend(MotionBlend*, s32);
void ReleaseMotionModels(MotionSequence*);

MotionSequence* ConstructMotionSequence(MotionSequence* self) {
    ConstructMotionBlend(&self->primary);
    ConstructMotionBlend(&self->secondary);
    ResetMotionSequence(self);
    return self;
}

MotionSequence* DestroyMotionSequence(MotionSequence* self, s16 release) {
    if (self) {
        ReleaseMotionModels(self);
        DestroyMotionBlend(&self->secondary, -1);
        DestroyMotionBlend(&self->primary, -1);
        if (release > 0) {
            __dl__FPv(self);
        }
    }
    return self;
}

void StartModelMotionSequence(MotionSequence* self, ActorModel** model, MotionBank* banks,
                              const MotionStep* motion, void* expression) {
    self->model = *model;
    self->banks = banks;
    self->expression = expression;
    SelectMotionSequence(self, motion);
    self->effect = NULL;
    StartMotionStep(self);
}

void SetMotionSequenceWithObject(MotionSequence* self, const MotionStep* motion, GplInstance* object) {
    SetMotionChildObject(self, object);
    bool changed;
    if (self->first == motion) {
        changed = false;
    } else {
        self->SetSequence(motion);
        changed = true;
    }
    if (changed) {
        StartMotionStep(self);
    }
}
}
