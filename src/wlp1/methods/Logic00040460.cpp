#include "game/Field.h"
#include "game/Screen.h"
#include "game/ScreenEffect.h"
#include "game/ConsoleMovie.h"

extern "C" {
extern bool lbl_2_bss_448;

void* ConstructConsoleDayChange(void* self) {
    lbl_2_bss_448 = false;
    return self;
}

#ifdef AWL_HOST
s32 DrawCurrentMovieFrame(void*, s16, s16, s16, s16);
#else
void DrawCurrentMovieFrame(void*, s16, s16, s32, s32);
#endif
void RecycleUsedMovieFrames();

#ifdef AWL_HOST
void DrawConsoleMovie(ConsoleMovie::Movie* self) {
    if (self->playing) {
        gScreen->SetClearColor(0, 0, 0, 255);
        DrawCurrentMovieFrame(&self->renderMode, self->x + self->offsetX, self->y + self->offsetY,
                              self->width, self->height);
#else
void DrawConsoleMovie(u8* self) {
    if (Field<u8>(self, 0xC1)) {
        gScreen->SetClearColor(0, 0, 0, 255);
        DrawCurrentMovieFrame(self + 0x50, Field<s32>(self, 0x8C) + Field<s32>(self, 0x94),
                   Field<s32>(self, 0x90) + Field<s32>(self, 0x98), Field<s32>(self, 0x9C),
                   Field<s32>(self, 0xA0));
#endif
        RecycleUsedMovieFrames();
    }
}

s32 StartMoviePlayback();

s32 BeginConsoleMovieFadeIn(ConsoleMovie::Movie* self) {
    StartMoviePlayback();
    GXColor from = {0, 0, 0, 255};
    GXColor to = {0, 0, 0, 0};
    gScreenEffects->fade.Start(from, to, 0.25f, false, false);
#ifdef AWL_HOST
    self->state = 1;
#else
    Field<s32>(self, 0xA4) = 1;
#endif
    return 1;
}
}

namespace ConsoleMovie {
struct Demo : Movie {
    Demo();
    virtual ~Demo();
    virtual s32 WaitPlayback();
    virtual s32 Finish();
};

extern "C" {
s32 PushMenuSoundGroup(s32);
void PopMenuSoundGroups();
void MuteMapAudioForMenu();
void OnConsoleSceneExit();
bool StopManagedDiscStream(void*);
extern s32 lbl_80348FF8;
extern void* gSoundManager;
}

Demo::Demo() {
    offsetX = -320;
    offsetY = -224;
    s32 saved = lbl_80348FF8;
    PrepareConsoleMovie(this, "demo3.thp", 0);
    lbl_80348FF8 = saved;
}

Demo::~Demo() {}

StaffRoll::StaffRoll() {
    offsetX = -320;
    offsetY = -224;
    PrepareConsoleMovie(this, "staff.thp", 0);
    StopManagedDiscStream(gSoundManager);
    MuteMapAudioForMenu();
    PushMenuSoundGroup(0x2A);
}

StaffRoll::~StaffRoll() {
    OnConsoleSceneExit();
    PopMenuSoundGroups();
}

Dream::~Dream() {
    OnConsoleSceneExit();
}
} // namespace ConsoleMovie

#ifdef AWL_HOST
#include "game/Memory.h"
#include "wlp1/SystemScene.h"

ConsoleMovie::Movie* CreateDemoMovie() {
    return new ("SceneConsoleSystem.cpp", 0xF6) ConsoleMovie::Demo;
}

ConsoleMovie::Movie* CreateStaffRoll() {
    return new ("SceneConsoleSystem.cpp", 0x10A) ConsoleMovie::StaffRoll;
}
#endif
