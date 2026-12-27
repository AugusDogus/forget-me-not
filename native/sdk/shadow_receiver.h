#pragma once

#include "dolphin/mtx.h"
#include "game/DrawModifier.h"

struct RuntimeTexture;
extern "C" void RestoreShadowReceiver(void*);
extern "C" void DeactivateDepthReceiver();

struct ShaderTileEdge : DrawModifier {
    ShaderTileEdge();
    virtual ~ShaderTileEdge();
    void Apply();
    void Reset();
    void Initialize();
    void Release();
};

struct ShaderReceiver : DrawModifier {
    ShaderReceiver() : enabled(false), sampleGreen(false), alphaOnly(0), tileEdge(0), edge(NULL) {
        PSMTXIdentity(matrix);
    }
    virtual ~ShaderReceiver();
    void Apply();
    void Reset() { RestoreShadowReceiver(this); }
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

struct ShaderDepthReceiver : ShaderReceiver {
    ShaderDepthReceiver() : initialized(false), mask(NULL) {}
    virtual ~ShaderDepthReceiver();
    void Apply();
    void Reset() { DeactivateDepthReceiver(); }
    void Initialize();
    void Release();

    bool initialized;
    RuntimeTexture* mask;
    Mtx maskMatrix;
};
