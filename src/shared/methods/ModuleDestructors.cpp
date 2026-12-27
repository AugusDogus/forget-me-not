#include "dolphin/types.h"
#ifdef AWL_HOST
#include "game/Module.h"
#endif

// REL runtime routines were built without instruction scheduling or optimization.
#ifdef __MWERKS__
#pragma push
#pragma optimization_level 0
#pragma scheduling off
#pragma peephole off
#endif

typedef void (*Destructor)(void*, s32);

struct DestructorEntry {
    DestructorEntry* next;
    Destructor destroy;
    void* object;
};

extern "C" {
DestructorEntry* moduleDestructors;

void* RegisterModuleDestructor(void* object, Destructor destroy, DestructorEntry* entry) {
    entry->next = moduleDestructors;
    entry->destroy = destroy;
    entry->object = object;
    moduleDestructors = entry;
    return object;
}

void DestroyModuleGlobals() {
    DestructorEntry* entry;
    while ((entry = moduleDestructors) != NULL) {
        moduleDestructors = entry->next;
        entry->destroy(entry->object, -1);
    }
}

#ifdef AWL_HOST
ModuleCallback _dtors[] = {DestroyModuleGlobals, NULL};
#endif
}

#ifdef __MWERKS__
__declspec(section ".dtors") static void (*const destroyModuleGlobalsRef)() = DestroyModuleGlobals;
#pragma pop
#endif
