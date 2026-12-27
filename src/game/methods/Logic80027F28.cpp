#include "game/Animation.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/LoadQueue.h"
#include "game/Motion.h"
#include "game/ResourceArchive.h"

struct MotionSlot {
    AnimationBank* motion;
    ResourceArchive archive;
    AnimationBank* extra;
};

extern "C" {
extern const char wildAnimalMotionCacheKey[];
MotionSlot motionSlots[73];
s32 GetChapterMotionBank(s32);
}

static inline bool IsWildAnimal(s32 index) {
    switch (index) {
    case 67:
    case 68:
    case 69:
    case 70:
    case 72:
        return true;
    case 71:
    default:
        return false;
    }
}

static inline void CacheMotion(const char* name, const char* source) {
    FileManager* files = FileManager::Instance();
    LoadQueue* queue = LoadQueue::Instance();
    if (source == NULL) {
        source = name;
    }
    if (files->Locate(name) == FileManager::Aram) {
        queue->Reset();
        queue->Cache(name, source);
        queue->Wait();
    }
}

extern "C" void LoadMotionSlot(s32 index, u8 checkChapter) {
    FileManager* files = FileManager::Instance();
    const MotionFiles* paths = &motionBankFiles[index];
    if (!paths->motion) {
        return;
    }
    if (checkChapter) {
        u32 chapter = gClock->Chapter();
        if ((paths->chapters & (1 << chapter)) == 0) {
            return;
        }
    }
    if (IsWildAnimal(index)) {
        CacheMotion(wildAnimalMotionCacheKey, paths->motion);
    }

    LoadAnimation(&motionSlots[index].motion, paths->motion);
    if (static_cast<s32>(files->Size(paths->extra)) > 0) {
        LoadAnimation(&motionSlots[index].extra, paths->extra);
    }
    if (static_cast<s32>(files->Size(paths->archive)) > 0) {
        motionSlots[index].archive.Load(paths->archive);
    }
}

static inline void CloseMotion(s32 index) {
    MotionSlot* slot = &motionSlots[index];
    CloseAnimation(&slot->motion);
    slot->motion = NULL;
    CloseAnimation(&slot->extra);
    motionSlots[index].extra = NULL;
    slot->archive.Close();
}

extern "C" void ReserveWildAnimalMotionCache() {
    FileManager* files = FileManager::Instance();
    AramCache* cache = AramCache::Instance();
    u32 i;
    u32 largest = 0;
    for (i = 0; i < 5; ++i) {
        u32 size = files->Size(wildAnimalMotionPaths[i]);
        if (size > largest) {
            largest = size;
        }
    }
    cache->Reserve(wildAnimalMotionCacheKey, largest);
}

extern "C" void LoadChapterMotionSlots() {
    gClock->Chapter();
    for (s32 i = 0; i < 73; ++i) {
        motionSlots[i].motion = NULL;
        motionSlots[i].extra = NULL;
    }
    for (s32 i = 0; i < 73; ++i) {
        LoadMotionSlot(i, 1);
    }
}

extern "C" void ReleaseMotionSlot(s32 index) {
    CloseMotion(index);
}

extern "C" void ReleaseAllMotionSlots() {
    for (s32 i = 0; i < 73; ++i) {
        CloseMotion(i);
    }
}

extern "C" const MotionStep* GetActorMotionForChapter(s32 actor, s32 motion) {
    return motionBankFiles[GetChapterMotionBank(actor)].entries[motion];
}

extern "C" const MotionStep* GetMotionBankEntry(s32 index, s32 motion) {
    const MotionStep* const* entries = motionBankFiles[index].entries;
    if (entries == NULL) {
        return NULL;
    }
    return entries[motion];
}

struct MotionOptions {
    MotionOptions();
    MotionOptions(s32, s32);
    explicit MotionOptions(s32);

    virtual ~MotionOptions() {}

    s32 kind;
    s32 parameters[2];
};

struct MotionSelectors {
    s32 player, cow, horse, animal;
    u8 field10[4];
    u8 character, selector38, selector41, selector44, selector45;
    u8 selector46, selector47, selector48, selector37, selector39;
};

