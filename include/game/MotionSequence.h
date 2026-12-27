#ifndef GAME_MOTION_SEQUENCE_H
#define GAME_MOTION_SEQUENCE_H

#include "game/Motion.h"

struct ActorModel;
struct GplInstance;
struct MotionBank;
struct Playback;

inline s32 MotionStep::PlayMode() const {
    return (motion >> 10) & 3;
}

struct MotionBlend {
    u32 elapsed, duration;
    Playback* player;
    Playback* previous;
    Playback* older;
    f32 weight;
    u32 depth;
    u8 reserved[0x3C - 0x1C];
    virtual ~MotionBlend();
};

struct MotionSequence {
    const MotionStep* current;
    const MotionStep* first;
    f32 speed;
    u32 defaultTime, endTime;
    u32 defaultRepeats, repeats, completed;
    bool finished;
    bool flag21;
    u32 until;
    u32 cycles;
    u32 cycle;
    ActorModel* model;
    MotionBank* banks;
    void* expression;
    void* effect;
    MotionBlend primary, secondary;
    ActorModel* child;
    GplInstance* object;
    ActorModel* attachment;
    void* storage;

    void SetChild(GplInstance* object, ActorModel* attachment);

    void SetSequence(const MotionStep* sequence) {
        current = sequence;
        first = sequence;
        finished = false;
        flag21 = false;
        cycle = 0;
    }
};

#endif
