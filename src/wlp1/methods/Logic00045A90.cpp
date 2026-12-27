#include "game/Memory.h"
#include "game/Scene.h"

#ifdef AWL_HOST
Scene* CreateFoodStockRoomScene(s32 scene, s32 mode);
#else
struct SceneConsoleFoodStockRoom : Scene {
    SceneConsoleFoodStockRoom(int scene, int mode);
    u8 fields[0xB0];
};
#endif

#ifdef AWL_HOST
Scene* CreateToolRoomScene(s32 scene, s32 mode);
#else
struct SceneConsoleToolRoom : Scene {
    SceneConsoleToolRoom(int scene, int mode);
    u8 fields[0x98];
};
#endif

#ifdef AWL_HOST
#include "game/ConsoleDream.h"
typedef ConsoleDream::Scene SceneConsoleDream;
#else
struct SceneConsoleDream : Scene {
    SceneConsoleDream(int scene, int mode);
    u8 fields[0x48];
};
#endif

#ifdef AWL_HOST
Scene* CreateLivingRoomScene(s32 scene, s32 mode);
#else
struct SceneConsoleLiving : Scene {
    SceneConsoleLiving(int scene, int mode);
    u8 fields[0xB4];
};
#endif

#ifdef AWL_HOST
Scene* CreateKitchenScene(s32 scene, s32 mode);
#else
struct SceneConsoleKitchen : Scene {
    SceneConsoleKitchen(int scene, int mode);
    u8 fields[0x40];
};
#endif

#ifdef AWL_HOST
#include "wlp1/DigsiteScene.h"
#else
struct SceneConsoleDigsite : Scene {
    SceneConsoleDigsite(int scene, int mode);
    u8 fields[0x8];
};
#endif

#ifdef AWL_HOST
Scene* CreateDiaryScene(s32 scene);
#else
struct SceneConsoleDiary : Scene {
    SceneConsoleDiary(int scene, int mode);
    u8 fields[0x8];
};
#endif

#ifdef AWL_HOST
#include "wlp1/NameEntry.h"
typedef NameEditorScene SceneConsoleNameEntry;
#else
struct SceneConsoleNameEntry : Scene {
    SceneConsoleNameEntry(int scene);
    u8 fields[0x1C];
};
#endif

#ifdef AWL_HOST
#include "wlp1/SystemScene.h"
typedef SystemScene SceneConsoleSystem;
#else
struct SceneConsoleSystem : Scene {
    SceneConsoleSystem(int scene, int mode);
    u8 fields[0xB0];
};
#endif

extern "C" {
extern SceneController* gSceneController;

void CreateConsoleScene() {
    SceneController* controller = gSceneController;
    switch (controller->currentScene) {
#ifdef AWL_HOST
    case 0x13: case 0x14: case 0x15: case 0x16: case 0x17: case 0x18: {
        const s32 modes[] = {1, 0, 2, 3, 4, 5};
        controller->current = CreateFoodStockRoomScene(controller->currentScene,
                                                       modes[controller->currentScene - 0x13]);
        break;
    }
#else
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
#endif
    case 0x19:
#ifdef AWL_HOST
    case 0x1A:
    case 0x1B:
        controller->current = CreateToolRoomScene(controller->currentScene, controller->currentScene - 0x19);
        break;
#else
        controller->current = new ("RelocationConsole.cpp", 102) SceneConsoleToolRoom(0x19, 0);
        break;
    case 0x1A:
        controller->current = new ("RelocationConsole.cpp", 103) SceneConsoleToolRoom(0x1A, 1);
        break;
    case 0x1B:
        controller->current = new ("RelocationConsole.cpp", 104) SceneConsoleToolRoom(0x1B, 2);
        break;
#endif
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
#ifdef AWL_HOST
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x23: {
        static const s32 modes[] = {0, 1, 3, 2, 5};
        s32 scene = controller->currentScene;
        controller->current = CreateLivingRoomScene(scene, modes[scene - 0x1F]);
        break;
    }
#else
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
#endif
#ifdef AWL_HOST
    case 0x24:
    case 0x25:
        controller->current = CreateKitchenScene(controller->currentScene, controller->currentScene - 0x24);
        break;
#else
    case 0x24:
        controller->current = new ("RelocationConsole.cpp", 113) SceneConsoleKitchen(0x24, 0);
        break;
    case 0x25:
        controller->current = new ("RelocationConsole.cpp", 114) SceneConsoleKitchen(0x25, 1);
        break;
#endif
    case 0x26:
#ifdef AWL_HOST
        controller->current = new ("RelocationConsole.cpp", 115) SceneConsoleDigsite(0x26);
#else
        controller->current = new ("RelocationConsole.cpp", 115) SceneConsoleDigsite(0x26, 0);
#endif
        break;
    case 0x27:
#ifdef AWL_HOST
        controller->current = CreateDiaryScene(0x27);
#else
        controller->current = new ("RelocationConsole.cpp", 116) SceneConsoleDiary(0x27, 0);
#endif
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
