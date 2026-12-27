#include "game/DisplayListBuilder.h"
#include "game/TevSetup.h"
#include "game/TextureCache.h"
#include "dolphin/gd/GDGeometry.h"
#include "dolphin/gd/GDTexture.h"
#include "dolphin/gx/GXGet.h"
#ifdef AWL_HOST
#include "dolphin/gx/GXGeometry.h"
#endif
#include "dolphin/os.h"

// Each latitude has sixteen longitudes, starting on +X and stepping toward +Z.
// The three intermediate X coordinates are r * cos(22.5, 45, 67.5 degrees).
#define GPL_NORMAL_RING(y, r, a, b, c)                       \
    {r, y, 0.0f},   {a, y, c},   {b, y, b},   {c, y, a},    \
    {0.0f, y, r},   {-c, y, a},  {-b, y, b},  {-a, y, c},   \
    {-r, y, 0.0f},  {-a, y, -c}, {-b, y, -b}, {-c, y, -a},  \
    {-0.0f, y, -r}, {c, y, -a},  {b, y, -b},  {a, y, -c}
#define GPL_LATITUDE(y, r)                                        \
    GPL_NORMAL_RING(y, static_cast<f32>(r),                        \
                    static_cast<f32>((r) * 0.9238795325112867),   \
                    static_cast<f32>((r) * 0.7071067811865476),   \
                    static_cast<f32>((r) * 0.3826834323650898))

// The two poles bracket fifteen rings at 12-degree intervals, from +84 to -84.
// The table ends with one additional zero vector.
static const Vec gplNormals[] = {
    {0.0f, 1.0f, 0.0f},
    GPL_LATITUDE(0.994521895f, 0.10452846326765347),
    GPL_LATITUDE(0.951056516f, 0.30901699437494745),
    GPL_LATITUDE(0.866025404f, 0.5),
    GPL_LATITUDE(0.743144825f, 0.6691306063588582),
    GPL_LATITUDE(0.587785252f, 0.8090169943749475),
    GPL_LATITUDE(0.406736643f, 0.9135454576426009),
    GPL_LATITUDE(0.207911691f, 0.9781476007338057),
    GPL_LATITUDE(0.0f, 1.0),
    GPL_LATITUDE(-0.207911691f, 0.9781476007338057),
    GPL_LATITUDE(-0.406736643f, 0.9135454576426009),
    GPL_LATITUDE(-0.587785252f, 0.8090169943749475),
    GPL_LATITUDE(-0.743144825f, 0.6691306063588582),
    GPL_LATITUDE(-0.866025404f, 0.5),
    GPL_LATITUDE(-0.951056516f, 0.30901699437494745),
    GPL_LATITUDE(-0.994521895f, 0.10452846326765347),
    {0.0f, -1.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},
};

#undef GPL_LATITUDE
#undef GPL_NORMAL_RING

static u8 normalFormat = GX_F32 << 4;
static u8 normalComponents = 3;

// The game builds this SDK routine with its own vertex conversion code.
#define ASSERTMSGLINE(line, condition, msg) ((void)0)
#include <gd/GDVertexFormat.inc>
#undef ASSERTMSGLINE

u32 GplResource::SkinBytes() const {
    u16 i = 0;
    GeoPalette* data = palette;
    u32 count = data->count;
    for (; i < count; ++i) {
        GplSection* section = data->entries[i].section;
        if (section->positions && section->positions->components == 6) {
            return (section->positions->count * 12 + 31) & ~31;
        }
    }
    return 0;
}

struct VertexFormats {
    GXVtxAttrFmtList entries[GX_MAX_VTXDESCLIST_SZ];
    int count;

    void Add(GXAttr attr, GXCompCnt components, GXCompType type, u8 frac) {
        GXVtxAttrFmtList* entry = &entries[count];
        entry->attr = attr;
        entry->cnt = components;
        entry->type = type;
        entry->frac = frac;
        ++count;
    }
};

