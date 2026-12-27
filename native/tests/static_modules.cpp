#include "game/Directions.h"
#include "sdk/modules.h"

#include <cassert>

// The same Compass.cpp is compiled into all three images. RoomSettings.cpp
// has both initialized and zero-filled storage in WLP2.
extern "C" {
extern Vec awl_wlp0_North, awl_wlp1_North, awl_wlp2_North;
extern s32 awl_wlp2_choiceFirstMin, awl_wlp2_choiceFirstMax;
int awl_wlp2_atexit(ModuleCallback);
}

// The COFF linker also resolves the game's frame observer even though
// loading a module must never enter the main loop.
extern "C" void AwlObserveFrame(unsigned) {
    assert(false && "A scene advanced the game before its prolog");
}

namespace {
int destroyed;
void first() { destroyed = 10 * destroyed + 1; }
void second() { destroyed = 10 * destroyed + 2; }
}

int main() {
    SceneModule unknown("./wlp1.rel");
    assert(!OSLink(&unknown, nullptr) && !unknown.handle);
    SceneModule minigame("wlp0.rel"), console("wlp1.rel"), room("wlp2.rel");

    // Opening a room importer should initialize its dependency, but leave
    // the unrelated console module alone until it is requested.
    assert(OSLink(&minigame, nullptr));
    assert(awl_wlp0_North.z == axisNorth.z && awl_wlp2_North.z == axisNorth.z);
    assert(awl_wlp1_North.z == 0);
    awl_wlp0_North.z = 5;
    awl_wlp2_choiceFirstMin = 7;
    awl_wlp2_choiceFirstMax = 8;
    assert(awl_wlp2_atexit(first) == 0 && awl_wlp2_atexit(second) == 0);

    assert(OSLink(&console, nullptr) && OSLink(&room, nullptr));
    assert(!OSLink(&room, nullptr));
    assert(minigame.prolog && console.prolog && room.prolog && room.epilog);
    assert(minigame.prolog != console.prolog && console.prolog != room.prolog);
    assert(awl_wlp0_North.z == 5 && awl_wlp1_North.z == axisNorth.z);
    assert(awl_wlp2_choiceFirstMin == 7 && awl_wlp2_choiceFirstMax == 8);

    assert(OSUnlink(&room) && !room.handle && !room.prolog && !room.epilog);
    assert(!OSUnlink(&room));
    assert(OSUnlink(&minigame) && destroyed == 0);
    assert(OSUnlink(&console) && destroyed == 21);

    assert(OSLink(&minigame, nullptr));
    assert(awl_wlp0_North.z == axisNorth.z);
    assert(awl_wlp2_choiceFirstMin == 0 && awl_wlp2_choiceFirstMax == 100);
    assert(OSUnlink(&minigame) && destroyed == 21);
}
