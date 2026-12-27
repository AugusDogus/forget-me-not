#ifndef GAME_AGC_H
#define GAME_AGC_H

#include "dolphin/mtx.h"
#include "game/Texture.h"

// AGC animation files reference the accompanying TPL by texture index.
// Every table offset is relative to the start of the AGC header.
struct AgcHeader {
    u32 magic;
    u32 rootCount;
    u32 roots;
};

struct AgcRootData {
    u32 groupCount;
    u32 groups;
};

struct AgcGroupData {
    u32 frameCount;
    u32 frames;
    u16 flags;
    u16 repeats;
    u32 duration;
    u32 field10;
};

struct AgcFrameData {
    u32 quadCount;
    u32 quads;
    s16 x, y;
};

struct AgcQuadData {
    u32 texture;
    s16 left, top, right, bottom;
    u32 colors[4];
    f32 u0, v0, u1, v1;
};

struct AgcKey {
    u8 root;
    u8 group;
    u8 frame;
};

struct Agc {
    Agc();
    virtual ~Agc() {}
    void Set(AgcHeader* header, TexturePalette* textures);
    void ResetTexture();
    void InitTexture(GXTexObj* texture, u32 index);

    AgcHeader* header;
    TexturePalette* textures;
    bool textureLoaded;
    u32 lastTexture;

    AgcGroupData* Group(u32 root, u32 group);
    AgcFrameData* Frame(u32 root, u32 group, u32 frame);
    AgcQuadData* Quad(u32 root, u32 group, u32 frame, u32 quad);

    AgcRootData* Roots();
    AgcGroupData* Groups(AgcRootData* root);
    AgcFrameData* Frames(AgcGroupData* group);
    AgcQuadData* Quads(AgcFrameData* frame);

    template <class T> T* At(u32 offset, u32 index) {
        return reinterpret_cast<T*>(reinterpret_cast<u8*>(header) + offset) + index;
    }

    AgcRootData* RootAt(u32 i) {
        return At<AgcRootData>(header->roots, i);
    }

    AgcGroupData* GroupAt(u32 root, u32 group) {
        return At<AgcGroupData>(RootAt(root)->groups, group);
    }

    AgcFrameData* FrameAt(u32 root, u32 group, u32 frame) {
        return At<AgcFrameData>(GroupAt(root, group)->frames, frame);
    }

    AgcQuadData* QuadAt(u32 root, u32 group, u32 frame, u32 quad) {
        return At<AgcQuadData>(FrameAt(root, group, frame)->quads, quad);
    }
};

struct AgcNode {
    virtual ~AgcNode() {}
    virtual void Draw() = 0;

    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alphaOffset[4];

    AgcNode() {}
    explicit AgcNode(Agc* data);
    AgcNode(const AgcNode& other)
        : resource(other.resource), position(other.position), rotation(other.rotation),
          scale(other.scale) {
        for (int i = 0; i < 4; ++i) {
            alphaOffset[i] = other.alphaOffset[i];
        }
    }

    void SetPosition(f32 x, f32 y) {
        position.x = x;
        position.y = y;
    }

    void SetAlphaOffset(s16 delta);
    void ResetAlpha();
};

template <class T> struct AgcElement : AgcNode {
    T* entry;
    T* operator->() { return entry; }
    AgcElement() : entry(NULL) {}
    explicit AgcElement(Agc* data);
    explicit AgcElement(AgcNode& parent) : AgcNode(parent), entry(NULL) {}
    virtual ~AgcElement() {}
};

struct AgcGroup;
struct AgcFrame;
struct AgcQuad;

struct AgcAnimation : AgcElement<AgcRootData> {
    AgcAnimation() {}
    explicit AgcAnimation(Agc* data);
    virtual ~AgcAnimation() {}
    void Draw();
    void Select(u32 root);
    void Update();
    AgcGroup CurrentGroup();
    AgcGroup GetGroup(u32 index);

    u32 rootIndex;
    u32 groupIndex;
    u32 nextTime;
    u32 repeats;
};

struct AgcGroup : AgcElement<AgcGroupData> {
    explicit AgcGroup(Agc* data);
    AgcGroup(AgcAnimation& animation, u32 group);
    virtual ~AgcGroup() {}
    void Draw();
    void Select(u32 root, u32 group);
    AgcFrame GetFrame(u32 index);

    enum Mode { Advance, Loop, Hold };
    Mode GetMode();
    u32 GetTarget();
    u32 NextGroup(u32 index, u32* repeats);

    Mode mode;
    u32 target;
    u32 repeatLimit;
};

struct AgcFrame : AgcElement<AgcFrameData> {
    explicit AgcFrame(Agc* data);
    AgcFrame(AgcGroup& group, u32 frame);
    virtual ~AgcFrame() {}
    void Draw();
    AgcQuad GetQuad(u32 index);
};

struct AgcQuad : AgcElement<AgcQuadData> {
    AgcQuad(AgcFrame& frame, u32 quad);
    virtual ~AgcQuad() {}
    void Draw();

    s16 x, y;
};

void InitAgcTexture(GXTexObj* texture, Agc* resource, u32 root, u32 group, u32 frame, u32 quad);
TextureEntry* AgcTexture(TexturePalette* palette, Agc* resource, u32 root, u32 group, u32 frame,
                         u32 quad);

#endif