static inline void SetArray(GXAttr attr, GplAttribute* data) {
#ifdef AWL_HOST
    const u32 stride = data->components * GplComponentBytes(data->format);
    u32 bytes = data->count * stride;
    // Interleaved skinned normals begin halfway through the first vertex.
    if (attr == GX_VA_NRM && data->components == 6 && bytes) bytes -= stride / 2;
    AWLGDSetArray(attr, data->data, bytes, stride);
#else
    GDSetArray(attr, data->data, data->components * GplComponentBytes(data->format));
#endif
}

static inline void AddFormat(VertexFormats& list, GXAttr attr, GXCompCnt count, u8 format) {
    u8 frac = format & 15;
    GXCompType type = static_cast<GXCompType>(format >> 4);
    list.Add(attr, count, type, frac);
}

void SetupGplArrays(GplSection* section) {
    VertexFormats formats;
    formats.count = 0;
    GplAttribute* pos = section->positions;
    SetArray(GX_VA_POS, pos);
    AddFormat(formats, GX_VA_POS, GX_POS_XYZ, section->positions->format);
    if (section->colors) {
        if (section->colors->count == 1) {
            GXColor color;
            DecodeGplColor(section->colors->data, section->colors->format, &color.r, &color.g, &color.b, &color.a);
            GDSetChanMatColor(GX_COLOR0A0, color);
        } else {
#ifdef AWL_HOST
            const u32 stride = GplColorBytes(section->colors->format);
            AWLGDSetArray(GX_VA_CLR0, section->colors->data, section->colors->count * stride, stride);
#else
            GDSetArray(GX_VA_CLR0, section->colors->data, GplColorBytes(section->colors->format));
#endif
            formats.Add(GX_VA_CLR0, section->colors->components == 3 ? GX_CLR_RGB : GX_CLR_RGBA,
                        static_cast<GXCompType>(section->colors->format >> 4), 0);
        }
    }

    if (section->texCoords) {
        for (int i = 0; i < section->texCoordCount; ++i) {
            GplTexCoord* tex = &section->texCoords[i];
            SetArray(static_cast<GXAttr>(GX_VA_TEX0 + i), tex);
            AddFormat(formats, static_cast<GXAttr>(GX_VA_TEX0 + i), GX_TEX_ST, section->texCoords[i].format);
        }
    }

    GplAttribute* normals = section->normals;
    if (normals && section->colors) {
        if (normals->data) {
            u8 components = normals->components;
            if (components == 3 || components == 6) {
                SetArray(GX_VA_NRM, normals);
                AddFormat(formats, GX_VA_NRM, GX_NRM_XYZ, section->normals->format);
            } else if (components == 2) {
#ifdef AWL_HOST
                const u32 stride = 3 * GplComponentBytes(normals->format);
                AWLGDSetArray(GX_VA_NBT, normals->data, normals->count * stride, stride);
#else
                GDSetArray(GX_VA_NBT, section->normals->data, 3 * GplComponentBytes(normals->format));
#endif
                AddFormat(formats, GX_VA_NBT, GX_NRM_NBT3, section->normals->format);
            } else {
                OSReport("DOVARender: Invalid component count for normals %d\n", components);
            }
        } else {
            // This format indexes the shared table of unit normals.
#ifdef AWL_HOST
            AWLGDSetArray(GX_VA_NRM, gplNormals, sizeof(gplNormals), sizeof(Vec));
#else
            GDSetArray(GX_VA_NRM, const_cast<Vec*>(gplNormals),
                       normalComponents * GplComponentBytes(normalFormat));
#endif
            AddFormat(formats, GX_VA_NRM, GX_NRM_XYZ, normalFormat);
        }
    }

    GXVtxAttrFmtList* end = &formats.entries[formats.count];
    end->attr = GX_VA_NULL;
    end->cnt = GX_NRM_XYZ;
    end->type = GX_U8;
    end->frac = 0;
    GDSetVtxAttrFmtv(GX_VTXFMT0, formats.entries);
    GDSetCurrentMtx(0, GX_IDENTITY, GX_IDENTITY, GX_IDENTITY, GX_IDENTITY,
                    GX_IDENTITY, GX_IDENTITY, GX_IDENTITY, GX_IDENTITY);
}

