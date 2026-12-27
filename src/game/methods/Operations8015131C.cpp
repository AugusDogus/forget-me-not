#include "game/Field.h"
#include "dolphin/mtx.h"

struct WindSway;
struct MapMotion;

struct MotionState {
    f32 value;
    f32 target;
    f32 step;

    void SetTarget(f32 next, f32 speed) {
        target = next;
        step = speed / 30.0f;
    }

    void Reset() {
        SetTarget(0.0f, 1.0f);
    }
};

struct PetSpawn {
    s32 room;
    Vec position;
    s32 angle;
    s32 id;
};

extern "C" {
void __register_global_object(void*, void (*)(void*, s32), void*);
void DestroyObjectPool(void*, s32);
void SetWindSwayMode(WindSway*, s32);
void* ConstructRingBuffer(void*);
extern const PetSpawn savedPetSpawnPoints[];
extern u8 lbl_802C54D0[];
extern u8 lbl_802FC488[];
extern u8 mapSoundPool[];
extern MotionState mapMotionStates[24];

void ConstructMapSoundPool() {
    __register_global_object(ConstructRingBuffer(mapSoundPool), &DestroyObjectPool, lbl_802FC488);
}

WindSway* ConstructWindSway(WindSway* sway) {
    Field<u8*>(sway, 0) = lbl_802C54D0;
    SetWindSwayMode(sway, 0);
    return sway;
}

MotionState* SetMapMotionTarget(MapMotion*, s32 index, f32 target, f32 speed) {
    MotionState* state = &mapMotionStates[index];
    state->SetTarget(target, speed);
    return state;
}

MotionState* ResetMapMotionTarget(MapMotion*, s32 index) {
    MotionState* state = &mapMotionStates[index];
    state->Reset();
    return state;
}

MotionState* SetMapMotionSpeed(MapMotion*, s32 index, f32 speed) {
    MotionState* state = &mapMotionStates[index];
    state->step = speed / 30.0f;
    return state;
}

s32 GetMapMotionStatus(const MapMotion*, s32 index) {
    const MotionState& state = mapMotionStates[index];
    if (state.value == state.target) {
        if (state.value == 0.0f) {
            return 0;
        }
        return 2;
    }
    return 1;
}

const PetSpawn* GetSavedPetSpawn(s32 index) {
    if (index >= 2) {
        return NULL;
    }
    return &savedPetSpawnPoints[index];
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_8015131C = ConstructMapSoundPool;
