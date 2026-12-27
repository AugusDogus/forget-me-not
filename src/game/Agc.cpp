#include "game/Agc.h"
#include "dolphin/gx/GXImmediate.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXTransform.h"
#include "game/Frame.h"

Agc::Agc() : header(NULL), textures(NULL), textureLoaded(false), lastTexture(0) {}

void Agc::Set(AgcHeader* data, TexturePalette* palette) {
    header = data;
    textures = palette;
    textureLoaded = false;
    lastTexture = 0;
}

void Agc::ResetTexture() {
    textureLoaded = false;
    lastTexture = 0;
}

void Agc::InitTexture(GXTexObj* texture, u32 index) {
    textures->InitTexture(texture, index);
}

AgcGroupData* Agc::Group(u32 root, u32 group) {
    AgcRootData* rootData = &Roots()[root];
    return &Groups(rootData)[group];
}

AgcFrameData* Agc::Frame(u32 root, u32 group, u32 frame) {
    AgcRootData* rootData = &Roots()[root];
    AgcGroupData* groupData = &Groups(rootData)[group];
    return &Frames(groupData)[frame];
}

AgcQuadData* Agc::Quad(u32 root, u32 group, u32 frame, u32 quad) {
    AgcRootData* rootData = &Roots()[root];
    AgcGroupData* groupData = &Groups(rootData)[group];
    AgcFrameData* frameData = &Frames(groupData)[frame];
    return &Quads(frameData)[quad];
}

AgcRootData* Agc::Roots() {
    return At<AgcRootData>(header->roots, 0);
}

AgcGroupData* Agc::Groups(AgcRootData* root) {
    return At<AgcGroupData>(root->groups, 0);
}

AgcFrameData* Agc::Frames(AgcGroupData* group) {
    return At<AgcFrameData>(group->frames, 0);
}

AgcQuadData* Agc::Quads(AgcFrameData* frame) {
    return At<AgcQuadData>(frame->quads, 0);
}

void AgcNode::SetAlphaOffset(s16 delta) {
    for (int i = 0; i < 4; ++i) {
        alphaOffset[i] = delta;
    }
}

void AgcNode::ResetAlpha() {
    for (int i = 0; i < 4; ++i) {
        alphaOffset[i] = 0;
    }
}

void AgcAnimation::Draw() {
    CurrentGroup().Draw();
}

AgcGroup AgcAnimation::CurrentGroup() {
    return GetGroup(groupIndex);
}

AgcGroup AgcAnimation::GetGroup(u32 index) {
    return AgcGroup(*this, index);
}

void AgcAnimation::Select(u32 root) {
    entry = resource->RootAt(root);
    rootIndex = root;
    groupIndex = 0;
    nextTime = GetFrameTime() + CurrentGroup()->duration;
    repeats = 0;
}

void AgcAnimation::Update() {
    u32 now = GetFrameTime();
    while (nextTime < now) {
        u32 next = CurrentGroup().NextGroup(groupIndex, &repeats);
        if (next >= entry->groupCount) {
            next = entry->groupCount - 1;
        }
        if (groupIndex != next) {
            groupIndex = next;
        }
        nextTime += CurrentGroup().entry->duration;
    }
}

AgcGroup::AgcGroup(AgcAnimation& animation, u32 group)
    : AgcElement<AgcGroupData>(animation), mode(Advance), target(0), repeatLimit(0) {
    entry = resource->At<AgcGroupData>(animation.entry->groups, group);
    mode = GetMode();
    target = GetTarget();
    repeatLimit = entry->repeats;
}

void AgcGroup::Select(u32 root, u32 group) {
    entry = resource->GroupAt(root, group);
    mode = GetMode();
    target = GetTarget();
    repeatLimit = entry->repeats;
}

void AgcGroup::Draw() {
    u32 count = entry->frameCount;
    for (u32 i = 0; i < count; ++i) {
        GetFrame(i).Draw();
    }
}

AgcFrame AgcGroup::GetFrame(u32 index) {
    return AgcFrame(*this, index);
}

u32 AgcGroup::NextGroup(u32 index, u32* repeats) {
    u32 next = index + 1;
    switch (mode) {
    case Loop:
        if (repeatLimit != 0) {
            if (repeatLimit > *repeats) {
                ++*repeats;
                return target;
            }
            *repeats = 0;
            return next;
        }
        return target;
    case Hold:
        return index;
    default:
        return next;
    }
}