void SetGplDescriptor(u32 descriptor) {
    GXVtxDescList entries[GX_MAX_VTXDESCLIST_SZ];
    DecodeGplDescriptor(entries, descriptor);
    GDSetVtxDescv(entries);
}

void SetupGplTev(MaterialState* material) {
    TevSetup setup(true);
    setup.AddMaterial(material);
    setup.Apply();
}

struct TextureMode {
    GXTexWrapMode wrapS, wrapT;
    GXTexFilter minFilter, magFilter;
    GXAnisotropy anisotropy;
    GXBool mipmap, biasClamp, edgeLod;
    f32 minLod, maxLod, lodBias;

    void Init(TextureEntry* entry);
    void Init(GXTexObj* obj);

    void Record(GXTexMapID map) {
        GDSetTexLookupMode(map, wrapS, wrapT, minFilter, magFilter, minLod, maxLod,
                           lodBias, biasClamp, edgeLod, anisotropy);
    }
};

static inline void RecordTexture(TextureEntry* entry, GXTexMapID map) {
    TextureMode mode;
    u32 tlut;
    GXTlutSize tlutSize;
    u32 even;
    GXTexCacheSize evenSize;
    u32 odd;
    GXTexCacheSize oddSize;
    GXBool split;

    mode.Init(entry);
    mode.Record(map);
    GDSetTexCoordScale2(static_cast<GXTexCoordID>(map), entry->image->width, 0, 0,
                        entry->image->height, 0, 0);
    if (entry->clut) {
        GetTlutCache(0, &tlut, &tlutSize);
        GDSetTexTlut(map, tlut, entry->clut->format);
#ifdef AWL_HOST
        AWLGDLoadTlut(entry->clut->data, entry->clut->format, entry->clut->entries);
#else
        GDLoadTlut(entry->clut->data, tlut, tlutSize);
#endif
    }
    GDSetTexImgAttr(map, entry->image->width, entry->image->height,
                    static_cast<GXTexFmt>(entry->image->format));
#ifdef AWL_HOST
    AWLGDSetTexture(map, entry->image->data, entry->image->width, entry->image->height,
                    entry->image->format, mode.mipmap);
#else
    GDSetTexImgPtr(map, entry->image->data);
#endif
    GetTextureCache(map, entry->image->format, mode.mipmap, &split, &even, &evenSize, &odd, &oddSize);
    GDSetTexCached(map, even, evenSize, odd, oddSize);
}

void GplResource::Bind(TexturePalette* palette) {
    BindTexture(0xFFFFFFFF, 0, palette);
}

void GplResource::Bind(u32 slot, TextureEntry* entry) {
    BindTexture(slot, entry, 0);
}

void GplResource::Bind(u32 slot, TexturePalette* palette) {
    BindTexture(slot, 0, palette);
}

void GplResource::BindTexture(u32 slot, TextureEntry* entry, TexturePalette* palette) {
    GplCommand* command;
    ModifierSequence* sequence = modifiers;
    SectionModifiers* section;
    GplModifier* item;
    GXTexMapID map;
    u32 i, j;
    bool hasTextures = false;
    bool assigned = false;
    TexturePalette* const source = palette;

    // A palette selects a separate entry per command. A single entry overrides the slot.
    for (i = 0; i < sequence->count; ++i) {
        section = &sequence->sections[i];
        for (j = 0; j < section->count; ++j) {
            item = &section->items[j];
            command = item->command;
            if (command->type != 1) {
                continue;
            }
            hasTextures = true;
            if (slot != 0xFFFFFFFF && slot != command->slot) {
                continue;
            }

            if (source) {
                entry = source->Entry(command->value & 0x1FFF);
            }
            map = static_cast<GXTexMapID>((command->value >> 13) & 7);
            BeginList();
            RecordTexture(entry, map);
            EndList(&item->list, 0);
            item->texture = entry;
            assigned = true;
        }
    }

    if (!hasTextures) {
        return;
    }
    if (!assigned) {
        OSReport("*** WARNING ***:%s(%d):%s\n", "StateConvert.cpp", 827,
                 "Failed to set texture in GEOSetTexture().");
    }
}

