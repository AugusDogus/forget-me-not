#include "game/ActorModel.h"
#include "game/Memory.h"
#include "game/Task.h"

struct AnimationPlayer;

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
typedef ResidentSlot Character;
typedef SmallResidentSlot GroupCharacter;
typedef LargeResidentSlot ExtraCharacter;
typedef RingBuffer CharacterPool;
typedef ResidentSlots CharData;
#else
template <int Size> struct CharacterSlot {
    virtual void Release();
    virtual void Update();

    s32 id;
    s32 variant;
    bool active;
    u8 field0D[7];
    ActorModel* model;
    u8 field18[0x90 - 0x18];
    AnimationPlayer* player;
    u8 field94[Size - 0x94];
};

typedef CharacterSlot<0x17C> Character;
typedef CharacterSlot<0x198> GroupCharacter;
typedef CharacterSlot<0x1AC> ExtraCharacter;

struct CharacterPool {
    u8** slots;
    u32 capacity;
    u32 stride;
    u8* storage;
    u8 field10[0x14];
};

struct CharData {
    u8 field00[0x4C];
    Character residents[39];
    Character variants[2];
    GroupCharacter animals[27];
    GroupCharacter fallback;
    ExtraCharacter primary;
    ExtraCharacter* extras[2];
    u8* catStorage;
    u8* extraStorage[2];
    u8* dogStorage;
    CharacterPool pools[2];
    bool allocated;
    PriorityMask selected;
};
#endif

extern "C" {
s32 GetAlternateModelCharacterId(s32);
u32 GetMaxAnimalModelBytes();
u32 GetMaxPoultryModelBytes();
u32 GetCatModelBytes();
s32 GetDogModelBufferBytes();
u32 GetModelBufferOverhead();
void InitializeRingBuffer(CharacterPool*, u8**, u32, u32, u8*);
void* SetAnimationEventTime(AnimationPlayer*, f32);
void UpdateAnimationEvents(AnimationPlayer*);

Character* FindSelectedResidentModel(CharData* self, s32 id, bool strict) {
    s32 variant = -1;
    for (s32 i = 0; i < 22; ++i) {
        if (id == GetAlternateModelCharacterId(i) && self->selected[i].value != 0) {
            variant = i;
            for (u32 j = 0; j < 2; ++j) {
                Character* slot = &self->variants[j];
                if (slot->active && i == slot->variant) {
                    return slot;
                }
            }
        }
    }
    if (strict) {
        Character* slot = &self->residents[id];
        if (variant == slot->variant) {
            return slot;
        }
        return NULL;
    }
    return &self->residents[id];
}

Character* FindResidentModelByVariant(CharData* self, s32 id, s32 variant) {
    if (variant == -1) {
        return &self->residents[id];
    }
    for (u32 i = 0; i < 2; ++i) {
        Character* slot = &self->variants[i];
        if (variant == slot->variant) {
            return slot;
        }
    }
    return NULL;
}

static inline Character* SelectedCharacter(CharData* self, s32 id) {
    bool selected;
    for (s32 i = 0; i < 22; ++i) {
        if (id == GetAlternateModelCharacterId(i)) {
            selected = self->selected[i].value != 0;
            if (!selected) {
                continue;
            }
            for (u32 j = 0; j < 2; ++j) {
                Character* slot = &self->variants[j];
                if (slot->active && i == slot->variant) {
                    return slot;
                }
            }
        }
    }
    return &self->residents[id];
}

Character* SelectResidentModelVariant(CharData* self, s32 id, s32 variant) {
    if (variant == -1) {
        for (s32 i = 0; i < 22; ++i) {
            if (id == GetAlternateModelCharacterId(i)) {
                self->selected[i].value = 0;
            }
        }
    } else {
        self->selected[variant].Set();
    }
    return SelectedCharacter(self, id);
}

void ReleaseResidentModelVariants(CharData* self) {
    for (u32 i = 0; i < 2; ++i) {
        self->variants[i].Release();
    }
}

s32 GetSelectedResidentVariant(CharData* self, s32 id) {
    for (s32 i = 0; i < 22; ++i) {
        if (self->selected[i].value != 0 && id == GetAlternateModelCharacterId(i)) {
            return i;
        }
    }
    return -1;
}

GroupCharacter* FindDogModelSlot(CharData* self, s32 id) {
    switch (id) {
    case 39:
    case 40:
    default:
        break;
    case 75:
    case 76:
        GroupCharacter* slot = self->animals;
        for (u32 i = 0; i < 27; ++i, ++slot) {
            if (!slot->active) {
                return slot;
            }
        }
        break;
    }
    return &self->fallback;
}

void AllocateAnimalModelStorage(CharData* self) {
    if (!self->allocated) {
        self->allocated = true;
        u32 first = GetMaxAnimalModelBytes();
        u32 second = GetMaxPoultryModelBytes();
        u32 size = GetCatModelBytes();
        u32 groupSize = GetDogModelBufferBytes();
        u32 extra = GetModelBufferOverhead();
        InitializeRingBuffer(&self->pools[0], NULL, 8, first + extra, NULL);
        InitializeRingBuffer(&self->pools[1], NULL, 8, second + extra, NULL);
        self->catStorage = new ("CharData.cpp", 1178) u8[size + extra];
        self->dogStorage = new ("CharData.cpp", 1179) u8[groupSize + extra];
    }
}

u8* GetDogModelStorage(CharData* self, s32 id) {
    u8* storage;
    u32 index;
    switch (id) {
    case 39:
    case 40:
    default:
        return self->dogStorage;
    case 75:
        index = 1;
        break;
    case 76:
        index = 4;
        break;
    }
    storage = self->pools[0].storage;
    return storage + index * GetMaxAnimalModelBytes();
}
}

template <class T> void UpdateCharacters(T* slots, s32 count) {
    T* slot;
    AnimationPlayer* player;
    for (s32 i = 0; i < count; ++i) {
        slot = &slots[i];
        if (slot->active) {
#ifdef AWL_HOST
            slot->Advance();
            player = static_cast<AnimationPlayer*>(slot->playback.effect);
            if (player) {
                SetAnimationEventTime(player, slot->resources.model->Position());
                UpdateAnimationEvents(player);
            }
#else
            slot->Update();
            player = slot->player;
            if (player) {
                SetAnimationEventTime(player, slot->model->Position());
                UpdateAnimationEvents(slot->player);
            }
#endif
        }
    }
}

#ifdef AWL_HOST
extern "C" void UpdateCatModelSlots(ExtraCharacter* slots, s32 count) {
    UpdateCharacters(slots, count);
}

extern "C" void UpdateAnimalModelSlots(GroupCharacter* slots, s32 count) {
    UpdateCharacters(slots, count);
}

extern "C" void UpdateResidentModelSlots(Character* slots, s32 count) {
    UpdateCharacters(slots, count);
}
#else
template void UpdateCharacters(ExtraCharacter*, s32);
template void UpdateCharacters(GroupCharacter*, s32);
template void UpdateCharacters(Character*, s32);
#endif
