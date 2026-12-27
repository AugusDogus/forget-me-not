#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "wlp1/SystemScreens.h"
#endif

struct FileUpdater;
struct TaskManager;
struct ScreenFade;
struct SceneController;

namespace ConsoleLogo {
#ifndef AWL_HOST
struct Point;
struct Sprite : VirtualPrefix<4> {
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);
    virtual void SetState(s32);
    virtual s32 Register(TaskManager*);
    u8 data[0x154 - 8];
};

struct Screen {
    u8 task[0x4C];
    Sprite sprite;
    void* sound;
    s32 state;
    s32 logo;
    s64 started;
    bool flag1B8;
    s32 field1BC;
    s32 action;
};

struct FadeColor {
    u8 r, g, b, a;
};
#endif

extern "C" {
void QueueMenuClearColor(TaskManager*, u8, u8, u8, u8);
void QueueMenuBlending(TaskManager*);
void QueueMenuDepthTests(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
bool IsFileUpdateDone(const FileUpdater*);
#ifdef AWL_HOST
extern const GXColor opaqueBlack, transparentBlack;
#else
void RequestSceneChange(SceneController*, int, bool);
void StartScreenFadeBetweenColors(ScreenFade*, FadeColor, FadeColor, f32, bool, bool);
extern FadeColor lbl_2_rodata_177C;
extern FadeColor lbl_2_rodata_1780;
extern FadeColor lbl_2_rodata_1788;
extern FadeColor lbl_2_rodata_178C;
extern ScreenFade* gScreenEffectsAlias;
#endif
extern FileUpdater* gFileUpdater;
extern SceneController* gSceneController;
extern TaskManager* gTasksAlias;

void BeginLogoFadeIn(Screen* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(opaqueBlack, transparentBlack, 0.25f, false, false);
#else
    StartScreenFadeBetweenColors(gScreenEffectsAlias, lbl_2_rodata_177C, lbl_2_rodata_1780, 0.25f, false, false);
#endif
    self->state = 1;
}

void BeginLogoFadeOut(Screen* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(transparentBlack, opaqueBlack, 0.25f, true, false);
#else
    StartScreenFadeBetweenColors(gScreenEffectsAlias, lbl_2_rodata_1788, lbl_2_rodata_178C, 0.25f, true, false);
#endif
    self->state = 5;
}

void FinishLogoSequence(Screen* self) {
    if (IsFileUpdateDone(gFileUpdater)) {
#ifdef AWL_HOST
        self->finished = true;
        self->next.scene = 0x18;
        self->next.mode = 0x20;
        gSceneController->Request(0x2A, false);
#else
        self->flag1B8 = true;
        self->field1BC = 0x18;
        self->action = 0x20;
        RequestSceneChange(gSceneController, 0x2A, false);
#endif
    }
}

s32 QueueLogoSprite(Screen* self) {
    TaskManager* tasks = gTasksAlias;
    if (self->state >= 1) {
        QueueMenuClearColor(tasks, 0xFF, 0xFF, 0xFF, 0xFF);
    }
    QueueMenuBlending(tasks);
    QueueMenuDepthTests(tasks);
    QueueMenuAgcPass(tasks);
    return self->sprite.Register(tasks);
}
}
} // namespace ConsoleLogo
