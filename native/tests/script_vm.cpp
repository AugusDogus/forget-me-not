#include "data/formats.h"
#include "game/EventCommands.h"

#include <cassert>
#include <cstring>
#include <new>

extern "C" {
bool LoadScriptTask(ScriptTask*, const u8*, u32);
bool ActivateScriptTask(ScriptTask*);
void PauseScriptTask(ScriptTask*);
void StopScriptTask(ScriptTask*);
s32 BeginScriptTaskUpdate(ScriptTask*);
s32 DrawScriptTask();
s32 GetEventIntArgument(const EventArgs*, u32);
f32 GetEventFloatArgument(const EventArgs*, u32);
void PushEventInt(void*, s32);
void PushEventFloat(void*, f32);
}

namespace {
using Buffer = awl::data::Buffer;

void word(Buffer& bytes, u32 value) {
    for (int shift = 24; shift >= 0; shift -= 8) {
        bytes.push_back(static_cast<u8>(value >> shift));
    }
}

// A small disc-order program exercises the real loader, fixed-point VM and
// event signature table. STR ends on an odd boundary, as in the chapter files.
Buffer program(bool strings) {
    Buffer bytes{'R','I','F','F',0,0,0,0,'S','C','R',' ','C','O','D','E'};
    using I = ScriptInstruction;
    const I code[] = {
        {I::Push, 0, 0, 24}, {I::Push, 0, 0, -16}, {I::Execute, 0, 0, 1},
        {I::Store, 0, 0, 3}, {I::Load, 0, 0, 3}, {I::Execute, 0, 0, 223},
        {I::Push, 0, 0, 0}, {I::Execute, 0, 0, 224}, {I::Stop, 0, 0, 0},
    };
    word(bytes, sizeof(code) + 4);
    word(bytes, std::size(code));
    for (const auto& op : code) {
        word(bytes, u32(op.opcode) << 24);
        word(bytes, op.operand);
    }
    if (strings) {
        bytes.insert(bytes.end(), {'S','T','R',' '});
        word(bytes, 11);
        word(bytes, 1);
        word(bytes, 0);
        bytes.insert(bytes.end(), {'o','k',0});
    }
    bytes.insert(bytes.end(), {'O','P','T',' '});
    word(bytes, 4);
    word(bytes, 3);
    assert(bytes.size() <= 255);
    bytes[7] = static_cast<u8>(bytes.size());
    return awl::data::convertScript(bytes);
}

struct Observer : ScriptTask {
    int calls = 0;
    const char* text = nullptr;

    s32 BeginUpdate(u32) override { return BeginScriptTaskUpdate(this); }
    s32 Draw(u32) override { return DrawScriptTask(); }

    s32 Execute(s32 command) override {
        ++calls;
        EventArgs args{};
        ReadEventArgs(this, command, &args);
        switch (command) {
        case 1:
            assert(GetEventIntArgument(&args, 0) == 3);
            assert(GetEventIntArgument(&args, 1) == -2);
            PushEventFloat(this, 1.5f);
            break;
        case 223:
            assert(GetEventFloatArgument(&args, 0) == 1.5f);
            break;
        case 224:
            text = args.values[0].string;
            break;
        default:
            assert(false);
        }
        return 1;
    }
};
} // namespace

int main() {
    // A loaded save can enter the room without loading an event script.
    alignas(Observer) unsigned char storage[sizeof(Observer)];
    std::memset(storage, 0xa5, sizeof(storage));
    auto* idle = new (storage) Observer;
    assert(idle->status == ScriptTask::Stopped && !idle->running);
    assert(!idle->code && !idle->codeCount && !idle->pc);
    assert(!idle->stringData && !idle->stringOffsets && !idle->stringCount);
    assert(!idle->depth && !idle->base && idle->shift == 1);
    for (auto value : idle->stack) assert(value == 0);
    for (auto value : idle->vars) assert(value == 0);
    idle->~Observer();

    Observer vm;
    for (bool strings : {true, false}) {
        const auto image = program(strings);
        assert(LoadScriptTask(&vm, image.data(), 0));
        assert(vm.pc == 0 && vm.depth == 0 && vm.shift == 3);
        assert(vm.stringCount == u32(strings));
        vm.calls = 0;
        assert(ActivateScriptTask(&vm));
        vm.BeginUpdate(0);
        assert(vm.calls == 1 && vm.pc == 3 && vm.depth == 1);
        PauseScriptTask(&vm);
        vm.BeginUpdate(0);
        assert(vm.status == ScriptTask::Paused && vm.pc == 3);
        assert(ActivateScriptTask(&vm));
        vm.BeginUpdate(0);
        assert(vm.calls == 2 && vm.vars[3] == 12 && vm.depth == 0);
        vm.BeginUpdate(0);
        assert(vm.calls == 3 && !std::strcmp(vm.text, strings ? "ok" : "Error"));
        vm.BeginUpdate(0);
        assert(vm.running == 0 && vm.status == ScriptTask::Stopped);
    }
    for (int i = 1; i <= 101; ++i) PushEventInt(&vm, i);
    assert(vm.depth == 100 && vm.stack[100] == 800);
    assert(ActivateScriptTask(&vm));
    StopScriptTask(&vm);
    assert(vm.status == ScriptTask::Stopped);
}
