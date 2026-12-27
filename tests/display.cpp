#include <cassert>
#include <cstdint>
#include <cstring>
#include <vector>

#include "disc.h"
#include "game/DisplayList.h"
#include "game/DisplayObject.h"
#include "game/TevSetup.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXTev.h"
#include "dolphin/gx/GXTransform.h"

void captureFarmMatrix(const Mtx matrix);

struct Submission {
    void* data;
    u32 length;
};
static std::vector<Submission> submitted;
static Mtx lastPosition;
static GXColor lastColor;
static bool lighting, vertexColors;
static u32 manualScales, stages;
static unsigned arrays, colors, loads;
static const u8* arrayData[2];

extern "C" {
Vec lbl_802820A0[] = {{0, 1, 0}};
void OSReport(const char*, ...) { assert(false); }

void GXInvalidateVtxCache() {}
void GXCallDisplayList(void* data, u32 length) {
    assert(data && length && !(length & 31));
    submitted.push_back({data, length});
}
void GXSetArray(GXAttr attr, const void* data, u8 stride) {
    assert((attr == GX_VA_POS || attr == GX_VA_NRM) && data && stride == 12);
    arrayData[attr - GX_VA_POS] = static_cast<const u8*>(data);
    ++arrays;
}
void GXLoadPosMtxImm(Mtx matrix, u32 id) {
    assert(id == GX_PNMTX0);
    captureFarmMatrix(matrix);
    PSMTXCopy(matrix, lastPosition);
    ++loads;
}
void GXLoadNrmMtxImm(Mtx matrix, u32 id) {
    assert(id == GX_PNMTX0 && !std::memcmp(matrix, lastPosition, sizeof(Mtx)));
}
void GXSetCurrentMtx(u32 id) { assert(id == GX_PNMTX0); }
void GXSetChanMatColor(GXChannelID channel, GXColor color) {
    assert(channel == GX_COLOR0A0);
    lastColor = color;
    ++colors;
}
void ConfigureDisplayLightChannels(bool lit, bool useVertexColors) {
    lighting = lit;
    vertexColors = useVertexColors;
}
int GetSpecularLightMask() { return 1; }
void ApplySpecularLighting(u8, f32) {}
void GXSetTexCoordGen2(GXTexCoordID, GXTexGenType, GXTexGenSrc, u32, GXBool, u32) {}
void GXSetNumChans(u8) {}
void GXSetNumTexGens(u8) {}
void GXSetNumTevStages(u8 count) { stages = count; }
void GXSetTevOrder(GXTevStageID, GXTexCoordID, GXTexMapID, GXChannelID) {}
void GXSetTevColorIn(GXTevStageID, GXTevColorArg, GXTevColorArg, GXTevColorArg, GXTevColorArg) {}
void GXSetTevColorOp(GXTevStageID, GXTevOp, GXTevBias, GXTevScale, GXBool, GXTevRegID) {}
void GXSetTevAlphaIn(GXTevStageID, GXTevAlphaArg, GXTevAlphaArg, GXTevAlphaArg, GXTevAlphaArg) {}
void GXSetTevAlphaOp(GXTevStageID, GXTevOp, GXTevBias, GXTevScale, GXBool, GXTevRegID) {}
void GXSetTevSwapMode(GXTevStageID, GXTevSwapSel, GXTevSwapSel) {}
void GXSetTexCoordScaleManually(GXTexCoordID coord, u8 enabled, u16 width, u16 height) {
    if (enabled) {
        assert(width == 64 && height == 32);
        manualScales |= 1u << coord;
    } else {
        assert(width == 1 && height == 1 && (manualScales & (1u << coord)));
        manualScales &= ~(1u << coord);
    }
}
}

static void checkList(const DisplayList& list) {
    assert(list.words && !(reinterpret_cast<uintptr_t>(list.words) & 31));
    assert(list.length > 0 && !(list.length & 31));
}

static void expectSubmission(u32 index, void* data, u32 length) {
    assert(index < submitted.size() && submitted[index].data == data && submitted[index].length == length);
}

void checkTextureList(const GplModifier& item);

