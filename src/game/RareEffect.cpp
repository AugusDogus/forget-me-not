#include "game/RareEffect.h"
#include "game/ActorModel.h"
#include "game/Camera.h"
#include "game/CropModels.h"
#include "game/Curve.h"
#include "game/DayTimer.h"
#include "game/DrawModifier.h"
#include "game/MapResources.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "dolphin/gx/GXPixel.h"
#include "dolphin/gx/GXStruct.h"

#ifdef __MWERKS__
extern "C" double sin(double);
extern "C" double floor(double);
void* operator new(size_t, void*);
#else
#include <math.h>
#include <new>
#endif

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
// ConstructMapSound and fn_8014D1E8 operate on the full native sound node.
struct CropParticle : MapSound {};
#else
struct CropParticle {
    CropParticle();
    ~CropParticle();
    u8 state[0xA0];
};
#endif

struct ParticleManager {
    void Start(CropParticle*, Vec*, int index, f32 radius);
    void Stop(CropParticle*);
};

struct SpriteBase {
    SpriteBase();
    ~SpriteBase();
    void SetRect(f32 left, f32 top, f32 right, f32 bottom);
    void Draw(MtxPtr view, void* texture);

    int mode;
    Vec position, rotation, scale;
    f32 bounds[4];
    GXColor color;
    u8 textureState[0x30];
};

struct Sprite : SpriteBase {};

struct EffectTextures {
    void* Get(int group, int index);
};

extern ParticleManager* gParticles;
extern EffectTextures* gEffectTextures;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

struct CropEffect {
    virtual ~CropEffect() {}
    virtual void Init(int) {}
    virtual void Stop() {}
    virtual void Draw() {}
    virtual void Update() {}
    virtual bool Apply(ActorModel*) { return false; }
    virtual void BeforeDraw() {}
    virtual void AfterDraw() {}
    virtual void Trigger() {}

    RareEffectManager* manager;
    Vec position;
};

struct PulseCrop : CropEffect {
    ~PulseCrop() {}
    void Init(int);
    void Stop() {}
    bool Apply(ActorModel* model);
    void Update();

    bool active;
    f32 phase;
};

struct SpinningCrop : CropEffect {
    ~SpinningCrop() {}
    void Init(int index);
    void Stop() {}
    bool Apply(ActorModel* model);
    void Update();

    f32 angle, speed, maxSpeed;
};

struct DayCrop : CropEffect {
    ~DayCrop() {}
    void Init(int index) { variant = index; }
    void Stop() {}
    bool Apply(ActorModel* model);

    u32 variant;
};

struct NightCrop : CropEffect {
    ~NightCrop() {}
    void Init(int index) { variant = index; }
    void Stop() {}
    bool Apply(ActorModel* model);

    u32 variant;
};

struct SwayingCrop : CropEffect {
    ~SwayingCrop() {}
    void Init(int index);
    void Stop();
    void Update();
    bool Apply(ActorModel* model);

    int field14;
    CropParticle particle;
    int frame;
    f32 amplitude;
};

struct GlowingCrop : CropEffect {
    ~GlowingCrop() {}
    void Init(int index);
    void Stop() {}
    void Update();
    void Draw();
    void BeforeDraw();
    void AfterDraw();

    int tint, frame;
    f32 intensity;
    ColorModifier modifier;
};

struct ShakingCrop : CropEffect {
    ~ShakingCrop() {}
    void Init(int) { active = false; }
    void Stop() {}
    void Update();
    bool Apply(ActorModel* model);
    void Trigger();

    bool active;
    int ticks, frame;
    f32 amplitude;
};

static const GXColor cropColors[] = {
    {255, 128, 128, 255}, {128, 128, 255, 255},
    {255, 255, 128, 255}, {255, 255, 255, 255},
};
static CurvePoint glowCurve[] = {
    {0.0f, 0.0f}, {1.0f, 0.5f}, {1.0f, 3.0f},
    {0.0f, 3.5f}, {0.0f, 4.0f},
};
static char effectFile[] = "RareEffect.cpp";
static char effectPath[] = "farm-rare.anm.arc";
static Sprite glow;
static u8* vertices[5];
static bool updated[5];

