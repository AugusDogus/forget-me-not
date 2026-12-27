#include "game/ScriptState.h"

#ifdef AWL_HOST
ScriptState::ScriptState()
    : running(0), code(NULL), pc(0), codeCount(0), stringCount(0), stringOffsets(NULL),
      stringData(NULL), stack(), depth(0), shift(1), vars(), base(0) {}
#endif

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
#ifdef AWL_HOST
    // The RIFF size includes the complete header. The last chunk can end
    // directly at the end of the allocated resource.
    vm->stringCount = 0;
    vm->stringOffsets = NULL;
    vm->stringData = NULL;
    while (offset < size) {
        if (size - offset < sizeof(ScriptChunk)) {
            return false;
        }
#else
    while (offset <= size) {
#endif
        ScriptChunk chunk;
        memcpy(&chunk, data + offset, sizeof(chunk));
        offset += sizeof(chunk);
#ifdef AWL_HOST
        if (chunk.size > size - offset) {
            return false;
        }
#endif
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
#ifdef AWL_HOST
            // The preceding string payload is byte-aligned.
            memcpy(&vm->shift, data + offset, sizeof(vm->shift));
#else
            vm->shift = *reinterpret_cast<const s32*>(data + offset);
#endif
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