u32 checkSection(GplResource* resource, u16 index, TexturePalette* textures) {
    GplInstance* object;
    CreateDisplayObject(&object, resource, index, nullptr);
    GplSection* section = resource->palette->entries[index].section;
    SectionModifiers* mods = object->modifiers;
    assert(object->section == section && object->visible && !object->overrideColor);
    assert(mods == &resource->modifiers->sections[index] && mods->count == section->display->count);
    checkList(mods->setup);
    assert(mods->setup.length <= 96);
    const u8* setup = reinterpret_cast<const u8*>(mods->setup.words);
    // The first two CP register writes give the position base and index stride.
    assert(setup[0] == 8 && setup[1] == 0xA0 && setup[6] == 8 && setup[7] == 0xB0);
    assert(setup[11] == section->positions->components * GplComponentBytes(section->positions->format));
    Mtx view;
    PSMTXIdentity(view);
    submitted.clear();
    EnableTextures(textures != nullptr);
    u32 bindings = 0;
    object->Draw(view, 0);
    assert(lighting == bool(section->normals && section->colors));
    assert(vertexColors == (!section->colors || section->colors->count != 1));
    expectSubmission(0, mods->setup.words, mods->setup.length);
    u32 next = 1;
    DisplayList* pending = nullptr;
    for (u32 j = 0; j < mods->count; ++j) {
        GplModifier& item = mods->items[j];
        GplCommand* cmd = &section->display->commands[j];
        assert(item.command == cmd && !item.hook);
        assert(bool(item.texture) == (cmd->type == 1 && textures));
        if (cmd->type == 1) {
            if (textures) {
                u32 id = cmd->value & 0x1FFF;
                assert(id < textures->count && item.texture == &textures->entries[id]);
                checkList(item.list);
                checkTextureList(item);
                expectSubmission(next++, item.list.words, item.list.length);
                ++bindings;
            } else {
                assert(item.list.words && !item.list.length);
            }
        } else if (cmd->type == 2) {
            checkList(item.list);
            assert(item.list.length == 32);
            expectSubmission(next++, item.list.words, item.list.length);
        } else {
            assert(cmd->type == 3 || cmd->type == 0x80);
            checkList(item.list);
            pending = &item.list;
        }
        if (cmd->data) {
            if (pending) {
                expectSubmission(next++, pending->words, pending->length);
                pending = nullptr;
            }
            expectSubmission(next++, cmd->data, cmd->length);
        }
    }
    assert(next == submitted.size());
    ReleaseDisplayObject(&object);
    assert(!object);
    EnableTextures(true);
    return bindings;
}

static void checkMaterial() {
    MaterialState state = {0x54321, true, 64, 32};
    TevSetup setup(false);
    ResetTexCoordScales();
    stages = 0;
    SetStageCallback([](TevSetup* target, MaterialState* material) {
        target->AddMaterial(material);
        material->enabled = false;
    });
    ApplyStages(&setup, &state);
    assert(setup.count == 6 && !state.enabled && stages == 0);

    SetStageCallback(nullptr);
    ApplyStages(&setup, &state);
    assert(setup.count == 6 && stages == 6 && setup.coordCount == 4 && setup.textureCount == 4);
    assert(manualScales == 15 && setup.channelCount == 2);
    assert(setup.orders[0].channel == GX_COLOR0A0 && setup.orders[1].channel == GX_COLOR_NULL);
    assert(setup.orders[4].texture == GX_TEXMAP_NULL && setup.orders[5].channel == GX_COLOR1A1);
    RestoreTexCoordScales();
    assert(!manualScales);
}

void checkTextures();

static void checkDrawOverrides() {
    GplSection section = {};
    SectionModifiers modifiers = {};
    GplInstance object = {};
    object.Initialize();
    object.section = &section;
    object.modifiers = &modifiers;
    Mtx view;
    PSMTXIdentity(view);
    u8 vertices[12] = {};
    const GXColor color = {12, 34, 56, 78};
    object.SetColor(color);
    SetDisplayVertices(vertices);
    arrays = colors = loads = 0;
    object.Hide();
    object.Draw(view, 0);
    assert(!arrays && !colors && !loads);
    object.Show();
    object.Draw(view, 0);
    assert(loads == 1 && arrays == 2 && colors == 1 && !vertexColors);
    assert(arrayData[0] == vertices && arrayData[1] == vertices + 6);
    assert(!std::memcmp(&lastColor, &color, sizeof(color)));
    object.ClearColor();
    SetDisplayVertices(nullptr);
    object.Draw(view, 0);
    assert(loads == 2 && arrays == 2 && colors == 1 && vertexColors);
}

void checkDisplay() {
    checkTextures();
    checkMaterial();
    InitializeDisplay();
    checkDrawOverrides();
    assert(IsEmpty(nullptr));
    RenderObject(nullptr);
    GplInstance blank = {};
    blank.Initialize();
    assert(IsEmpty(&blank) && !blank.section && blank.visible);
}
