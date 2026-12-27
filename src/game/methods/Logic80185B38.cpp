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
    s32 stack[100];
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
    s32 status;
};

ScriptTask::ScriptTask() : priority(0), status(0) {}

ScriptTask::~ScriptTask() {}

ScriptState::~ScriptState() {}

struct ScriptHeader {
    u8 riff[4];
    u32 size;
    u8 form[4];
};

struct ScriptChunk {
    u8 tag[4];
    u32 size;
};

extern "C" {
void* memcpy(void* dst, const void* src, u32 len);
void* memset(void* dst, int value, u32 len);
extern s32 lbl_803489C0;
extern s32 lbl_803489C4;
extern s32 lbl_803489C8;

bool LoadRiffScript(ScriptState* vm, const u8* data) {
    if (!data) {
        return false;
    }

    ScriptHeader header;
    memcpy(&header, data, sizeof(header));
    u32 offset = sizeof(header);
    if (header.riff[0] != 'R' || header.riff[1] != 'I' || header.riff[2] != 'F' ||
        header.riff[3] != 'F' || header.form[0] != 'S' || header.form[1] != 'C' ||
        header.form[2] != 'R' || header.form[3] != ' ') {
        return false;
    }

    u32 size = header.size;
    vm->code = 0;
    while (offset <= size) {
        ScriptChunk chunk;
        memcpy(&chunk, data + offset, sizeof(chunk));
        offset += sizeof(chunk);
        if (chunk.tag[0] == 'C' && chunk.tag[1] == 'O' && chunk.tag[2] == 'D' &&
            chunk.tag[3] == 'E') {
            vm->pc = 0;
            vm->codeCount = *reinterpret_cast<const u32*>(data + offset);
            vm->code = reinterpret_cast<const ScriptInstruction*>(data + offset + 4);
        } else if (chunk.tag[0] == 'S' && chunk.tag[1] == 'T' && chunk.tag[2] == 'R' &&
                   chunk.tag[3] == ' ') {
            vm->stringCount = *reinterpret_cast<const u32*>(data + offset);
            const u32* offsets = reinterpret_cast<const u32*>(data + (offset + 4));
            vm->stringOffsets = offsets;
            vm->stringData = reinterpret_cast<const char*>(offsets + vm->stringCount);
        } else if (chunk.tag[0] == 'O' && chunk.tag[1] == 'P' && chunk.tag[2] == 'T' &&
                   chunk.tag[3] == ' ') {
            vm->shift = *reinterpret_cast<const s32*>(data + offset);
        }
        offset += chunk.size;
    }

    if (!vm->code) {
        return false;
    }
    vm->depth = 0;
    memset(vm->stack, 0, sizeof(vm->stack));
    vm->base = 0;
    memset(vm->vars, 0, sizeof(vm->vars));
    vm->running = 1;
    return true;
}
}

