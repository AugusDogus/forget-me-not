#ifndef GAME_RARE_EFFECT_H
#define GAME_RARE_EFFECT_H

#include "game/Task.h"
#include "dolphin/mtx.h"

struct ActorModel;
struct AnimationBank;
struct Playback;
struct CropModels;
struct CropEffect;

struct RareEffectManager : Task {
    RareEffectManager();
    ~RareEffectManager();
    void Initialize(CropModels* models);
    void Shutdown();
    s32 BeginUpdate(u32 events);

    AnimationBank* bank;
    Playback* pulse;
    Playback* first;
    Playback* second;
};

struct RareEffect : Task {
    RareEffect(RareEffectManager* owner, const Vec& position, u32 variant);
    ~RareEffect();
    void Configure(u32 crop, u32 index, u32 stage, u32 mode);
    void Clear();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    bool Apply(ActorModel* model);
    void BeforeDraw();
    void AfterDraw();
    void Trigger();
    CropEffect* Create(u32 kind, int arg);
    void Release(CropEffect* body);

    u8* storage;
    CropEffect* effect;
    RareEffectManager* manager;
    Vec position;
    u32 variant;
};

#endif
