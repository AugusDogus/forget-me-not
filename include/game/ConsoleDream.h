#ifndef GAME_CONSOLEDREAM_H
#define GAME_CONSOLEDREAM_H

#include "game/ConsoleMovie.h"
#ifdef AWL_HOST
#include "game/Scene.h"
#endif

namespace ConsoleDream {
struct Sleep {
    Sleep();
    ~Sleep();
};

#ifdef AWL_HOST
typedef ::Scene SceneBase;
#else
struct SceneBase {
    u8 data[0x14];
    explicit SceneBase(s32);
    virtual ~SceneBase() {}
    virtual s32 Leave();
    virtual void BeginFrame(u32);
    virtual void EndFrame(u32);
};
#endif

struct Scene : SceneBase {
    Scene(s32 id, s32 mode);
    virtual ~Scene();
    virtual s32 Leave();
    virtual void BeginFrame(u32);
    virtual void EndFrame(u32);

    ConsoleMovie::Dream* movie;
    Task* cardMenu;
    u32 endFrame;
    bool flag24;
    Sleep sleep;
    bool changingChapter;
    s32 mode;
    s32 state;
    ConsoleMovie::Transition next, cardResult;
};
} // namespace ConsoleDream

#endif