RareEffect::RareEffect(RareEffectManager* owner, const Vec& point, u32 index) {
    manager = owner;
    position = point;
    variant = index;
    effect = 0;
    storage = new (effectFile, 620) u8[sizeof(SwayingCrop)];
}

RareEffect::~RareEffect() {
    Clear();
    delete[] storage;
}

void RareEffect::Configure(u32 crop, u32 index, u32 stage, u32 mode) {
    // Crop ids are the species numbers from the seed and produce table.
    u32 kind = 9;
    int arg = 0;
    bool visible = mode != 0;
    bool full = mode == 2;
    if (crop == 0x14 && visible) {
        kind = 0;
    }
    if (crop == 0x36 && stage == 4) {
        kind = 1;
        arg = index;
    }
    if (crop == 0x3B && stage == 4) {
        kind = 2;
        arg = variant != 0 ? 1 : 0;
    }
    if (crop == 0x3C && stage == 4) {
        kind = 3;
        arg = variant != 0 ? 1 : 0;
    }
    if (crop == 0x18 && full) {
        kind = 4;
        arg = index;
    }
    if (crop == 0x19 && full) {
        kind = 4;
        arg = index + 3;
    }
    if (crop == 0x1A && full) {
        kind = 4;
        arg = index + 6;
    }
    if (crop == 0x1B && full) {
        kind = 4;
        arg = index + 9;
    }
    if (crop == 0x1C && visible) {
        kind = 5;
        arg = 0;
    }
    if (crop == 0x1D && visible) {
        kind = 5;
        arg = 1;
    }
    if (crop == 0x1E && visible) {
        kind = 5;
        arg = 2;
    }
    if (crop == 0x1F && visible) {
        kind = 5;
        arg = 3;
    }
    if (crop == 0x37 && stage == 4) {
        kind = 7;
    }
    Clear();
    effect = Create(kind, arg);
}

void RareEffect::Clear() {
    if (effect) {
        Release(effect);
        effect = 0;
    }
}

s32 RareEffect::BeginUpdate(u32) {
    if (effect) effect->Update();
    gTasks->DrawQueue::Register(this, 0x8002);
    return 0;
}

s32 RareEffect::Draw(u32) {
    if (effect) effect->Draw();
    return 0;
}

bool RareEffect::Apply(ActorModel* model) {
    if (effect) return effect->Apply(model);
    return false;
}

void RareEffect::BeforeDraw() {
    if (effect) effect->BeforeDraw();
}

void RareEffect::AfterDraw() {
    if (effect) effect->AfterDraw();
}

void RareEffect::Trigger() {
    if (effect) effect->Trigger();
}

RareEffectManager::RareEffectManager() {
    LoadAnimation(&bank, effectPath);
    CreatePlayback(&pulse);
    pulse->SetClip(bank->Clip(0, 0), 0.0f);
    pulse->SetLoop(1);
    CreatePlayback(&first);
    first->SetClip(bank->Clip(0, 2), 0.0f);
    first->SetLoop(1);
    CreatePlayback(&second);
    second->SetClip(bank->Clip(0, 1), 0.0f);
    second->SetLoop(1);
}

RareEffectManager::~RareEffectManager() {
    CloseAnimation(&bank);
    DestroyPlayback(&pulse);
    DestroyPlayback(&first);
    DestroyPlayback(&second);
}

void RareEffectManager::Initialize(CropModels* models) {
    u32 size = models->VertexBytes();
    for (int i = 0; i < 5; ++i) {
        vertices[i] = new (effectFile, 909) u8[size];
    }
    gTasks->Register(this, 0x7000);
}