void GplResource::SetHook(u32 slot, MaterialHook* hook) {
    ModifierSequence* sequence;
    SectionModifiers* section;
    GplModifier* item;
    u32 i, j;
    GplCommand* command;

    sequence = modifiers;
    for (i = 0; i < sequence->count; ++i) {
        section = &sequence->sections[i];
        for (j = 0; j < section->count; ++j) {
            item = &section->items[j];
            command = item->command;
            if (command->type == 1 && command->slot == slot) {
                item->hook = hook;
            }
        }
    }
}

static void RecordPreloadedTexture(GXTexObj* obj, u32 even, u32 odd, GXTexMapID map);

void GplResource::BindPreloaded(u32 slot, GXTexObj* texture, u32 even, u32 odd) {
    ModifierSequence* sequence;
    SectionModifiers* section;
    GplModifier* item;
    u32 i, j;
    GplCommand* command;

    sequence = modifiers;
    for (i = 0; i < sequence->count; ++i) {
        section = &sequence->sections[i];
        for (j = 0; j < section->count; ++j) {
            item = &section->items[j];
            command = item->command;
            if (command->type == 1 && slot == command->slot) {
                GXTexMapID map = static_cast<GXTexMapID>((command->value >> 13) & 7);
                BeginList();
                RecordPreloadedTexture(texture, even, odd, map);
                EndList(&item->list, 0);
            }
        }
    }
}

static void RecordPreloadedTexture(GXTexObj* obj, u32 even, u32 odd, GXTexMapID map) {
    TextureMode mode;
    mode.Init(obj);
    mode.Record(map);
    GDSetTexCoordScale2(static_cast<GXTexCoordID>(map), GXGetTexObjWidth(obj), 0, 0,
                        GXGetTexObjHeight(obj), 0, 0);
    GDSetTexImgAttr(map, GXGetTexObjWidth(obj), GXGetTexObjHeight(obj), GXGetTexObjFmt(obj));
#ifdef AWL_HOST
    AWLGDSetTexture(map, GXGetTexObjData(obj), GXGetTexObjWidth(obj), GXGetTexObjHeight(obj),
                    GXGetTexObjFmt(obj), mode.mipmap);
#endif
    GDSetTexPreLoaded(map, even, odd);
}

void LoadOverrideTexture(TextureEntry* entry, GXTexMapID map, u32) {
    TextureMode mode;
    GXTexObj obj;
    mode.Init(entry);
    if (entry->clut) {
        GXTlutObj tlut;
        GXInitTexObjCI(&obj, entry->image->data, entry->image->width, entry->image->height,
                       static_cast<GXCITexFmt>(entry->image->format), mode.wrapS, mode.wrapT,
                       mode.mipmap, 0);
        GXInitTlutObj(&tlut, entry->clut->data, entry->clut->format, entry->clut->entries);
        GXLoadTlut(&tlut, 0);
    } else {
        GXInitTexObj(&obj, entry->image->data, entry->image->width, entry->image->height,
                     entry->image->format, mode.wrapS, mode.wrapT, mode.mipmap);
    }
    GXInitTexObjLOD(&obj, mode.minFilter, mode.magFilter, mode.minLod, mode.maxLod, mode.lodBias,
                    mode.biasClamp, mode.edgeLod, mode.anisotropy);
    GXLoadTexObj(&obj, map);
    SetTexCoordScale(static_cast<GXTexCoordID>(map), entry->image->width, entry->image->height);
}

void TextureMode::Init(TextureEntry* entry) {
    wrapS = entry->image->wrapS;
    wrapT = entry->image->wrapT;
    minFilter = entry->image->minFilter;
    magFilter = entry->image->magFilter;
    mipmap = entry->image->minLod == entry->image->maxLod ? GX_FALSE : GX_TRUE;
    minLod = entry->image->minLod;
    maxLod = entry->image->maxLod;
    lodBias = entry->image->lodBias;
    biasClamp = GX_FALSE;
    edgeLod = entry->image->edgeLod;
    anisotropy = GX_ANISO_1;
}

