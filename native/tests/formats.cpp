#include "data/formats.h"
#include "data/layout.h"
#include "disc.h"
#include "game/MapResources.h"

#include <iostream>

namespace {
using awl::Disc;
using awl::data::Buffer;
using awl::data::convert;

void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

Buffer load(const Disc& disc, const char* path) {
    auto image = convert(disc.file(path), path);
    check(image.has_value(), "Retail resource had no converter");
    return std::move(*image);
}

void* member(Buffer& image, const char* name) {
    ARCHandle arc{};
    ARCFileInfo file{};
    check(ARCInitHandle(image.data(), &arc) &&
              ARCFastOpen(&arc, ARCConvertPathToEntrynum(&arc, name), &file),
          "Converted ARC member is missing");
    return ARCGetStartAddrInMem(&file);
}

void sprites(const Disc& disc) {
    Agc atlas;
    auto header = load(disc, "logo.agc");
    auto textures = load(disc, "logo.tpl");
    auto* logo = reinterpret_cast<TexturePalette*>(textures.data())->Unpack();
    atlas.Set(reinterpret_cast<AgcHeader*>(header.data()), logo);
    check(logo->Count() == 3 && atlas.RootAt(0)->groupCount == 3, "Wrong boot logo count");
    const auto* quad = atlas.QuadAt(0, 2, 0, 0);
    check(quad->texture == 2 && quad->left == -215 && quad->bottom == 72 &&
              logo->Entry(quad->texture)->image->width == 431,
          "Boot logo coordinates or texture changed");

    header = load(disc, "title.agc");
    textures = load(disc, "title.tpl");
    auto* palette = reinterpret_cast<TexturePalette*>(textures.data())->Unpack();
    atlas.Set(reinterpret_cast<AgcHeader*>(header.data()), palette);
    const auto* image = palette->Entry(0)->image;
    check(image->height == 325 && image->width == 512 && image->format == GX_TF_RGB5A3 &&
              std::memcmp(image->data, disc.file("title.tpl").data() + 160, 32) == 0,
          "Title texture header or tiled bytes changed");
    check(atlas.FrameAt(0, 0, 0)->x == -257 && atlas.QuadAt(0, 0, 0, 0)->u1 == 511.0f / 512 &&
              atlas.QuadAt(1, 0, 0, 0) == atlas.QuadAt(2, 1, 0, 0),
          "Title AGC lost the anchor, UVs or shared quad");
    check(palette->Unpack()->Entry(0)->image == image, "Second Unpack relocated an image twice");

    auto icons = load(disc, "card_icon.tpl");
    auto* card = reinterpret_cast<TexturePalette*>(icons.data())->Unpack();
    const auto* colors = card->Entry(0)->clut;
    check(colors == card->Entry(2)->clut && colors->entries == 256 &&
              std::memcmp(colors->data, disc.file("card_icon.tpl").data() + 64, 512) == 0,
          "Shared card icon color table changed");
    auto eyes = load(disc, "cat_1_f0_e.tpl");
    auto* eye = reinterpret_cast<TexturePalette*>(eyes.data())->Unpack();
    check(eye->Entry(4)->image == eye->Entry(5)->image, "Shared TPL image was duplicated");
}

void archives(const Disc& disc) {
    auto messages = load(disc, "Message.arc");
    const auto* words = static_cast<u32*>(member(messages, "string.mes"));
    check(words[0] == 0xcdc3b0b0 && words[1] == 340 && words[2 + 17] == 1680 &&
              words[2 + 18] == 1696, "Title message offsets changed");
    const auto* tokens = reinterpret_cast<const u8*>(words) + words[2 + 17];
    check(std::memcmp(tokens, disc.file("Message.arc!string.mes").data() + 1680, 16) == 0,
          "MES bytecode must retain its original byte order");

    auto packed = load(disc, "preload.arc.clz");
    Buffer decoded(ClzSize(packed.data()));
    check(decoded.size() == 722688 && DecodeClz(decoded.data(), packed.data()) == decoded.size(),
          "Preload CLZ did not decode");
    auto preload = convert(decoded, "preload.arc").value();
    auto* font = static_cast<TexturePalette*>(member(preload, "font.tpl"))->Unpack();
    check(font->Count() == 4 && font->Entry(0)->image->width == 1008 &&
              font->Entry(0)->image->height == 648, "Preload font atlas did not unpack");
    auto* water = static_cast<TexturePalette*>(member(preload, "mapwater-bump.tpl"))->Unpack();
    check(water->Count() && water->Entry(0)->image->data, "Later ARC offsets did not follow expanded TPLs");
    auto streams = load(disc, "sound/StreamHeader.arc");
    ARCHandle arc{};
    check(ARCInitHandle(streams.data(), &arc) && arc.entryNum == 7, "Missing stream headers");
    for (int i = 1; i < 7; ++i) {
        ARCFileInfo file{};
        check(ARCFastOpen(&arc, i, &file), "Missing indexed stream header");
        const auto* header = static_cast<const StreamHeader*>(ARCGetStartAddrInMem(&file));
        const auto raw = disc.entry("sound/StreamHeader.arc", i);
        check(header->count == (i == 6 ? 4 : 2) && header->blockSize == 16384, "Wrong IDSP block layout");
        for (int channel = 0; channel < header->count; ++channel) {
            const auto& track = header->tracks[channel];
            const auto at = 64 + channel * 96;
            check(track.rate == 48000 && track.samples == awl::be32(raw, at) &&
                      u16(track.coefficients[1][1]) == awl::be16(raw, at + 34) &&
                      track.pan == (i == 6 ? 64 : channel * 128), "Wrong DSP word order or channel pan");
        }
    }
}

void collision(const Disc& disc) {
    auto ground = load(disc, "jimen-move.col");
    auto* field = reinterpret_cast<CollisionFile*>(ground.data());
    field->Relocate();
    field->Relocate();
    CollisionRecord record{};
    const Vec point{172.5f, 12.5f, 112.5f};
    field->Select(&point, &record);
    Vec triangle[3];
    record.Triangle(0, triangle);
    check(record.type == 1 && record.scale == 1.0f / 64 && record.FaceCount() == 86 &&
              triangle[0].x == 11078.0f / 64 && triangle[1].y == 802.0f / 64 &&
              triangle[2].z == 6912.0f / 64, "Packed terrain geometry changed");

    // The first child has 49 float vertices. Its sibling needs native alignment.
    auto barn = load(disc, "doubutsugoya1.arc");
    ARCHandle archive{};
    ARCFileInfo file{};
    check(ARCInitHandle(barn.data(), &archive) && ARCFastOpen(&archive, 8, &file),
          "Missing barn collision data");
    auto* floor = static_cast<CollisionFile*>(ARCGetStartAddrInMem(&file));
    floor->Relocate();
    const Vec inside{2.0f, 0.0f, -13.0f};
    floor->Select(&inside, &record);
    check(record.type == 0 && record.FaceCount() == 70 &&
              static_cast<FloatNode*>(record.node)->min[2] == -22.0f,
          "Float collision quadtree selected the wrong room geometry");

    auto paths = load(disc, "trigger.spl");
    auto* list = MapEntryList::Relocate(paths.data());
    const auto* entry = list->At(55);
    check(list->Count() == 61 && entry->count == 2 && entry->Kind(1) == 3 &&
              entry->records[0]->count == 5 && entry->records[0]->points[0].x == 144.53125f,
          "Room trigger paths changed");
}

void malformed(const Disc& disc) {
    auto reject = [&](const char* path, std::size_t offset) {
        auto raw = disc.file(path);
        Buffer bad(raw.begin(), raw.end());
        bad.at(offset) = 0xff;
        try {
            convert(bad, path);
        } catch (const std::runtime_error&) {
            return;
        }
        throw std::runtime_error(std::string("Accepted corrupt resource ") + path);
    };
    reject("logo.agc", 8); // Root table outside the file.
    reject("title.agc", 224 + 4); // Invalid frame's quad table.
    reject("title.tpl", 36 + 8); // Texture data outside the file.
    reject("card_icon.tpl", 36 + 8); // Color data outside the file.
    reject("Message.arc", 32 + 12 + 4); // Invalid first member position.
    reject("Message.arc!string.mes", 8); // Invalid first string offset.
    const auto stream = awl::be32(disc.file("sound/StreamHeader.arc"), 32 + 12 + 4);
    reject("sound/StreamHeader.arc", stream + 6); // Channel count outside the entry.
    reject("sound/StreamHeader.arc", stream + 64 + 8); // Invalid DSP sample rate.
    reject("preload.arc.clz", 16); // Backreference before the first output byte.
    reject("jimen-move.col", 20); // First child outside the quadtree.
    reject("jimen-move.col", 228328 + 52 + 2); // Invalid vertex in a field triangle.
    reject("trigger.spl", 472 + 4); // Invalid first path in room entry 55.
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Pass the path to the GYWEE9 ISO");
    Disc disc(argv[1]);
    sprites(disc);
    archives(disc);
    collision(disc);
    malformed(disc);
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
