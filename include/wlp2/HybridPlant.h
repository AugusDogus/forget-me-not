#ifndef WLP2_HYBRID_PLANT_H
#define WLP2_HYBRID_PLANT_H

#include "game/FieldActor.h"
#include "game/ResidentSlot.h"
#include "game/TextBuffer.h"

// The native actor and task bases are wider than the console's 0xBC-byte prefix.
// State callbacks and the scene constructor must agree on every field after them.
namespace Hybrid {
typedef PositionedActor MapObject;
typedef ResidentSlot Character;
typedef TextBuffer Message;

void SetReturnPosition();

struct Motion {
    Vec offset, step;
    s32 duration, remaining;
    s16 mode, cycles;
    bool returning;

    Motion() { Reset(); }
    void Reset() {
        offset = step = Vec();
        duration = remaining = mode = cycles = 0;
        returning = false;
    }
};

struct Turn {
    Vec target;
    f32 angle;
    bool done;

    Turn() : target(), angle(0.0f), done(false) {}
};

struct Choice {
    s32 phase, entry, message;
    s16 count, score, total;
    bool seen, ended;

    Choice() : phase(12), entry(0x31), message(0x5E), count(0), score(0), total(0),
               seen(false), ended(false) {}
};

struct Result {
    Message text;
    s32 first, second, item, type;
    s32 crossingResult;
    s16 parentCount;
    bool belowThreshold, discovered;

    Result() : first(0), second(0), item(0), type(6), crossingResult(0), parentCount(0),
               belowThreshold(false), discovered(false) {}

    void Reset() {
        text.Clear();
        first = second = item = 0;
        type = 6;
        parentCount = 0;
        belowThreshold = discovered = false;
    }
};

extern "C" {
const MotionStep* SelectHiActorMotion(void*, s32, s32);
void PlayActorMotionSequence(Character*, const MotionStep*);
}

struct Plant : MapObject, Task {
    Plant();
    virtual ~Plant();
    s32 Tick(u32);
    s32 BeginUpdate(u32);
    s32 EndUpdate(u32);
    s32 LateUpdate(u32);
    s32 Draw(u32);
    s32 Receive(ItemMessage*);
    void GetTarget(TargetId*);

    Character* character;
    s32 motionState;
    Vec location, direction;
    s32 state, step, fieldE4;
    Motion motion;
    Turn turn;
    Choice choice;
    Result result;

    void Play(s32 action, s32 variant) {
        PlayActorMotionSequence(character, SelectHiActorMotion(&motionState, action, variant));
    }
};
} // namespace Hybrid

#endif
