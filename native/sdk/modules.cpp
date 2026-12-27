#include "modules.h"

#include <cstdio>
#include <cstring>
#include <dlfcn.h>

namespace {
// The dynamic loader expands $ORIGIN to the executable's directory. Never
// search the working directory or treat a path from the disc as native code.
const char* library(const char* name) {
    if (std::strcmp(name, "wlp0.rel") == 0) return "$ORIGIN/libwlp0.so";
    if (std::strcmp(name, "wlp1.rel") == 0) return "$ORIGIN/libwlp1.so";
    if (std::strcmp(name, "wlp2.rel") == 0) return "$ORIGIN/libwlp2.so";
    return nullptr;
}

BOOL report(const char* operation, const char* name) {
    std::fprintf(stderr, "Cannot %s scene module %s. %s\n", operation, name, dlerror());
    return FALSE;
}
} // namespace

extern "C" BOOL OSLink(SceneModule* module, void*) {
    if (!module || !module->name || module->handle) return FALSE;
    const char* path = library(module->name);
    if (!path) {
        std::fprintf(stderr, "Unknown scene module %s. Expected wlp0.rel, wlp1.rel or wlp2.rel.\n",
                     module->name);
        return FALSE;
    }
    void* handle = dlopen(path, RTLD_LOCAL | RTLD_LAZY);
    if (!handle) return report("load", module->name);

    auto prolog = reinterpret_cast<ModuleCallback>(dlsym(handle, "_prolog"));
    auto epilog = reinterpret_cast<ModuleCallback>(dlsym(handle, "_epilog"));
    if (!prolog || !epilog) {
        std::fprintf(stderr, "Missing %s in %s. Rebuild the scene module.\n",
                     prolog ? "_epilog" : "_prolog", path);
        dlclose(handle);
        return FALSE;
    }
    module->handle = handle;
    module->prolog = prolog;
    module->epilog = epilog;
    return TRUE;
}

extern "C" BOOL OSUnlink(SceneModule* module) {
    if (!module || !module->handle) return FALSE;
    if (dlclose(module->handle) != 0) return report("unload", module->name);
    module->handle = nullptr;
    module->prolog = nullptr;
    module->epilog = nullptr;
    return TRUE;
}