void TextureMode::Init(GXTexObj* obj) {
    wrapS = GXGetTexObjWrapS(obj);
    wrapT = GXGetTexObjWrapT(obj);
    minFilter = GXGetTexObjMinFilt(obj);
    magFilter = GXGetTexObjMagFilt(obj);
    mipmap = GXGetTexObjMipMap(obj);
    minLod = GXGetTexObjMinLOD(obj);
    maxLod = GXGetTexObjMaxLOD(obj);
    lodBias = GXGetTexObjLODBias(obj);
    biasClamp = GXGetTexObjBiasClamp(obj);
    edgeLod = GXGetTexObjEdgeLOD(obj);
    anisotropy = GXGetTexObjMaxAniso(obj);
}

static inline void AppendDescriptor(GXVtxDescList*& out, GXAttr attr, u32 bits) {
    GXAttrType type = static_cast<GXAttrType>(bits & 3);
    if (type != GX_NONE) {
        out->attr = attr;
        out->type = type;
        ++out;
    }
}

void DecodeGplDescriptor(GXVtxDescList* out, u32 bits) {
    // Matrix and NBT use the low and high pairs around the twelve attributes.
    AppendDescriptor(out, GX_VA_PNMTXIDX, bits);
    AppendDescriptor(out, GX_VA_NBT, bits >> 26);
    int shift, attr;
    for (attr = GX_VA_POS, shift = 2; attr <= GX_VA_TEX7; ++attr, shift += 2) {
        AppendDescriptor(out, static_cast<GXAttr>(attr), bits >> shift);
    }
    out->attr = GX_VA_NULL;
}

static inline u8 Expand5(u32 value) { return (value << 3) | (value >> 2); }
static inline u8 Expand6(u32 value) { return (value << 2) | (value >> 4); }
static inline u8 Expand4(u32 value) { return (value << 4) | value; }

void DecodeGplColor(const void* data, u8 format, u8* red, u8* green, u8* blue, u8* alpha) {
    const u16* half = static_cast<const u16*>(data);
    const u32* word = static_cast<const u32*>(data);
    switch (format >> 4) {
    case GX_RGB565:
        *red = Expand5((*half & 0xF800) >> 11);
        *green = Expand6((*half & 0x7E0) >> 5);
        *blue = Expand5(*half & 31);
        *alpha = 255;
        break;
    case GX_RGBA4:
        *red = Expand4((*half & 0xF000) >> 12);
        *green = Expand4((*half & 0xF00) >> 8);
        *blue = Expand4((*half & 0xF0) >> 4);
        *alpha = Expand4(*half & 15);
        break;
    case GX_RGBA8:
        *red = *word >> 24;
        *green = *word >> 16;
        *blue = *word >> 8;
        *alpha = *word;
        break;
    case GX_RGB8:
    case GX_RGBX8:
        *red = *word >> 24;
        *green = *word >> 16;
        *blue = *word >> 8;
        *alpha = 255;
        break;
    case GX_RGBA6:
        // The retail routine reads a halfword even for this 24-bit format.
        *red = Expand6((*half & 0xFC0000) >> 18);
        *green = Expand6((*half & 0x3F000) >> 12);
        *blue = Expand6((*half & 0xFC0) >> 6);
        *alpha = Expand6(*half & 63);
        break;
    }
}

u32 GplComponentBytes(u8 format) {
    switch (format >> 4) {
    case GX_U8:
    case GX_S8:
        return 1;
    case GX_U16:
    case GX_S16:
        return 2;
    case GX_F32:
        return 4;
    default:
        return 0;
    }
}

u32 GplColorBytes(u8 format) {
    switch (format >> 4) {
    case GX_RGB565:
    case GX_RGBA4:
        return 2;
    case GX_RGB8:
    case GX_RGBA6:
        return 3;
    case GX_RGBX8:
    case GX_RGBA8:
        return 4;
    default:
        return 0;
    }
}