extern "C" {
const MotionStep* SelectPlayerMotionForState(MotionSelectors*, s32, s32, s32);
const MotionStep* SelectDogMotionForState(u8*, s32, s32);
const MotionStep* SelectResidentActionMotion(u8*, s32, s32, bool, const MotionOptions&);
const MotionStep* SelectHybridPlantMotionForState(u8*, s32, s32);
const MotionStep* SelectCatMotionForState(u8*, s32, s32);
const MotionStep* SelectLizardMotionForState(u8*, s32, s32);
const MotionStep* SelectMouseMotionForState(u8*, s32);
const MotionStep* SelectTanukiMotionForState(u8*, s32, s32, s32);
const MotionStep* SelectTurtleMotionForState(u8*, s32, s32);
const MotionStep* GetDefaultOwlMotion(u8*, s32);
const MotionStep* SelectDarActorMotion(u8*, s32);
const MotionStep* SelectCowMotionForState(s32*, s32, s32);
const MotionStep* SelectSheepGoatMotionForState(s32*, s32, s32);
const MotionStep* SelectHorseMotionForState(s32*, s32, s32, s32, const Vec&, const Vec&);
}

extern "C" const MotionStep* SelectActorMotion(MotionSelectors* self, s32 actor, s32 state, s32 first,
                                         s32 second) {
    const MotionStep* result;
    switch (actor) {
    default:
    case 0:
        result = SelectPlayerMotionForState(self, state, first, second);
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
        result = SelectResidentActionMotion(&self->character, actor, state, first || second, MotionOptions());
        break;
    case 38:
        result = SelectHybridPlantMotionForState(&self->selector38, state, 0);
        break;
    case 70:
        result = SelectHybridPlantMotionForState(&self->selector38, state, 1);
        break;
    case 69:
        result = SelectHybridPlantMotionForState(&self->selector38, state, 2);
        break;
    case 39:
    case 40:
        result = SelectDogMotionForState(&self->selector39, state, 0);
        break;
    case 41:
    case 42:
    case 43:
        result = SelectCatMotionForState(&self->selector41, state, 0);
        break;
    case 44:
        result = SelectLizardMotionForState(&self->selector44, state, 0);
        break;
    case 45:
        result = SelectMouseMotionForState(&self->selector45, state);
        break;
    case 46:
        result = SelectTanukiMotionForState(&self->selector46, state, 0, 0);
        break;
    case 47:
        result = SelectTurtleMotionForState(&self->selector47, state, 0);
        break;
    case 48:
        result = GetDefaultOwlMotion(&self->selector48, state);
        break;
    case 37:
        result = SelectDarActorMotion(&self->selector37, state);
    }
    return result;
}

extern "C" const MotionStep* SelectLivestockMotion(MotionSelectors* self, s32 type, s32 state, s32 mode,
                                         s32 extra) {
    switch (type) {
    default:
        self->cow = type;
        return SelectCowMotionForState(&self->cow, state, mode);
    case 24:
    case 25:
    case 26:
        return SelectSheepGoatMotionForState(&self->animal, state, mode);
    case 27:
        return SelectHorseMotionForState(&self->horse, state, mode, extra, origin, origin);
    }
}

extern "C" const MotionStep* GetVariantMotionEntry(MotionSelectors*, s32 variant, s32 motion) {
    s32 index;
    switch (variant) {
    default:
    case 0:
    case 1:
        index = 43;
        break;
    case 2:
    case 3:
        index = 38;
        break;
    case 4:
    case 5:
        index = 49;
        break;
    case 6:
        index = 9;
        break;
    case 7:
        index = 12;
        break;
    case 8:
        index = 28;
        break;
    case 9:
        index = 29;
        break;
    case 10:
        index = 34;
        break;
    case 11:
        index = 41;
        break;
    case 12:
        index = 50;
        break;
    case 13:
    case 14:
    case 15:
        index = 4;
        break;
    case 16:
    case 17:
    case 18:
        index = 5;
        break;
    case 19:
    case 20:
    case 21:
        index = 6;
        break;
    }
    return motionBankFiles[index].entries[motion];
}

extern "C" const MotionStep* SelectResidentMotionWithOptions(MotionSelectors* self, s32 actor, s32 state, bool mode,
                                         s32 first, s32 second) {
    MotionOptions options(first, second);
    return SelectResidentActionMotion(&self->character, actor, state, mode, options);
}

extern "C" const MotionStep* SelectResidentMotionForVariant(MotionSelectors* self, s32 actor, s32 state, s32 value) {
    MotionOptions options(value);
    return SelectResidentActionMotion(&self->character, actor, state, 0, options);
}
