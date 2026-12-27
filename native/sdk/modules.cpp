#include "modules.h"

#include <cstdio>
#include <cstring>
#ifdef AWL_STATIC_MODULES
#include <vector>
#else
#include <dlfcn.h>
#endif

namespace {
#ifdef AWL_STATIC_MODULES
// The binder gives each scene independent storage and entry points. Reload
// only after the last user releases it, including both importers of WLP2.
extern "C" {
void awl_wlp0_init();
void awl_wlp0__prolog();
void awl_wlp0__epilog();
void awl_wlp1_init();
void awl_wlp1__prolog();
void awl_wlp1__epilog();
void awl_wlp2_init();
void awl_wlp2__prolog();
void awl_wlp2__epilog();
}

struct Library {
    ModuleCallback initialize;
    ModuleCallback prolog;
    ModuleCallback epilog;
    Library* dependency;
    unsigned references = 0;
    std::vector<ModuleCallback> destructors;

    void acquire() {
        if (references++ != 0) return;
        if (dependency) dependency->acquire();
        initialize();
    }

    void release() {
        if (--references != 0) return;
        while (!destructors.empty()) {
            auto destroy = destructors.back();
            destructors.pop_back();
            destroy();
        }
        if (dependency) dependency->release();
    }
};

Library room{awl_wlp2_init, awl_wlp2__prolog, awl_wlp2__epilog, nullptr};
Library minigame{awl_wlp0_init, awl_wlp0__prolog, awl_wlp0__epilog, &room};
Library console{awl_wlp1_init, awl_wlp1__prolog, awl_wlp1__epilog, &room};

// Clang registers the destructors of function-local statics on first use.
// Their lifetime ends with the scene, even when the executable stays loaded.
extern "C" int awl_wlp0_atexit(ModuleCallback callback) {
    minigame.destructors.push_back(callback);
    return 0;
}
extern "C" int awl_wlp1_atexit(ModuleCallback callback) {
    console.destructors.push_back(callback);
    return 0;
}
extern "C" int awl_wlp2_atexit(ModuleCallback callback) {
    room.destructors.push_back(callback);
    return 0;
}

Library* library(const char* name) {
    if (std::strcmp(name, "wlp0.rel") == 0) return &minigame;
    if (std::strcmp(name, "wlp1.rel") == 0) return &console;
    if (std::strcmp(name, "wlp2.rel") == 0) return &room;
    return nullptr;
}

BOOL load(SceneModule* module, Library* image) {
    image->acquire();
    module->handle = image;
    module->prolog = image->prolog;
    module->epilog = image->epilog;
    return TRUE;
}
#else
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

BOOL load(SceneModule* module, const char* path) {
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
#endif
} // namespace

extern "C" BOOL OSLink(SceneModule* module, void*) {
    if (!module || !module->name || module->handle) return FALSE;
    auto image = library(module->name);
    if (!image) {
        std::fprintf(stderr, "Unknown scene module %s. Expected wlp0.rel, wlp1.rel or wlp2.rel.\n",
                     module->name);
        return FALSE;
    }
    return load(module, image);
}

extern "C" BOOL OSUnlink(SceneModule* module) {
    if (!module || !module->handle) return FALSE;
#ifdef AWL_STATIC_MODULES
    static_cast<Library*>(module->handle)->release();
#else
    if (dlclose(module->handle) != 0) return report("unload", module->name);
#endif
    module->handle = nullptr;
    module->prolog = nullptr;
    module->epilog = nullptr;
    return TRUE;
}
