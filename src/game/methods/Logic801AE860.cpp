#include "game/DisplayObject.h"
#include "game/Memory.h"

extern "C" {
extern GXTexObj* materialTextureSlots[8];
extern MtxPtr materialTextureMatrices[8];
extern GXColor materialTevColors[8];
extern u32 materialShaderOptions[8];
void SetAlphaLightMode(u32);
void ConfigureShadowReceiverMaterial(MaterialState*);
f64 sin(f64);
}

struct Shader {
    virtual ~Shader() {}

    virtual void Begin();
    virtual void End();
    virtual void Apply() = 0;
    virtual void Restore() = 0;
};

#ifdef AWL_HOST
#include "sdk/water.h"
#else
struct ShaderEffect {
    virtual ~ShaderEffect() {}

    virtual void Update();
    virtual void Begin();
    virtual void End();
    virtual void Apply();
    virtual void Restore();
    Shader* shader;
};

struct FadeEffect : ShaderEffect {
    FadeEffect(Shader*);
    virtual void Update();
    virtual void Apply();
    s32 frame;
    f32 offset;
    GXColor color;
};

FadeEffect::FadeEffect(Shader* shader) {
    this->shader = shader;
}
#endif

static inline f32 FadeAlpha(s32 t) {
    if (t < 30)
        return t / 30.0f;
    if (t < 120)
        return 1.0f;
    return (240 - t) / 120.0f;
}

void FadeEffect::Update() {
    frame = (frame + 1) % 240;
    s32 t = frame;
    f32 value = 1.0f - static_cast<f32>(sin(2.0943952f * t / 240.0f));
    f32 alpha = FadeAlpha(t);
    color.r = 0;
    color.g = 0;
    color.b = 0;
    color.a = static_cast<u8>(255.0f * alpha);
    offset = value;
}

static inline void SetFadeColor(GXColor color) {
    materialTevColors[0].r = color.r;
    materialTevColors[0].g = color.g;
    materialTevColors[0].b = color.b;
    materialTevColors[0].a = color.a;
}

void FadeEffect::Apply() {
    SetFadeColor(color);
}

#ifdef AWL_HOST
#include "sdk/shadow_receiver.h"
#else
struct ShaderTileEdge : Shader {
    ShaderTileEdge();
    virtual ~ShaderTileEdge();
    virtual void Apply();
    virtual void Restore();
    void Initialize();
    void Release();
};

struct ShaderReceiver : Shader {
    virtual ~ShaderReceiver();
    virtual void Apply();
    virtual void Restore();
    virtual void Initialize();
    virtual void Release();
    void SetTexture(const GXTexObj& source);

    bool enabled;
    GXTexObj texture;
    Mtx matrix;
    bool sampleGreen;
    u8 alphaOnly, tileEdge;
    ShaderTileEdge* edge;
};
#endif

ShaderReceiver::~ShaderReceiver() {
    Release();
}

void ShaderReceiver::Initialize() {
    edge = new ("ShaderReceiver.cpp", 42) ShaderTileEdge();
    edge->Initialize();
}

void ShaderReceiver::Release() {
    if (edge != NULL) {
        edge->Release();
        delete edge;
        edge = NULL;
    }
}

void ShaderReceiver::SetTexture(const GXTexObj& source) {
    texture = source;
    enabled = true;
}

void ShaderReceiver::Apply() {
    if (enabled) {
        SetMaterialCallback(ConfigureShadowReceiverMaterial);
        materialTextureSlots[0] = &texture;
        materialTextureMatrices[0] = matrix;
        materialShaderOptions[0] = sampleGreen;
        materialShaderOptions[1] = alphaOnly;
        materialShaderOptions[2] = tileEdge;
        SetAlphaLightMode(sampleGreen ? 1 : 2);
        edge->Apply();
    }
}
