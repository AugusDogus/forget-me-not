#include "game/Module.h"
#include "dolphin/os.h"

extern "C" void CreateMinigameScene();

#ifdef AWL_HOST
// The state tables and room placements are native C++ static initializers.
ModuleCallback _ctors[] = {0};
#endif

extern "C" void _prolog() {
    for (ModuleCallback* entry = _ctors; *entry; ++entry) {
        (*entry)();
    }
    CreateMinigameScene();
}

extern "C" void _epilog() {
    for (ModuleCallback* entry = _dtors; *entry; ++entry) {
        (*entry)();
    }
}

extern "C" void _unresolved() {
    struct StackFrame {
        StackFrame* previous;
        void* returnAddress;
    };

    OSReport("\nError: A called an unlinked function.\n");
    OSReport("Address:      Back Chain    LR Save\n");

    unsigned int depth = 0;
    StackFrame* frame = static_cast<StackFrame*>(OSGetStackPointer());
    while (frame && frame != reinterpret_cast<StackFrame*>(-1) && depth++ < 16) {
        OSReport("0x%08x:   0x%08x    0x%08x\n", frame, frame->previous, frame->returnAddress);
        frame = frame->previous;
    }
    OSReport("\n");
}