void RareEffectManager::Shutdown() {
    for (int i = 0; i < 5; ++i) {
        delete[] vertices[i];
        vertices[i] = 0;
    }
    static_cast<ScheduledTask*>(this)->Unlink();
    static_cast<DrawTask&>(*this).Unlink();
}

s32 RareEffectManager::BeginUpdate(u32) {
    for (int i = 0; i < 5; ++i) updated[i] = false;
    return 0;
}

CropEffect* RareEffect::Create(u32 kind, int arg) {
    CropEffect* body;
    switch (kind) {
    case 0: body = new (storage) PulseCrop; break;
    case 1: body = new (storage) SpinningCrop; break;
    case 2: body = new (storage) DayCrop; break;
    case 3: body = new (storage) NightCrop; break;
    case 4: body = new (storage) SwayingCrop; break;
    case 5: body = new (storage) GlowingCrop; break;
    case 7: body = new (storage) ShakingCrop; break;
    default: body = 0; break;
    }
    if (body) {
        body->manager = manager;
        Vec point = position;
        body->position = point;
        body->Init(arg);
    }
    return body;
}

void RareEffect::Release(CropEffect* body) {
    // Storage belongs to the task and is reused on the next configuration.
    if (body) body->Stop();
}

static const f32 Tau = 6.283185307179586f;

void ShakingCrop::Update() {
    if (active) {
        ++ticks;
        ++frame;
        if (frame >= 7) {
            frame = 0;
            if (ticks >= 30) active = false;
        }
    }
}

bool ShakingCrop::Apply(ActorModel* model) {
    Mtx matrix;
    f32 angle;
    if (active) {
        f32 wave = (f32)sin(Tau * frame / 7.0f);
        angle = wave;
        angle *= amplitude;
        angle = (Tau / 32) * angle;
    } else {
        angle = 0.0f;
    }
    PSMTXRotRad(matrix, 'x', angle);
    model->CorrectFirst(matrix, 1);
    return false;
}

void ShakingCrop::Trigger() {
    active = true;
    ticks = 0;
    frame = 0;
    amplitude = 1.0f;
}

void GlowingCrop::Init(int index) {
    tint = index;
    frame = 0;
    intensity = 0.0f;
}

void GlowingCrop::Update() {
    ++frame;
    frame = (frame + 120) % 120;
    intensity = SampleCurve(glowCurve, 5, frame / 30.0f);
}

void GlowingCrop::Draw() {
    Vec point;
    Vec offset = {0.0f, 1.0f, 0.0f};
    PSVECAdd(&position, &offset, &point);
    GXColor color = cropColors[tint];
    color.r *= intensity;
    color.g *= intensity;
    color.b *= intensity;
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    glow.position = point;
    f32 half = 0.5f;
    glow.SetRect(-half, half, half, -half);
    glow.color = color;
    glow.Draw(gCamera->View(), gEffectTextures->Get(2, 2));
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
}

void GlowingCrop::BeforeDraw() {
    GXColor color;
    color.a = 255;
    color.r = color.g = color.b = 255.0f * intensity;
    modifier.SetColor(color);
    modifier.Apply();
}

void GlowingCrop::AfterDraw() {
    modifier.Reset();
}

void SwayingCrop::Init(int index) {
    gParticles->Start(&particle, &position, index, 1.5f);
    frame = 0;
    amplitude = 1.0f;
}

void SwayingCrop::Stop() {
    gParticles->Stop(&particle);
}

static inline bool Nearby(const Vec& point) {
    SoundRegion area;
    area.center = point;
    area.radius = 1.5f;
    AreaResult result;
#ifdef AWL_HOST
    gMapWorld->Measure(&result, &area, 0, 0, &gSaveGame->positions[0], 0.0f);
#else
    gMapWorld->Measure(&result, &area, 0, 0, &Field<Vec>(gSaveGame, 0x29C78), 0.0f);
#endif
    return result.zone == AreaResult::Inside;
}

