#include "sdk/modules.h"

#include <dlfcn.h>
#include <iostream>
#include <stdexcept>

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void checkModule(const char* name) {
    SceneModule module(name);
    for (int pass = 0; pass < 2; ++pass) {
        check(OSLink(&module, nullptr), "Scene library failed to load");
        check(module.handle && module.prolog && module.epilog, "Missing scene entry points");
        const auto original = module.handle;
        check(!OSLink(&module, nullptr) && module.handle == original,
              "Linking an active module replaced its handle");
        check(OSUnlink(&module), "Scene library failed to unload");
        check(!module.handle && !module.prolog && !module.epilog, "Stale scene callbacks after unload");
        check(!OSUnlink(&module), "An unloaded module was closed twice");
    }
}

void checkSharedRoomModule() {
    SceneModule minigame("wlp0.rel"), console("wlp1.rel"), room("wlp2.rel");
    check(OSLink(&minigame, nullptr) && OSLink(&console, nullptr) && OSLink(&room, nullptr),
          "Could not load scenes that import the room module together");
    check(minigame.prolog != room.prolog && console.prolog != room.prolog &&
              minigame.prolog != console.prolog, "A scene resolved another module's entry point");
    const auto create = dlsym(room.handle, "AwlCreateRoomTelevision");
    check(create && dlsym(minigame.handle, "AwlCreateRoomTelevision") == create &&
              dlsym(console.handle, "AwlCreateRoomTelevision") == create,
          "The scenes did not resolve the same television constructor");
    check(OSUnlink(&room) && OSUnlink(&minigame), "Failed to unload the room and minigame");
    check(dlsym(console.handle, "AwlCreateRoomTelevision") == create,
          "Closing another scene invalidated the console's room dependency");
    check(OSUnlink(&console), "Failed to unload the last room importer");
}
} // namespace

int main() try {
    SceneModule unknown("./wlp1.rel");
    check(!OSLink(&unknown, nullptr) && !unknown.handle, "Module loader accepted a relative path");
    checkModule("wlp0.rel");
    checkModule("wlp1.rel");
    checkModule("wlp2.rel");
    checkSharedRoomModule();
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
