#include "game/MapWorld.h"
#ifdef AWL_HOST
#include "game/PlayerActor.h"
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
#else
#include "game/Field.h"
#endif

struct AnimationEvent;

struct EventFrame {
    f32 time;
    u8 count;
    AnimationEvent** events;

    AnimationEvent* At(s32 index) const {
        return events[index];
    }
};

struct EventTrack {
    u32 count;
    EventFrame* frames;
};

#ifndef AWL_HOST
struct AnimationPlayer {
    EventTrack* track;
    f32 current;
    f32 previous;
    Vec* position;
    Vec* direction;
    void* model;
};
#endif

extern "C" {
void DispatchAnimationFrameEvents(AnimationPlayer*, EventFrame*);
s32 FindAnimationEventFrame(AnimationPlayer*, f32);

void UpdateAnimationEvents(AnimationPlayer* self) {
    if (!self->track)
        return;
    s32 previous = FindAnimationEventFrame(self, self->previous);
    s32 current = FindAnimationEventFrame(self, self->current);
    if (previous == current)
        return;
    if (previous < current) {
        for (s32 i = previous + 1; i <= current; ++i)
            DispatchAnimationFrameEvents(self, &self->track->frames[i]);
    } else {
        for (u32 i = previous + 1; i < self->track->count; ++i)
            DispatchAnimationFrameEvents(self, &self->track->frames[i]);
        for (s32 i = 0; i <= current; ++i)
            DispatchAnimationFrameEvents(self, &self->track->frames[i]);
    }
}

s32 FindAnimationEventFrame(AnimationPlayer* self, f32 time) {
    for (s32 i = self->track->count - 1; i >= 0; --i) {
        if (self->track->frames[i].time <= time)
            return i;
    }
    return -1;
}
}

#ifndef AWL_HOST
enum FrameActorId { LastActor = 64 };
#endif

enum AnimationEventKind { JointEffect = 2, PositionEffect = 3, ActorEffect = 9 };

struct ActorEffectData {
    s32 type;
    s32 actor;
    f32 height;
    f32 scale;
    u8 flags;
};

struct AnimationEvent {
    u32 kind;

    union {
        struct {
            s32 type;
            u8 joint;
            Vec offset;
            f32 time;
        } effect;

        u16 sound;
        u8 value;
        ActorEffectData actorEffect;
    };
};

#ifdef AWL_HOST
struct IconManager;
#else
struct ActorLocations {
    u8 prefix[0x29C78];
    Vec positions[LastActor + 1];

    Vec* Position(FrameActorId actor) {
        return &positions[actor];
    }
};
#endif

struct EffectManager;
struct SoundVoice;

extern "C" {
#ifdef AWL_HOST
extern IconManager* gIconManager;
void CreateCurrentRoomObjectIcon(IconManager*, s32, const Vec*, bool, f32, f32);
#else
extern ActorLocations* gSaveGame;
extern void* gIconManager;
#endif
extern EffectManager* gEffectManager;
#ifndef AWL_HOST
extern void* gSoundManager;
u32 PlaySoundEffect(void*, u16, u32);
SoundVoice* FindNextSoundEffectVoice(void*, u16, SoundVoice*);
u8 ReleaseSoundEffectVoice(SoundVoice*);
#endif
void CreateEffectOnJoint(EffectManager*, s32, void*, u32, Vec*, Vec*, f32);
void CreateWorldEffect(EffectManager*, s32, Vec*, Vec*, Vec*, Vec*, f32);
s32 PlayGroundStep(AnimationPlayer*, u8);
s32 PlayGroundStepVariant(AnimationPlayer*, u8);
#ifndef AWL_HOST
void CreateCurrentRoomObjectIcon(void*, s32, Vec*, f32, f32, s32);
#endif
s32 PlayRumblePattern(s32);
void TrySpawnGroundStepEffect(AnimationPlayer*, u32);
f64 atan2(f64, f64);

void DispatchAnimationFrameEvents(AnimationPlayer* self, EventFrame* frame) {
    for (s32 i = 0; i < frame->count; ++i) {
        AnimationEvent* event = frame->At(i);
        switch (event->kind) {
        case 0:
            PlaySoundEffect(gSoundManager, event->sound, 0);
            break;
        case 1: {
#ifdef AWL_HOST
            SoundVoice* voice = FindNextSoundEffectVoice(gSoundManager->voices, event->sound, NULL);
#else
            SoundVoice* voice = FindNextSoundEffectVoice(Field<void*>(gSoundManager, 0x54), event->sound, NULL);
#endif
            if (voice)
                ReleaseSoundEffectVoice(voice);
            break;
        }
        case JointEffect:
            CreateEffectOnJoint(gEffectManager, event->effect.type, self->model, event->effect.joint,
                        &event->effect.offset, NULL, event->effect.time);
            break;
        case PositionEffect: {
            Mtx rotation;
            Vec position;
            PSMTXRotRad(rotation, 'y', atan2(self->direction->x, self->direction->z));
            PSMTXMultVec(rotation, &event->effect.offset, &position);
            PSVECAdd(&position, self->position, &position);
            CreateWorldEffect(gEffectManager, event->effect.type, &position, self->direction, NULL, NULL,
                        event->effect.time);
            break;
        }
        case 5:
            PlayGroundStep(self, 0);
            break;
        case 4:
            PlayGroundStep(self, 1);
            break;
        case 6:
            PlayGroundStepVariant(self, 0);
            break;
        case 7:
            PlayGroundStepVariant(self, 1);
            break;
        case ActorEffect:
#ifdef AWL_HOST
            CreateCurrentRoomObjectIcon(gIconManager, event->actorEffect.type,
                        &gSaveGame->positions[event->actorEffect.actor], event->actorEffect.flags != 0,
                        event->actorEffect.height, event->actorEffect.scale);
#else
            CreateCurrentRoomObjectIcon(gIconManager, event->actorEffect.type,
                        gSaveGame->Position(static_cast<FrameActorId>(event->actorEffect.actor)),
                        event->actorEffect.height, event->actorEffect.scale,
                        event->actorEffect.flags);
#endif
            break;
        case 10:
            PlayRumblePattern(event->value);
            break;
        case 8:
            TrySpawnGroundStepEffect(self, gMapWorld->GroundFlags(self->position));
            break;
        case 11:
        case 12:
            break;
        }
    }
}
}

