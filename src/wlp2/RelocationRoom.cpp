#include "game/Module.h"

extern "C" void CreateRoomScene();

#ifdef AWL_HOST
// The state tables and room placements are native C++ static initializers.
ModuleCallback _ctors[] = {0};
#endif

extern "C" void _prolog() {
    for (ModuleCallback* entry = _ctors; *entry; ++entry) {
        (*entry)();
    }
    CreateRoomScene();
}

extern "C" void _epilog() {
    for (ModuleCallback* entry = _dtors; *entry; ++entry) {
        (*entry)();
    }
}

extern "C" void _unresolved() {}
