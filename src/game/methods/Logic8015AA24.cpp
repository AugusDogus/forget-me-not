#include "game/ActorMovement.h"
#include "game/Directions.h"
#include "game/Random.h"
#include "game/VectorMath.h"

struct ActorModel;
struct TexturePalette;

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/WildlifeActor.h"
namespace {
typedef Wildlife::Actor WildlifeTask;
typedef Wildlife::Motion WildlifeState;
typedef SaveGame WildlifeSave;
#else
namespace {
struct WildlifeState {
    u8 field00;
    u8 moving;
    u8 field02[2];
    s32 response;
    s32 previousMode;
    s32 room;
    u32 field10;
    s32 mode;
    u32 state;
    u32 previousState;
    s32 phase;
    s32 timer;
    s32 cooldown;
    s32 angle;
    Vec heading;
    Vec location;
    Vec target;
    Vec nextHeading;
    s32 nextAngle;
    u8 field64;
    u8 alternate;
};

struct WildlifeTask {
    u8 field00[0xC0];
    WildlifeState motion;
    s32 id;
    u8 field12C[0x168 - 0x12C];
    ActorModel* model;
    u8 field16C[8];
    TexturePalette* palette;
    u8 field178[0x280 - 0x178];
    u8 texture[0x18];
};

struct WildlifeSave {
    u8 field00[0x29C78];
    ActorPosition positions[130];

