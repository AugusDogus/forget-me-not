#include "game/Module.h"

extern "C" void CreateConsoleScene();

extern "C" void _prolog() {
    for (ModuleCallback* entry = _ctors; *entry; ++entry) {
        (*entry)();
    }
    CreateConsoleScene();
}

extern "C" void _epilog() {
    for (ModuleCallback* entry = _dtors; *entry; ++entry) {
        (*entry)();
    }
}

extern "C" void _unresolved() {}
