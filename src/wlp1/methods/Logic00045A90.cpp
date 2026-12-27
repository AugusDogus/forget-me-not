#include "game/Memory.h"
#include "game/Scene.h"

struct SceneConsoleFoodStockRoom : Scene {
    SceneConsoleFoodStockRoom(int scene, int mode);
    u8 fields[0xB0];
};

struct SceneConsoleToolRoom : Scene {
    SceneConsoleToolRoom(int scene, int mode);
    u8 fields[0x98];
};

struct SceneConsoleDream : Scene {
    SceneConsoleDream(int scene, int mode);
    u8 fields[0x48];
};

struct SceneConsoleLiving : Scene {
    SceneConsoleLiving(int scene, int mode);
    u8 fields[0xB4];
};

struct SceneConsoleKitchen : Scene {
    SceneConsoleKitchen(int scene, int mode);
    u8 fields[0x40];
};

struct SceneConsoleDigsite : Scene {
    SceneConsoleDigsite(int scene, int mode);
    u8 fields[0x8];
};

struct SceneConsoleDiary : Scene {
    SceneConsoleDiary(int scene, int mode);
    u8 fields[0x8];
};

struct SceneConsoleNameEntry : Scene {
    SceneConsoleNameEntry(int scene);
    u8 fields[0x1C];
};

struct SceneConsoleSystem : Scene {
    SceneConsoleSystem(int scene, int mode);
    u8 fields[0xB0];
};

extern "C" {
extern SceneController* gSceneController;

void CreateConsoleScene() {
    SceneController* controller = gSceneController;
    switch (controller->currentScene) {
    case 0x13:
        controller->current = new ("RelocationConsole.cpp", 96) SceneConsoleFoodStockRoom(0x13, 1);
        break;
    case 0x14:
        controller->current = new ("RelocationConsole.cpp", 97) SceneConsoleFoodStockRoom(0x14, 0);
        break;
    case 0x15:
        controller->current = new ("RelocationConsole.cpp", 98) SceneConsoleFoodStockRoom(0x15, 2);
        break;
    case 0x16:
        controller->current = new ("RelocationConsole.cpp", 99) SceneConsoleFoodStockRoom(0x16, 3);
        break;
    case 0x17:
        controller->current = new ("RelocationConsole.cpp", 100) SceneConsoleFoodStockRoom(0x17, 4);
        break;
    case 0x18:
        controller->current = new ("RelocationConsole.cpp", 101) SceneConsoleFoodStockRoom(0x18, 5);
        break;
    case 0x19:
        controller->current = new ("RelocationConsole.cpp", 102) SceneConsoleToolRoom(0x19, 0);
        break;
    case 0x1A:
        controller->current = new ("RelocationConsole.cpp", 103) SceneConsoleToolRoom(0x1A, 1);
        break;
    case 0x1B:
        controller->current = new ("RelocationConsole.cpp", 104) SceneConsoleToolRoom(0x1B, 2);
        break;
    case 0x1C:
        controller->current = new ("RelocationConsole.cpp", 105) SceneConsoleDream(0x1C, 1);
        break;
    case 0x1D:
        controller->current = new ("RelocationConsole.cpp", 106) SceneConsoleDream(0x1D, 1);
        break;
    case 0x1E:
        controller->current = new ("RelocationConsole.cpp", 107) SceneConsoleDream(0x1E, 0);
        break;
    case 0x1F:
        controller->current = new ("RelocationConsole.cpp", 108) SceneConsoleLiving(0x1F, 0);
        break;
    case 0x20:
        controller->current = new ("RelocationConsole.cpp", 109) SceneConsoleLiving(0x20, 1);
        break;
    case 0x21:
        controller->current = new ("RelocationConsole.cpp", 110) SceneConsoleLiving(0x21, 3);
        break;
    case 0x22:
        controller->current = new ("RelocationConsole.cpp", 111) SceneConsoleLiving(0x22, 2);
        break;
    case 0x23:
        controller->current = new ("RelocationConsole.cpp", 112) SceneConsoleLiving(0x23, 5);
        break;
    case 0x24:
        controller->current = new ("RelocationConsole.cpp", 113) SceneConsoleKitchen(0x24, 0);
        break;
    case 0x25:
        controller->current = new ("RelocationConsole.cpp", 114) SceneConsoleKitchen(0x25, 1);
        break;
    case 0x26:
        controller->current = new ("RelocationConsole.cpp", 115) SceneConsoleDigsite(0x26, 0);
        break;
    case 0x27:
        controller->current = new ("RelocationConsole.cpp", 116) SceneConsoleDiary(0x27, 0);
        break;
    case 0x28:
        controller->current = new ("RelocationConsole.cpp", 117) SceneConsoleNameEntry(0x28);
        break;
    case 0x29:
        controller->current = new ("RelocationConsole.cpp", 118) SceneConsoleSystem(0x29, 0);
        break;
    case 0x2A:
        controller->current = new ("RelocationConsole.cpp", 119) SceneConsoleSystem(0x2A, 1);
        break;
    case 0x2C:
        controller->current = new ("RelocationConsole.cpp", 120) SceneConsoleSystem(0x2C, 3);
        break;
    case 0x2B:
        controller->current = new ("RelocationConsole.cpp", 121) SceneConsoleSystem(0x2B, 4);
        break;
    case 0x2D:
        controller->current = new ("RelocationConsole.cpp", 122) SceneConsoleSystem(0x2D, 5);
        break;
    case 0x2E:
        controller->current = new ("RelocationConsole.cpp", 123) SceneConsoleSystem(0x2E, 2);
        break;
    }
}
}