    const ActorPosition& Position(s32 i) const {
        return positions[i];
    }
};
#endif
} // namespace

extern "C" {
extern s32 lbl_80348870;
extern s32 lbl_80348874;
extern s32 lbl_80348888;
extern s32 lbl_8034888C;
extern const s32 lbl_8025595C[24][24];
extern const u8 wildlifeAffinityLevels[2];
void ChooseWildlifeTurnResponse(WildlifeTask*, s32);
void SetWildlifeEscapeTarget(WildlifeTask*, s32);
void SetWildlifeWanderTarget(WildlifeTask*);
s32 GetWildlifeTextureFrame(WildlifeTask*, WildlifeState*);
void SetPetOrWildAnimalEyeExpression(void*, s32, s32);
void ApplyAnimalEyeTexture(void*, ActorModel*, TexturePalette*);
#ifndef AWL_HOST
extern WildlifeSave* gSaveGame;
#endif
extern const Vec wildlifeHomePositions[];
extern const s32 lbl_8025590C[][3];
extern const f32 lbl_80255948[];
extern s32 lbl_80348890;
extern s32 lbl_80348894;
extern s32 lbl_80348898;
f64 atan2(f64, f64);
}

static inline void UpdateTexture(WildlifeTask* self, WildlifeState* state) {
    u8 frame = (u8)GetWildlifeTextureFrame(self, state);
#ifdef AWL_HOST
    SetPetOrWildAnimalEyeExpression(&self->texture, self->species, frame);
    ApplyAnimalEyeTexture(&self->texture, self->body.model, self->body.eyes);
#else
    SetPetOrWildAnimalEyeExpression(self->texture, self->id, frame);
    ApplyAnimalEyeTexture(self->texture, self->model, self->palette);
#endif
}

static inline s32 WrapDegrees(s32 angle) {
    while (angle < 0) {
        angle += 360;
    }
    angle %= 360;
    return angle;
}

static inline s32 Heading(const Vec& direction) {
    return (s32)(57.29578f * (f32)atan2(direction.x, direction.z));
}

static inline bool NearHome(WildlifeState* state) {
    Vec home = wildlifeHomePositions[state->mode];
    return PSVECDistance(&home, &state->location) <= 15.0f;
}

static inline Vec Destination(const Vec& location, Mtx matrix, s32 angle, f32 distance) {
    Vec facing, step, target;
    PSMTXRotRad(matrix, 'y', 0.017453292f * angle);
    PSMTXMultVec(matrix, &unitZ, &facing);
    PSVECScale(&facing, &step, distance);
    PSVECAdd(&step, &location, &target);
    return target;
}

static inline s32 Roll() {
    s32 min = lbl_80348870;
    return min + NextRandom() % (lbl_80348874 - min + 1);
}

// Each row has eight triples of weight, action, and animation variation.
static inline void ChooseAction(WildlifeState* state, s32 row) {
    u8 total = 0;
    s32 roll = Roll();
    for (s32 i = 0; i < 8; ++i) {
        u8 offset = i * 3;
        total += lbl_8025595C[row][offset];
        if (roll <= total) {
            state->state = lbl_8025595C[row][offset + 1];
            state->phase = lbl_8025595C[row][offset + 2];
            break;
        }
    }
}

extern "C" bool ChooseWildlifeIdleAction(WildlifeTask* self) {
    WildlifeState* state = &self->motion;
    switch (state->mode) {
    default:
        ChooseAction(state, 4);
        break;
    case 3:
        // Both idle branches select the same row in the original game.
        if (state->state == 10) {
            ChooseAction(state, 4);
        } else {
            ChooseAction(state, 4);
        }
        if (state->previousState == 3) {
            s32 min = lbl_80348888;
            s32 roll = min + NextRandom() % (lbl_8034888C - min + 1);
            if (roll < 50) {
                state->state = 11;
                state->phase = 1;
            }
        }
        break;
    case 4:
        ChooseAction(state, 14);
        break;
    case 0:
        ChooseAction(state, 17);
        break;
    case 2:
        ChooseAction(state, 0);
        break;
    case 1:
        ChooseAction(state, 11);
        break;
    }
    UpdateTexture(self, state);
    SetWildlifeWanderTarget(self);
    return true;
}

extern "C" bool ChooseWildlifeOuterResponse(WildlifeTask* self, s32 resident, u32 affinity) {
    WildlifeState* state = &self->motion;
    switch (state->mode) {
    default:
        ChooseAction(state, 5);
        break;
    case 3: {
        const u8* levels = wildlifeAffinityLevels;
        if (state->state == 10) {
            ChooseAction(state, 5);
        } else if (affinity <= levels[0]) {
            ChooseAction(state, 6);
        } else if (affinity <= levels[1]) {
            ChooseAction(state, 7);
        } else {
            ChooseAction(state, 8);
        }
        break;
    }
    case 4:
        ChooseAction(state, 15);
        break;
    case 0:
        SetWildlifeEscapeTarget(self, resident);
        break;
    case 2: {
        const u8* levels = wildlifeAffinityLevels;
        if (affinity <= *levels++) {
            ChooseWildlifeTurnResponse(self, resident);
        } else if (affinity <= *levels) {
            ChooseWildlifeTurnResponse(self, resident);
        } else {
            ChooseAction(state, 1);
        }
        break;
    }
    case 1: {
        const u8* levels = wildlifeAffinityLevels;
        if (affinity <= *levels++) {
            ChooseWildlifeTurnResponse(self, resident);
        } else if (affinity <= *levels) {
            ChooseWildlifeTurnResponse(self, resident);
        } else {
            ChooseAction(state, 12);
        }
        break;
    }
    }
    UpdateTexture(self, state);
    SetWildlifeWanderTarget(self);
    return true;
}

extern "C" bool ChooseWildlifeInnerResponse(WildlifeTask* self, s32 resident, u32 affinity) {
    WildlifeState* state = &self->motion;
    switch (state->mode) {
    default:
        ChooseAction(state, 9);
        break;
    case 3: {
        const u8* levels = wildlifeAffinityLevels;
        if (state->state == 10) {
            ChooseAction(state, 9);
        } else if (affinity <= levels[0]) {
            ChooseWildlifeTurnResponse(self, resident);
        } else if (affinity <= levels[1]) {
            ChooseWildlifeTurnResponse(self, resident);
        } else {
            ChooseAction(state, 8);
        }
        break;
    }
    case 4:
        ChooseAction(state, 16);
        break;
    case 0: {
        const u8* levels = wildlifeAffinityLevels;
        if (affinity <= *levels++) {
            ChooseAction(state, 21);
        } else if (affinity <= *levels) {
            ChooseAction(state, 22);
        } else {
            ChooseAction(state, 23);
        }
        break;
    }
    case 2: {
        const u8* levels = wildlifeAffinityLevels;
        if (affinity <= *levels++) {
            SetWildlifeEscapeTarget(self, resident);
        } else if (affinity <= *levels) {
            SetWildlifeEscapeTarget(self, resident);
        } else {
            ChooseAction(state, 1);
        }
        break;
    }
    case 1: {
        const u8* levels = wildlifeAffinityLevels;
        if (affinity <= *levels++) {
            SetWildlifeEscapeTarget(self, resident);
        } else if (affinity <= *levels) {
            SetWildlifeEscapeTarget(self, resident);
        } else {
            ChooseAction(state, 13);
        }
        break;
    }
    }
    UpdateTexture(self, state);
    SetWildlifeWanderTarget(self);
    return true;
}

static inline s32 RelativeSide(WildlifeState* state, Vec other, s32 facing) {
    Vec delta;
    PSVECSubtract(&other, &state->location, &delta);
    s32 difference = facing - Heading(delta);
    s32 angle = lbl_8025590C[state->mode][0];
    if ((difference >= 0 && angle / 2 > difference) ||
        (360 - angle / 2 <= difference && difference < 360)) {
        return 0;
    }
    if (difference < 180) {
        return 2;
    }
    return 1;
}

extern "C" void ChooseWildlifeTurnResponse(WildlifeTask* self, s32 resident) {
    WildlifeState* state = &self->motion;
    ActorPosition other;
#ifdef AWL_HOST
    other.vector = gSaveGame->positions[resident];
#else
    other = gSaveGame->positions[resident];
#endif
    s32 side = RelativeSide(state, other.vector, state->angle);
    switch (state->mode) {
    case 3:
        state->state = 4;
        state->phase = 1;
        break;
    case 2:
        if (side == 0) {
            state->state = 0;
            state->phase = 0;
            PSVECSubtract(&other.vector, &state->heading, &state->heading);
        } else if (side == 1) {
            state->state = 4;
            state->phase = 1;
            state->alternate = 1;
            PSVECSubtract(&other.vector, &state->heading, &state->heading);
            Mtx matrix;
            PSMTXRotRad(matrix, 'y', -1.5707964f);
            PSMTXMultVec(matrix, &state->heading, &state->heading);
            state->angle = WrapDegrees(Heading(state->heading));
        } else {
            state->state = 4;
            state->phase = 1;
            state->alternate = 0;
            PSVECSubtract(&other.vector, &state->heading, &state->heading);
            Mtx matrix;
            PSMTXRotRad(matrix, 'y', 1.5707964f);
            PSMTXMultVec(matrix, &state->heading, &state->heading);
            state->angle = WrapDegrees(Heading(state->heading));
        }
        break;
    case 1:
        state->state = 0;
        state->phase = 0;
        break;
    case 4:
    case 0:
        break;
    }
    UpdateTexture(self, state);
    s32 min = lbl_80348890;
    state->cooldown = min + NextRandom() % (lbl_80348894 - min + 1);
}

extern "C" void SetWildlifeEscapeTarget(WildlifeTask* self, s32 resident) {
    WildlifeSave* save = gSaveGame;
    WildlifeState* state = &self->motion;
    switch (state->mode) {
    case 3:
        break;
    case 2:
        state->state = 2;
        state->phase = 0;
        break;
    case 1:
        state->state = 1;
        state->phase = 0;
        break;
    case 0:
        break;
    }
    UpdateTexture(self, state);

    Mtx matrix;
    ActorPosition other;
#ifdef AWL_HOST
    other.vector = save->positions[resident];
#else
    other = save->Position(resident);
#endif
    PSVECSubtract(&state->location, &other.vector, &state->heading);
    bool close = NearHome(state);
    if (!close) {
        Vec home = wildlifeHomePositions[state->mode];
        PSVECSubtract(&home, &state->location, &state->heading);
    }
    state->angle = WrapDegrees(Heading(state->heading));
    Vec target = Destination(state->location, matrix, state->angle, lbl_80255948[state->mode]);
    state->target = target;
    state->nextHeading = state->heading;
    state->nextAngle = state->angle;
    state->moving = 1;
}

extern "C" void SetWildlifeWanderTarget(WildlifeTask* self) {
    WildlifeState* state = &self->motion;
    state->nextAngle = state->angle;
    state->moving = 0;
    switch (state->mode) {
    default:
        return;
    case 3:
        if ((s32)state->state != 1) {
            return;
        }
        break;
    case 4:
        return;
    case 0:
        if ((s32)state->state != 1) {
            return;
        }
        break;
    case 2:
        if ((s32)state->state != 1 && (s32)state->state != 2) {
            return;
        }
        break;
    case 1:
        if ((s32)state->state != 1) {
            return;
        }
        break;
    }

    Mtx matrix;
    Vec delta;
    s32 angle;
    if (NearHome(state)) {
        u32 random = NextRandom() % (lbl_80348898 + 1);
        angle = random;
    } else {
        delta = wildlifeHomePositions[state->mode];
        PSVECSubtract(&delta, &state->location, &delta);
        angle = Heading(delta);
    }
    angle = WrapDegrees(angle);
    Vec target = Destination(state->location, matrix, angle, lbl_80255948[state->mode]);
    state->target = target;
    PSVECSubtract(&state->target, &state->location, &delta);
    PSVECNormalize(&delta, &delta);
    state->nextHeading = delta;
    state->nextAngle = WrapDegrees(Heading(state->nextHeading));
    if (0.0f != state->nextHeading.x || 0.0f != state->nextHeading.z) {
        PSVECNormalize(&state->nextHeading, &state->nextHeading);
    }
    state->heading = state->nextHeading;
    state->angle = state->nextAngle;
    state->moving = 1;
}

extern "C" s32 GetWildlifeTextureFrame(WildlifeTask*, WildlifeState* state) {
    // Keep the distinct action cases, including the ones using the default texture.
    s32 frame = 0;
    switch (state->mode) {
    case 3: {
        s32 value;
        switch ((s32)state->state) {
        default:
            value = 0;
            break;
        case 0:
            value = 0;
            break;
        case 1:
            value = 0;
            break;
        case 2:
            value = 0;
            break;
        case 3:
            value = 0;
            break;
        case 4:
            value = 0;
            break;
        case 5:
            value = 0;
            break;
        case 6:
            value = 0;
            break;
        case 7:
            value = 0;
            break;
        case 8:
            value = 0;
            break;
        case 9:
            value = 0;
            break;
        case 10:
            value = 4;
            break;
        case 11:
            value = 5;
            break;
        }
        frame = value;
        break;
    }
    case 2: {
        s32 value;
        switch ((s32)state->state) {
        default:
            value = 0;
            break;
        case 0:
            value = 0;
            break;
        case 1:
            value = 0;
            break;
        case 2:
            value = 0;
            break;
        case 3:
            value = 0;
            break;
        case 4:
            value = 0;
            break;
        case 5:
            value = 0;
            break;
        case 6:
            value = 0;
            break;
        case 7:
            value = 0;
            break;
        case 8:
            value = 0;
            break;
        }
        frame = value;
        break;
    }
    case 0: {
        s32 value;
        switch ((s32)state->state) {
        default:
            value = 0;
            break;
        case 0:
            value = 0;
            break;
        case 1:
            value = 0;
            break;
        case 2:
            value = 0;
            break;
        case 3:
            value = 0;
            break;
        case 4:
            value = 0;
            break;
        case 5:
            value = 0;
            break;
        case 6:
            value = 0;
            break;
        case 7:
            value = 0;
            break;
        case 8:
            value = 0;
            break;
        }
        frame = value;
        break;
    }
    case 4: {
        s32 value;
        switch ((s32)state->state) {
        default:
            value = 0;
            break;
        case 0:
            value = 0;
            break;
        case 1:
            value = 4;
            break;
        case 2:
            value = 0;
            break;
        case 3:
            value = 0;
            break;
        case 4:
            value = 0;
            break;
        }
        frame = value;
        break;
    }
    case 1: {
        s32 value;
        switch ((s32)state->state) {
        default:
            value = 0;
            break;
        case 0:
            value = 0;
            break;
        case 1:
            value = 0;
            break;
        case 2:
            value = 0;
            break;
        case 3:
            value = 0;
            break;
        case 4:
            value = 0;
            break;
        case 5:
            value = 0;
            break;
        }
        frame = value;
        break;
    }
    }
    return frame;
}
