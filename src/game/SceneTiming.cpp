#include "game/Scene.h"
#include "hsd/Controller.h"

static u8 retraces[] = {
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 2,
    2,
};

u32 SceneInterval(int scene) {
    return retraces[scene];
}

void SetPadRepeat(u32 interval) {
    u32 start = 30 / interval > 1 ? 30 / interval : 1;
    u32 repeat = 6 / interval > 1 ? 6 / interval : 1;
    HSD_PadLibData.repeatStart = start;
    HSD_PadLibData.repeatInterval = repeat;
}

bool IsPairedScene(int scene) {
    switch (scene) {
    case 4: case 6: case 14:
        return true;
    }
    return false;
}

bool IsConsoleScene(int scene) {
    switch (scene) {
    case 0: case 1: case 2: case 15:
    case 17: case 18: case 19: case 20: case 21: case 22:
    case 23: case 24: case 25: case 26: case 27: case 28:
    case 31: case 32: case 33: case 34: case 35: case 36:
    case 37: case 38: case 39: case 40: case 41: case 44: case 45:
        return true;
    }
    return false;
}

bool IsMinigameScene(int scene) {
    switch (scene) {
    case 7: case 8: case 9:
        return true;
    }
    return false;
}