extern "C" s32 ExecuteScriptInstruction(ScriptState* vm) {
    u32 opcode = vm->code[vm->pc].opcode;
    s32 operand = vm->code[vm->pc].operand;
    if (vm->code[vm->pc].flags & 1) {
        operand += vm->base;
    }
    ++vm->pc;

    switch (opcode) {
    case ScriptInstruction::Nop:
        break;
    case ScriptInstruction::Assign: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        s32 index = vm->stack[vm->depth];
        vm->vars[index] = vm->stack[vm->depth] = rhs;
        break;
    }
    case ScriptInstruction::AddAssign: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        s32 index = vm->stack[vm->depth];
        vm->vars[index] = vm->stack[vm->depth] = vm->vars[index] + rhs;
        break;
    }
    case ScriptInstruction::SubtractAssign: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        s32 index = vm->stack[vm->depth];
        vm->vars[index] = vm->stack[vm->depth] = vm->vars[index] - rhs;
        break;
    }
    case ScriptInstruction::MultiplyAssign: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        s32 index = vm->stack[vm->depth];
        vm->vars[index] = vm->stack[vm->depth] = ((s64)vm->vars[index] * rhs) >> vm->shift;
        break;
    }
    case ScriptInstruction::DivideAssign: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        s32 index = vm->stack[vm->depth];
        if (rhs == 0) {
            return -2;
        }
        vm->vars[index] = vm->stack[vm->depth] = ((s64)vm->vars[index] << vm->shift) / rhs;
        break;
    }
    case ScriptInstruction::ModuloAssign: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        s32 index = vm->stack[vm->depth];
        if (rhs == 0) {
            return -2;
        }
        vm->vars[index] = vm->stack[vm->depth] = vm->vars[index] % rhs;
        break;
    }
    case ScriptInstruction::Add: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        vm->stack[vm->depth] = rhs + vm->stack[vm->depth];
        break;
    }
    case ScriptInstruction::Subtract: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        vm->stack[vm->depth] -= rhs;
        break;
    }
    case ScriptInstruction::Multiply: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        vm->stack[vm->depth] = ((s64)rhs * vm->stack[vm->depth]) >> vm->shift;
        break;
    }
    case ScriptInstruction::Divide: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        if (rhs == 0) {
            return -2;
        }
        vm->stack[vm->depth] = ((s64)vm->stack[vm->depth] << vm->shift) / rhs;
        break;
    }
    case ScriptInstruction::Modulo: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        if (rhs == 0) {
            return -2;
        }
        vm->stack[vm->depth] %= rhs;
        break;
    }
    case ScriptInstruction::And: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        vm->stack[vm->depth] = vm->stack[vm->depth] && rhs;
        break;
    }
    case ScriptInstruction::Or: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        vm->stack[vm->depth] = vm->stack[vm->depth] || rhs;
        break;
    }
    case ScriptInstruction::Increment:
        vm->stack[vm->depth] += 1 << vm->shift;
        break;
    case ScriptInstruction::Decrement:
        vm->stack[vm->depth] -= 1 << vm->shift;
        break;
    case ScriptInstruction::Negate:
        vm->stack[vm->depth] = -vm->stack[vm->depth];
        break;
    case ScriptInstruction::Not:
        vm->stack[vm->depth] = !vm->stack[vm->depth];
        break;
    case ScriptInstruction::Load:
        vm->Push(vm->vars[operand]);
        break;
    case ScriptInstruction::Store:
        vm->vars[operand] = vm->stack[vm->depth];
        vm->Drop();
        break;
    case ScriptInstruction::Duplicate: {
        s32 value = vm->stack[vm->depth];
        vm->Push(value);
        break;
    }
    case ScriptInstruction::Drop:
        vm->Drop();
        break;
    case ScriptInstruction::Push:
        vm->Push(operand);
        break;
    case ScriptInstruction::SetBase:
        vm->base = operand;
        break;
    case ScriptInstruction::AddBase:
        if ((vm->base += operand) >= 200) {
            return -3;
        }
        break;
    case ScriptInstruction::SubtractBase:
        vm->base -= operand;
        break;
    case ScriptInstruction::Compare: {
        s32 rhs = vm->stack[vm->depth];
        vm->Drop();
        s32 lhs = vm->stack[vm->depth];
        vm->Drop();
        if (lhs > rhs) {
            vm->Push(lbl_803489C0);
        } else if (lhs < rhs) {
            vm->Push(lbl_803489C4);
        } else {
            vm->Push(lbl_803489C8);
        }
        break;
    }
    case ScriptInstruction::Jump:
        vm->pc = operand;
        break;
    case ScriptInstruction::JumpLess:
        if (vm->stack[vm->depth] < 0) {
            vm->pc = operand;
        }
        vm->Drop();
        break;
    case ScriptInstruction::JumpLessEqual:
        if (vm->stack[vm->depth] <= 0) {
            vm->pc = operand;
        }
        vm->Drop();
        break;
    case ScriptInstruction::JumpEqual:
        if (vm->stack[vm->depth] == 0) {
            vm->pc = operand;
        }
        vm->Drop();
        break;
    case ScriptInstruction::JumpNotEqual:
        if (vm->stack[vm->depth] != 0) {
            vm->pc = operand;
        }
        vm->Drop();
        break;
    case ScriptInstruction::JumpGreaterEqual:
        if (vm->stack[vm->depth] >= 0) {
            vm->pc = operand;
        }
        vm->Drop();
        break;
    case ScriptInstruction::JumpGreater:
        if (vm->stack[vm->depth] > 0) {
            vm->pc = operand;
        }
        vm->Drop();
        break;
    case ScriptInstruction::Call:
        vm->Push(vm->pc);
        vm->pc = operand;
        break;
    case ScriptInstruction::Return:
        vm->pc = vm->stack[vm->depth];
        vm->Drop();
        break;
    case ScriptInstruction::Stop:
        vm->running = 0;
        return 1;
    case ScriptInstruction::Execute:
        return vm->Execute(operand);
    default:
        return -1;
    }
    return 0;
}
