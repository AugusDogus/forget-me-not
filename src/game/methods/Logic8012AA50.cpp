#include "game/AnimalMovement.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#endif

struct SoundGroup {
    const u16* effects;
    const u16* streams;
};

extern "C" {
void* GetSoundListener(void*);
void BindSoundListenerVectors(void*, const Vec*, const Vec*, const Vec*, const Vec*);
void sndFXAssignVolGroup2FXId(u16 effect, u8 group);
bool IsSoundIdInGroup(const SoundGroup*, u16 id, const u16* list, u16 end);
extern const SoundGroup lbl_80254638[5];

void UpdateSoundListenerPose(void* view, Vec* position, Vec* direction) {
#ifdef AWL_HOST
    SoundManager* sound = static_cast<SoundManager*>(view);
    BindSoundListenerVectors(GetSoundListener(sound->voices), position, &origin, direction, &axisUp);
#else
    BindSoundListenerVectors(GetSoundListener(Field<void*>(view, 0x54)), position, &origin, direction, &axisUp);
#endif
}

void AssignSoundEffectVolumeGroups() {
    const u16* effect;
    for (u32 group = 0; group < 5; ++group) {
        effect = lbl_80254638[group].effects;
        if (effect != NULL) {
            while (*effect != 0xFFFF) {
                sndFXAssignVolGroup2FXId(*effect, group);
                ++effect;
            }
        }
    }
}

u32 FindSoundSequenceVolumeGroup(u16 id) {
    for (u32 group = 0; group < 5; ++group) {
        if (IsSoundIdInGroup(&lbl_80254638[group], id, lbl_80254638[group].streams, 0xFFFF)) {
            return group;
        }
    }
    return 0xFF;
}

bool IsSoundIdInGroup(const SoundGroup*, u16 id, const u16* list, u16 end) {
    if (list != NULL) {
        while (*list != end) {
            if (id == *list) {
                return true;
            }
            ++list;
        }
    }
    return false;
}
}

static inline void ResetMovement(AnimalMovement* movement) {
    movement->arrived = true;
    movement->mode = 24;
    movement->stall = 0;
    movement->targetId = -1;
}

static inline void ReturnToFarm(AnimalMovement* movement, const Vec& point) {
    if (movement->mode != 11) {
        movement->arrived = false;
        movement->mode = 11;
        movement->target.position = point;
        movement->room = 1;
        movement->stall = 0;
    }
}

extern "C" {

void RedirectAnimalToFarm(AnimalMovement* movement) {
    if (movement->room == 1 && !gMapWorld->InFarm(movement->room, &movement->position)) {
        Vec point;
        if (156.4f > movement->position.x) {
            point.x = 162.3f;
            point.z = 154.1f;
        } else {
            point.x = 193.5f;
            point.z = 157.0f;
        }
        point.y = gMapWorld->RoomHeight(movement->room, &point);
        ResetMovement(movement);
        ReturnToFarm(movement, point);
    }
}

bool TryAnimalMovementPlan(AnimalMovement* movement, const AnimalMovement* previous) {
    AnimalMovement current = *movement;
    bool result = AdvanceAnimalMovement(movement, true);
    *movement = current;
    if (!result) {
        *movement = *previous;
    }
    return result;
}
}
