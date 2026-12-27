#include "dolphin/types.h"

// MotionSequence reads a bank and clip, playback mode and duration from motion.
// The options select a child animation, expression, blend duration and effect.
struct MotionStep {
    u32 motion;
    u32 options;
    u32 extra;
};

enum {
    Hold = 1 << 10,
    Timed = 2 << 10,
    ScaleSpeed = 1 << 12,
    DurationShift = 14,
    BankShift = 25,
    NoExpression = 0x3F,
    DefaultBlend = 0x1F << 6,
    ChildShift = 11,
    NoChild = 0x7F << ChildShift,
    NoEffect = 0xFF << 19,
    Defaults = DefaultBlend | NoExpression,
    Solo = Defaults | NoChild | NoEffect,
};

const u32 End = ~0u;

extern const MotionStep miniIdle[] = {
    {Hold, Solo, 0},
    {End, End, 0},
};

extern const MotionStep miniMove[] = {
    {Timed | (30 << DurationShift) | 53, Defaults | NoEffect | (35 << ChildShift), 0},
    {Timed | ScaleSpeed | (50 << DurationShift) | 54, Defaults | NoEffect | (37 << ChildShift), 0},
    {End, End, 0},
};

extern const MotionStep miniReact[] = {
    {Timed | (50 << DurationShift), Solo, 0},
    {Timed | (240 << DurationShift) | 18, Solo, 0},
    {Timed | (10 << DurationShift), Solo, 0},
    {End, End, 0},
};

extern const MotionStep miniGuide[] = {
    {(24 << BankShift) | Hold, Solo, 0},
    {End, End, 0},
};

const MotionStep* miniMotions[] = {miniIdle, miniMove, miniReact, miniGuide};

struct OpponentMotions {
    s32 actor;
    const MotionStep* first;
    const MotionStep* second;
};

extern const MotionStep defaultOpponent[] = {
    {Hold, Defaults | NoChild, 2},
    {End, End, 0},
};

extern const MotionStep opponent22Idle[] = {
    {(31 << BankShift) | Hold, Defaults | NoChild, 0},
    {End, End, 0},
};

extern const MotionStep opponent23Idle[] = {
    {(31 << BankShift) | Hold, Defaults | NoChild, 0},
    {End, End, 0},
};

extern const MotionStep opponent22React[] = {
    {(31 << BankShift) | Hold | 4, Defaults | NoChild, 0},
    {End, End, 0},
};

extern const MotionStep opponent23React[] = {
    {(31 << BankShift) | Hold | 4, Defaults | NoChild, 0},
    {End, End, 0},
};

extern const OpponentMotions opponentMotions[] = {
    {0, defaultOpponent, defaultOpponent},
    {22, opponent22Idle, opponent22React},
    {23, opponent23Idle, opponent23React},
};

extern const MotionStep drinkIdle[] = {
    {Hold, Solo, 0},
    {End, End, 0},
};

extern const MotionStep drinkRaiseCup[] = {
    {Hold | 102, Defaults | NoEffect | (78 << ChildShift), 0},
    {End, End, 0},
};

extern const MotionStep drinkGuideIdle[] = {
    {(46 << BankShift) | Hold, Solo, 0},
    {End, End, 0},
};

extern const MotionStep drinkGuideReact[] = {
    {(46 << BankShift) | Hold | 1, Solo, 0},
    {End, End, 0},
};

const MotionStep* drinkMotions[] = {drinkIdle, drinkRaiseCup, drinkGuideIdle, drinkGuideReact};
