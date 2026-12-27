#ifndef GAME_SCRIPT_STATE_H
#define GAME_SCRIPT_STATE_H

#include "game/Task.h"

struct ScriptInstruction {
    enum Opcode {
        Nop = 0,
        Assign = 1,
        AddAssign = 2,
        SubtractAssign = 3,
        MultiplyAssign = 4,
        DivideAssign = 5,
        ModuloAssign = 6,
        Add = 7,
        Subtract = 8,
        Multiply = 9,
        Divide = 10,
        Modulo = 11,
        And = 12,
        Or = 13,
        Increment = 14,
        Decrement = 15,
        Negate = 16,
        Not = 17,
        Compare = 18,
        Load = 19,
        Store = 20,
        Duplicate = 21,
        Drop = 22,
        Push = 23,
        Jump = 24,
        JumpLess = 25,
        JumpLessEqual = 26,
        JumpEqual = 27,
        JumpNotEqual = 28,
        JumpGreaterEqual = 29,
        JumpGreater = 30,
        Call = 31,
        Return = 32,
        SetBase = 33,
        AddBase = 34,
        SubtractBase = 35,
        Stop = 36,
        Execute = 37,
    };

    u8 opcode;
    u8 flags;
    u16 reserved;
    s32 operand;
};

struct ScriptState {
    ScriptState();
    virtual ~ScriptState();
    virtual s32 Execute(s32 operand) = 0;

    s32 running;
    const ScriptInstruction* code;
    u32 pc;
    u32 codeCount;
    u32 stringCount;
    const u32* stringOffsets;
    const char* stringData;
#ifdef AWL_HOST
    // Push increments first. Slot zero is reserved, and depth can reach 100.
    s32 stack[101];
#else
    s32 stack[100];
#endif
    u8 depth;
    s32 shift; // Number of fractional bits in fixed-point values.
    s32 vars[200];
    s32 base;

    void Drop() {
        if (depth != 0) {
            --depth;
        }
    }

    void Push(const s32& value) {
        // The original check precedes the increment, even at depth 99.
        if (depth < 100) {
            stack[++depth] = value;
        }
    }
};

struct ScriptTask : ScriptState, Task {
    ScriptTask();
    virtual ~ScriptTask();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
    u32 priority;
#ifdef AWL_HOST
    enum Status { Stopped, Running, Paused };
#endif
    s32 status;
};

#endif