AgcGroup::Mode AgcGroup::GetMode() {
    u16 flags = entry->flags;
    if (flags & 0x8000) {
        return Loop;
    }
    if (flags & 0x4000) {
        return Hold;
    }
    return Advance;
}

u32 AgcGroup::GetTarget() {
    return entry->flags & 0xFFF;
}

AgcFrame::AgcFrame(AgcGroup& group, u32 frame) : AgcElement<AgcFrameData>(group) {
    entry = resource->At<AgcFrameData>(group.entry->frames, frame);
}

void AgcFrame::Draw() {
    u32 count = entry->quadCount;
    for (u32 i = 0; i < count; ++i) {
        GetQuad(i).Draw();
    }
}

AgcQuad AgcFrame::GetQuad(u32 index) {
    return AgcQuad(*this, index);
}

AgcQuad::AgcQuad(AgcFrame& frame, u32 quad) : AgcElement<AgcQuadData>(frame), x(0), y(0) {
    entry = resource->At<AgcQuadData>(frame.entry->quads, quad);
    x = frame.entry->x;
    y = frame.entry->y;
}

void InitAgcTexture(GXTexObj* texture, Agc* resource, u32 root, u32 group, u32 frame, u32 quad) {
    resource->textures->InitTexture(texture, resource->QuadAt(root, group, frame, quad)->texture);
}

TextureEntry* AgcTexture(TexturePalette* palette, Agc* resource, u32 root, u32 group, u32 frame,
                         u32 quad) {
    return palette->Entry(resource->QuadAt(root, group, frame, quad)->texture);
}

static inline u32 Positive(s16 value) {
    return 0 > value ? 0 : value;
}

static inline u32 ClampAlpha(u8 alpha, s16 delta) {
    // Operand order affects the register allocation in CodeWarrior.
    return Positive(alpha + delta) > 255U ? 255U : Positive(delta + alpha);
}

#ifdef AWL_HOST
extern "C" bool AwlBindButtonPicture(Agc*, const AgcQuadData*, AgcQuadData*);
#endif

void AgcQuad::Draw() {
    AgcQuadData* quad = entry;
    Mtx model, turn;
    PSMTXIdentity(model);
    PSMTXIdentity(turn);
    if (rotation.z != 0.0f) {
        PSMTXRotRad(turn, 'z', rotation.z);
        PSMTXConcat(model, turn, model);
    }
    if (rotation.y != 0.0f) {
        PSMTXRotRad(turn, 'y', rotation.y);
        PSMTXConcat(model, turn, model);
    }
    if (rotation.x != 0.0f) {
        PSMTXRotRad(turn, 'x', rotation.x);
        PSMTXConcat(model, turn, model);
    }
    PSMTXScaleApply(model, model, scale.x, scale.y, scale.z);
    PSMTXTransApply(model, model, position.x + x, position.y + y, position.z);
    GXLoadPosMtxImm(model, 0);

    Agc* atlas = resource;
    u32 index = quad->texture;
#ifdef AWL_HOST
    AgcQuadData hint;
    if (AwlBindButtonPicture(atlas, quad, &hint)) {
        quad = &hint;
        atlas->textureLoaded = false;
    } else
#endif
    if (!atlas->textureLoaded || atlas->lastTexture != index) {
        atlas->lastTexture = index;
        atlas->textureLoaded = true;
        GXTexObj texture;
        atlas->textures->InitTexture(&texture, index);
        GXLoadTexObj(&texture, GX_TEXMAP0);
    }

    u32 colors[4];
    colors[0] = quad->colors[0];
    colors[1] = quad->colors[1];
    colors[2] = quad->colors[2];
    colors[3] = quad->colors[3];
    for (int i = 0; i < 4; ++i) {
        u32 updated = ClampAlpha(colors[i], alphaOffset[i]);
        colors[i] = (colors[i] & 0xFFFFFF00) | (updated & 0xFF);
    }

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2s16(quad->left, quad->top);
    GXColor1u32(colors[0]);
    GXTexCoord2f32(quad->u0, quad->v0);
    GXPosition2s16(quad->right, quad->top);
    GXColor1u32(colors[1]);
    GXTexCoord2f32(quad->u1, quad->v0);
    GXPosition2s16(quad->right, quad->bottom);
    GXColor1u32(colors[2]);
    GXTexCoord2f32(quad->u1, quad->v1);
    GXPosition2s16(quad->left, quad->bottom);
    GXColor1u32(colors[3]);
    GXTexCoord2f32(quad->u0, quad->v1);
}