static inline void Approach(f32& value, f32 target, f32 step) {
    if (value < target) {
        value += step;
        if (value > target) value = target;
    } else if (value > target) {
        value -= step;
        if (value < target) value = target;
    }
}

void SwayingCrop::Update() {
    f32 target;
    if (Nearby(position)) target = 1.0f;
    else target = 0.0f;
    Approach(amplitude, target, 1.0f / 30);
    ++frame;
    frame = (frame + 15) % 15;
}

bool SwayingCrop::Apply(ActorModel* model) {
    Mtx matrix;
    f32 wave = (f32)sin(Tau * frame / 15.0f);
    f32 angle = wave * amplitude;
    angle = (Tau / 16) * angle;
    PSMTXRotRad(matrix, 'x', angle);
    model->CorrectFirst(matrix, 1);
    return false;
}

// A slot represents one pose shared by every plant using that effect.
// The first draw skins it. Later plants only need their rigid transforms.
static inline void UpdateVertices(ActorModel* model, int slot) {
    if (!updated[slot]) {
        updated[slot] = true;
        model->SetVertices(vertices[slot]);
        model->Update();
    } else {
        model->SetVertices(vertices[slot]);
        model->UpdateRigid();
    }
}

static inline int CropSlot(u32 variant, int first, int second) {
    int slot = second;
    if (variant == 0) slot = first;
    return slot;
}

bool NightCrop::Apply(ActorModel* model) {
    Playback* player = variant == 0 ? manager->first : manager->second;
    s32 time = gDayTimer->Seconds();
    // Opposite phase to the day crop, with midnight wrapping to noon.
    time = s32(u32(time) - 43200);
    time = (time + 86400) % 86400;
    player->SetFraction(time / 86400.0f);
    player->CopyTo(model->Player());
    model->Pose()->SetEuler(0.0f, 0.0f, 0.0f);
    UpdateVertices(model, CropSlot(variant, 3, 4));
    return true;
}

bool DayCrop::Apply(ActorModel* model) {
    Playback* player = variant == 0 ? manager->first : manager->second;
    s32 time = gDayTimer->Seconds();
    time = (time + 86400) % 86400;
    player->SetFraction(time / 86400.0f);
    player->CopyTo(model->Player());
    model->Pose()->SetEuler(0.0f, 0.0f, 0.0f);
    UpdateVertices(model, CropSlot(variant, 1, 2));
    return true;
}

void SpinningCrop::Init(int index) {
    switch (index) {
    case 0: default: maxSpeed = Tau / 30; break;
    case 1: maxSpeed = Tau / 20; break;
    case 2: maxSpeed = Tau / 15; break;
    }
    speed = maxSpeed;
    angle = 0.0f;
}

bool SpinningCrop::Apply(ActorModel* model) {
    Mtx matrix;
    PSMTXRotRad(matrix, 'y', angle);
    model->CorrectFirst(matrix, 1);
    return false;
}

void SpinningCrop::Update() {
    f32 target;
    if (Nearby(position)) target = 0.0f;
    else target = maxSpeed;
    Approach(speed, target, Tau / 900);
    angle += speed;
    f32 turns = angle / Tau;
    turns -= (f32)floor(turns);
    angle = Tau * turns;
}

void PulseCrop::Init(int) {
    active = false;
    phase = 0.0f;
}

bool PulseCrop::Apply(ActorModel* model) {
    if (!active) return false;
    Playback* player = manager->pulse;
    player->SetFraction(0.975f * phase);
    player->CopyTo(model->Player());
    UpdateVertices(model, 0);
    return true;
}

void PulseCrop::Update() {
    phase = (gDayTimer->Seconds() % 240) / 240.0f;
    if (phase == 0.0f || phase == 0.5f) {
        if (!active && !Nearby(position)) {
            active = true;
        } else if (active && Nearby(position)) {
            active = false;
        }
    }
}
