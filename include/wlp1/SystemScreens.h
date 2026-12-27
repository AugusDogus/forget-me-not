#ifndef WLP1_SYSTEM_SCREENS_H
#define WLP1_SYSTEM_SCREENS_H

#include "game/ConsoleMovie.h"
#include "game/MenuAnchor.h"
#include "game/MenuRenderer.h"

struct SoundManager;

// All screen callbacks must share the layout of the actual tasks and widgets.
namespace ConsoleLogo {
struct Screen : Task {
    Screen();
    virtual ~Screen();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);

    ConsoleItem sprite;
    SoundManager* sound;
    s32 state;
    s32 logo;
    s64 started;
    bool finished;
    ConsoleMovie::Transition next;
};
} // namespace ConsoleLogo

namespace TitleScreen {
struct Screen : Task {
    Screen();
    virtual ~Screen();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);

    ConsoleItem logo, subtitle, cursor;
    MenuTextLabel first, second;
    MenuAnchor options[2];
    SoundManager* sound;
    Task* scene;
    Task* overlay;
    s32 state;
    s32 option;
    s32 idleFrames;
    bool finished;
    ConsoleMovie::Transition next;
};
} // namespace TitleScreen

extern "C" {
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
u8 GetLogoScreenTransition(ConsoleLogo::Screen*, ConsoleMovie::Transition*);
u8 GetTitleScreenTransition(TitleScreen::Screen*, ConsoleMovie::Transition*);
}

#endif
