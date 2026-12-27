#ifndef GAME_SCREEN_EFFECT_H
#define GAME_SCREEN_EFFECT_H

#include "game/ScreenFade.h"

struct CaptureTexture;

struct ScreenBlur {
    void Start();
    void Stop();
    void Draw(int level);

    bool active;
    CaptureTexture* capture;
};

struct ScreenEffect : Task {
    virtual ~ScreenEffect() {}
    virtual void Start() {}
    virtual void Stop() {}
    virtual bool Finished() const { return true; }
    s32 BeginUpdate(u32) { return 0; }
    s32 Draw(u32) { return 0; }

    bool active;
    int frame;
};

struct BlurEffect : ScreenEffect {
    BlurEffect();
    ~BlurEffect();
    void Start();
    void Stop();
    bool Finished() const;
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

    ScreenBlur blur;
};

struct BlackoutEffect : ScreenEffect {
    BlackoutEffect();
    ~BlackoutEffect();
    void Start();
    void Stop();
    bool Finished() const;
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

    ScreenBlur blur;
};

struct MushEffect : ScreenEffect {
    MushEffect();
    ~MushEffect();
    void Start();
    void Stop();
    bool Finished() const;
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

    CaptureTexture* texture;
    ScreenBlur blur;
};

struct ScreenEffectTask;
extern ScreenEffectTask* gScreenEffects;

struct ScreenEffectTask : Singleton<ScreenEffectTask, &gScreenEffects> {
    ScreenEffectTask();
    void Start(int index);
    void Stop(int index);
    u8* Acquire(u32 bytes);
    void Release();
    ScreenEffect* Effect(int index);

    // The first member can be passed directly to the fade routines.
    ScreenFade fade;
    BlurEffect blur;
    BlackoutEffect blackout;
    MushEffect mush;
    u8* buffer;
    u32 capacity;
    int refs;
};

#endif
