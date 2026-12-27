#ifndef WLP1_SYSTEM_SCENE_H
#define WLP1_SYSTEM_SCENE_H

#include "game/Scene.h"
#include "wlp1/SystemScreens.h"

struct SystemScene : Scene {
    SystemScene(s32 scene, s32 mode);
    virtual ~SystemScene();
    virtual s32 Leave();
    u8 Select(s32 state);

    ConsoleLogo::Screen* logo;
    TitleScreen::Screen* title;
    ConsoleMovie::Movie* demo;
    Task* load;
    Task* save;
    ConsoleMovie::Movie* staff;
    s32 mode, active;
    ConsoleMovie::Transition logoResult, titleResult, demoResult;
    ConsoleMovie::Transition loadResult, saveResult, staffResult;
};

ConsoleMovie::Movie* CreateDemoMovie();
ConsoleMovie::Movie* CreateStaffRoll();
Task* CreateCardLoadMenu();
Task* CreateSystemSaveMenu();

#endif