// Event records store just the payload for their kind.
struct ActorEvent {
    u32 kind;
    ActorEffectData actorEffect;
};

extern "C" {
extern AnimationEvent lbl_80348570, lbl_80348578;
extern AnimationEvent *lbl_803484F4[], *lbl_803484FC[], *lbl_80348504[];
extern AnimationEvent *lbl_80348520[], *lbl_80348540[], *lbl_80348548[];
extern AnimationEvent *lbl_80348550[], *lbl_80348564[], *lbl_80348590[];
extern AnimationEvent *lbl_8034859C[], *lbl_803485A8[], *lbl_803485BC[];
extern AnimationEvent *lbl_803485D4[], *lbl_803485EC[], *lbl_803485F0[];
extern AnimationEvent *lbl_8034860C[], *lbl_80348610[], *lbl_80348618[];
extern AnimationEvent *lbl_8034863C[], *lbl_80348650[], *lbl_80348664[];
extern AnimationEvent *lbl_80348678[], *lbl_8034867C[], *lbl_8034868C[];
extern AnimationEvent *lbl_803486A0[], *lbl_803486B4[], *lbl_803486C8[];
extern AnimationEvent *lbl_803486D4[], *lbl_803486F4[], *lbl_80348700[];
extern AnimationEvent *lbl_8034870C[], *lbl_80348718[], *lbl_80348744[];
extern AnimationEvent *lbl_80348758[], *lbl_8034876C[], *lbl_80348780[];
extern AnimationEvent *lbl_80348794[], *lbl_803487A8[], *lbl_803487BC[];
extern AnimationEvent *lbl_803487D0[];

extern EventTrack lbl_80348508, lbl_80348510, lbl_80348528, lbl_80348554, lbl_8034855C;
extern EventTrack lbl_80348580, lbl_80348594, lbl_803485A0, lbl_803485AC, lbl_803485C4;
extern EventTrack lbl_803485DC, lbl_803485F4, lbl_8034861C, lbl_80348624, lbl_8034862C;
extern EventTrack lbl_80348640, lbl_80348654, lbl_80348668, lbl_80348680, lbl_80348690;
extern EventTrack lbl_80348568, lbl_803486A4, lbl_803486B8, lbl_803486DC, lbl_803486E4;
extern EventTrack lbl_8034871C, lbl_80348724, lbl_8034872C, lbl_80348734, lbl_80348748;
extern EventTrack lbl_8034875C, lbl_80348770, lbl_80348784, lbl_80348798, lbl_803487AC;
extern EventTrack lbl_803487C0, lbl_803487D4;

// Suffixes follow the track index, including the separate entry for track 20.
EventFrame frames00[] = {{10.0f, 1, lbl_803484FC}, {20.0f, 1, lbl_803484FC}};
EventFrame frames01[] = {{0.0f, 1, lbl_80348504}, {23.0f, 1, lbl_80348504}};
AnimationEvent effect02 = {PositionEffect, {3, 0, {0.0f, 0.0f, 0.5f}, 0.0f}};
EventFrame frames02[] = {{20.0f, 2, lbl_80348520}};
AnimationEvent effect03 = {JointEffect, {1, 23, {-0.293f, 0.514f, -0.573f}, 0.8f}};
AnimationEvent effect04 = {JointEffect, {2, 23, {-0.293f, 0.514f, -0.573f}, 0.8f}};
EventFrame frames03[] = {{30.0f, 2, lbl_80348540}, {54.0f, 1, lbl_80348550}};
EventFrame frames04[] = {{30.0f, 2, lbl_80348548}, {54.0f, 1, lbl_80348550}};
AnimationEvent effect20 = {JointEffect, {27, 23, {-0.293f, 0.514f, -0.573f}, 0.8f}};
EventFrame frames20[] = {{30.0f, 1, lbl_80348564}};
AnimationEvent effect05 = {PositionEffect, {0, 0, {0.0f, 0.0f, 0.857f}, 0.0f}};
AnimationEvent* events05[] = {&effect05, &lbl_80348570, &lbl_80348578};
EventFrame frames05[] = {{11.0f, 3, events05}};
EventFrame frames06[] = {{25.0f, 1, lbl_80348590}, {35.0f, 1, lbl_80348590}};
AnimationEvent effect07 = {JointEffect, {12, 45, {0.0f, 0.0f, 0.5f}, 2.0f}};
EventFrame frames07[] = {{1.0f, 1, lbl_8034859C}, {2.0f, 1, lbl_803484F4}};
AnimationEvent effect08 = {JointEffect, {13, 45, {0.0f, 0.0f, 0.5f}, 0.0f}};
EventFrame frames08[] = {{1.0f, 1, lbl_803485A8}};
AnimationEvent effect09 = {JointEffect, {14, 0, {0.0f, 1.2f, 0.0f}, 0.0f}};
EventFrame frames09[] = {{5.0f, 2, lbl_803485BC}};
AnimationEvent effect10 = {JointEffect, {29, 0, {0.0f, 1.2f, 0.2f}, 0.0f}};
EventFrame frames10[] = {{1.0f, 2, lbl_803485D4}};
AnimationEvent effect11 = {JointEffect, {3, 0, {0.0f, 0.0f, 0.5f}, 0.0f}};
EventFrame frames11[] = {{10.0f, 1, lbl_803485EC}, {10.0f, 1, lbl_803485F0}};
ActorEvent effect12 = {ActorEffect, {2, 0, 1.5f, 2.0f, 1}};
AnimationEvent effect13 = {JointEffect, {16, 0, {0.0f, 0.1f, 0.5f}, 4.0f}};
EventFrame frames12[] = {{1.0f, 1, lbl_8034860C}};
EventFrame frames13[] = {{1.0f, 2, lbl_80348610}};
EventFrame frames14[] = {{1.0f, 1, lbl_80348618}};
EventFrame frames15[] = {{26.0f, 1, lbl_8034863C}, {45.0f, 1, lbl_8034863C}};
EventFrame frames16[] = {{1.0f, 1, lbl_80348650}};
EventFrame frames17[] = {{10.0f, 1, lbl_80348664}};
EventFrame frames18[] = {
    {0.0f, 1, lbl_80348678},
    {18.0f, 1, lbl_80348678},
    {30.0f, 1, lbl_8034867C},
};
EventFrame frames19[] = {
    {5.0f, 1, lbl_8034868C},
    {15.0f, 1, lbl_8034868C},
    {30.0f, 1, lbl_8034867C},
};
EventFrame frames21[] = {{10.0f, 1, lbl_803486A0}};
EventFrame frames22[] = {{47.0f, 1, lbl_803486B4}};
AnimationEvent effect24 = {JointEffect, {28, 0, {0.0f, 0.8f, 0.3f}, 0.8f}};
EventFrame frames23[] = {{10.0f, 1, lbl_803486C8}};
EventFrame frames24[] = {{10.0f, 2, lbl_803486D4}};
EventFrame frames25[] = {{1.0f, 1, lbl_803486F4}};
EventFrame frames26[] = {{1.0f, 1, lbl_80348700}};
EventFrame frames27[] = {{1.0f, 1, lbl_8034870C}};
EventFrame frames28[] = {{1.0f, 1, lbl_80348718}};
EventFrame frames29[] = {{16.0f, 1, lbl_80348744}};
EventFrame frames30[] = {{10.0f, 1, lbl_80348758}};
EventFrame frames31[] = {{14.0f, 1, lbl_8034876C}};
EventFrame frames32[] = {{20.0f, 1, lbl_80348780}};
EventFrame frames33[] = {{10.0f, 1, lbl_80348794}};
EventFrame frames34[] = {{1.0f, 1, lbl_803487A8}};
EventFrame frames35[] = {{1.0f, 1, lbl_803487BC}};
EventFrame frames36[] = {{1.0f, 1, lbl_803487D0}};

EventTrack* animationTracks[] = {
    &lbl_80348508, &lbl_80348510, &lbl_80348528, &lbl_80348554, &lbl_8034855C,
    &lbl_80348580, &lbl_80348594, &lbl_803485A0, &lbl_803485AC, &lbl_803485C4,
    &lbl_803485DC, &lbl_803485F4, &lbl_8034861C, &lbl_80348624, &lbl_8034862C,
    &lbl_80348640, &lbl_80348654, &lbl_80348668, &lbl_80348680, &lbl_80348690,
    &lbl_80348568, &lbl_803486A4, &lbl_803486B8, &lbl_803486DC, &lbl_803486E4,
    &lbl_8034871C, &lbl_80348724, &lbl_8034872C, &lbl_80348734, &lbl_80348748,
    &lbl_8034875C, &lbl_80348770, &lbl_80348784, &lbl_80348798, &lbl_803487AC,
    &lbl_803487C0, &lbl_803487D4, NULL,
};
}
