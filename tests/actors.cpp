#include <cassert>
#include <cmath>
#include <cstring>

#include "game/ActorMovement.h"
#include "game/ActorSpeed.h"
#include "game/FrameEvents.h"

GameClock* gClock;
void* gRuntimeState;
void* gSaveGame;
void* gMapWorldAlias;
static int collisions;
static bool blocked;
static int plays;
static s32 clip;
static s32 variation;
static s32 mode;
static f32 playback;

extern void StartVariant1(VariantMotion*);
extern void StartVariant11_2(VariantMotion*);
extern void StartMotion6(SimpleMotion*);
extern s32 TickMotion2(SimpleMotion*);

extern "C" {
f32 GetCharacterModelScale(s32) { return 0.5f; }
void PlayCatActionMotionAtSpeed(void*, s32 next, s32 variant, f32 rate) {
    ++plays;
    clip = next;
    variation = variant;
    playback = rate;
}
void PlayDogActionMotionAtSpeed(void* model, s32 next, f32 rate, s32 flag) {
    PlayCatActionMotionAtSpeed(model, next, flag, rate);
}
void SetDogModelTextureFrame(void*, s32, s32 next) { mode = next; }
void SetCatModelTextureFrame(void*, s32 next) { mode = next; }
void PlayPetMotionSound(VariantMotion*) {}
void ShowPetReaction(VariantMotion*, s32, f32) {}
void BeginCatWander(VariantMotion*, s32, s32, f32) {}
void PlayDogMotionSound(SimpleMotion*) {}
void ShowDogAffinityReaction(SimpleMotion*, s32, f32) {}
void BeginDogWander(SimpleMotion*, s32, s32, f32) {}

void MoveMapObject(ActorCollision*, const Vec* next, const Vec* previous, Vec* result) {
    ++collisions;
    assert(next == result && previous != result);
    if (blocked) {
        result->x = previous->x;
    }
}

f32 GetMapGroundHeight(void*, const Vec*) { return 3.0f; }
}

void PSVECAdd(const Vec* a, const Vec* b, Vec* out) {
    *out = {a->x + b->x, a->y + b->y, a->z + b->z};
}

void PSVECScale(const Vec* v, Vec* out, f32 scale) {
    *out = {v->x * scale, v->y * scale, v->z * scale};
}

f32 PSVECDistance(const Vec* a, const Vec* b) {
    f32 x = a->x - b->x;
    f32 y = a->y - b->y;
    f32 z = a->z - b->z;
    return std::sqrt(x * x + y * y + z * z);
}

static void CheckSpeeds() {
    const u32 expected[] = {0x3F666666, 0x3FE66666, 0x3F999999, 0x3F199999, 0x3E999999};
    for (s32 id = 44; id <= 48; ++id) {
        f32 speed = ActorSpeed(id).Get();
        u32 bits;
        std::memcpy(&bits, &speed, sizeof(bits));
        assert(bits == expected[id - 44]);
    }
    assert(ActorSpeed(27, ActorSpeed::Group).Get() == groupSpeeds[27]);
    assert(ActorSpeed(4, ActorSpeed::SmallGroup).Get() == smallGroupSpeeds[4]);
}

static void CheckStep() {
    ActorMovement actor = {};
    actor.id = 44;
    actor.heading.x = 1;
    actor.target.x = 2;
    actor.timer = 9;
    actor.Step();
    assert(!collisions && actor.timer == 9);
    actor.moving = 1;
    actor.Step();
    assert(actor.moving && actor.timer == 9 && collisions == 1);
    assert(std::abs(actor.location.vector.x - 0.03f) < 1e-6f && actor.location.vector.y == 3);
    actor.mode = actor.state = 2;
    actor.Step();
    assert(std::abs(actor.location.vector.x - 0.075f) < 1e-6f);
    blocked = true;
    actor.Step();
    assert(!actor.moving && actor.timer == 0 && collisions == 3);
    assert(std::abs(actor.location.vector.x - 0.075f) < 1e-6f);
    blocked = false;
    actor.moving = 1;
    actor.timer = 3;
    actor.target = actor.location.vector;
    actor.target.x += 0.04f;
    actor.Step();
    assert(!actor.moving && actor.timer == 0 && collisions == 4);
    assert(actor.target.x != actor.location.vector.x);
}

static void CheckMotion() {
    GameClock clock;
    gClock = &clock;
    SimpleMotion simple = {};
    StartMotion6(&simple);
    assert(simple.pose.arrived && mode == 4 && clip == 6 && playback == 2 && plays == 1);
    simple.Play(6, 3);
    assert(plays == 1 && simple.speed == 1.5f);
    simple.Restore();
    assert(plays == 2 && mode == 4 && clip == 6);
    for (int i = 0; i < 7; ++i) {
        assert(TickMotion2(&simple) == 0);
    }
    assert(plays == 2);
    assert(TickMotion2(&simple) == 0 && plays == 3 && clip == 2);

    VariantMotion actor = {};
    actor.id = 44;
    StartVariant11_2(&actor);
    assert(actor.status.active && clip == 11 && variation == 2 && plays == 4);
    actor.Restore();
    assert(plays == 5 && clip == 11 && variation == 2);
    clock.Set(0, 0, 0, 0, 6, 0, 0);
    StartVariant1(&actor);
    assert(clip == 1 && variation == 3 && mode == 8);
    clock.Set(0, 0, 0, 0, 7, 0, 0);
    StartVariant1(&actor);
    assert(mode == 0);
    clock.Set(0, 0, 0, 0, 19, 0, 0);
    StartVariant1(&actor);
    assert(mode == 8);
    gClock = NULL;
}

int main() {
    CheckSpeeds();
    CheckStep();
    CheckMotion();
}
