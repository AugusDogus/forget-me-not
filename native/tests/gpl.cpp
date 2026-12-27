#include "data/formats.h"
#include "disc.h"
#include "dolphin/gx/GXEnum.h"
#include "game/Gpl.h"
#include "game/GplModifier.h"
#include "game/ResidentSlot.h"
#include "sdk/aram.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"

#include <cstring>
#include <iostream>
#include <iterator>
#include <stdexcept>

void InitializeGame();
extern "C" {
void LoadChapterCharacterModel(s32);
void CreateCharacterModel(ResidentResources*, s32, void*);
void ReleaseCharacterModel(ResidentResources*);
void ReleaseChapterCharacterModel(s32);
}

namespace {
using awl::Bytes;
using awl::be32;
using awl::data::Buffer;
using awl::data::convertGpl;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

GeoPalette* unpack(Buffer& image) {
    auto* data = reinterpret_cast<GeoPalette*>(image.data());
    check(data->version == 0x005bbc61, "GPL was relocated before reaching its final address");
    auto* palette = LoadGeoPalette(data);
    check(palette == data && data->version == 0xffffffff && LoadGeoPalette(data) == data,
          "Original GPL loader must relocate the image only once");
    return palette;
}

void skinned(Bytes data) {
    auto image = convertGpl(data);
    auto* palette = unpack(image);
    auto* section = palette->entries[0].section;
    void* vertices{};
    u32 bytes{};
    GplSkinBuffer(palette, &vertices, &bytes);
    check(palette->count == 1 && !palette->aux && vertices == section->positions->data &&
              section->positions->count == 1831 && bytes == 21984 &&
              static_cast<u8*>(vertices) + 6 == section->normals->data,
          "Skinned normals lost their position array alias or padded size");
    const auto raw = data.subspan(be32(data, be32(data, 16)));
    const auto pos = be32(raw, be32(raw, 0));
    for (std::size_t i = 0; i < section->positions->count * 6u; ++i) {
        check(static_cast<s16*>(vertices)[i] == awl::bes16(raw, pos + 2 * i),
              "Interleaved positions or normals have incorrect byte order");
    }
    check(section->texCoordCount == 1 &&
              std::strcmp(section->texCoords[0].texturePath, "Boy_0.tpl") == 0,
          "Section-relative texture name did not relocate");

    const auto commands = be32(raw, be32(raw, 16) + 4);
    auto* display = section->display;
    check(display->count == 6 && display->data == display->commands[2].data,
          "Display command table or stream base changed");
    for (u16 i = 0; i < display->count; ++i) {
        const auto command = display->commands[i];
        const auto at = commands + 16 * i;
        check(command.type == raw[at] && command.slot == raw[at + 1] &&
                  command.value == be32(raw, at + 4) && command.length == be32(raw, at + 12),
              "Display command metadata did not convert to host byte order");
        if (command.length) {
            check((static_cast<u8*>(command.data) - image.data()) % 32 == 0 &&
                      std::memcmp(command.data, raw.data() + be32(raw, at + 8), command.length) == 0,
                  "GX display list changed alignment or byte order");
        } else {
            check(!command.data, "A state-only command became a draw");
        }
    }
}

void scenery(const awl::Disc& disc) {
    const auto map = disc.file("mapobj.gpl");
    auto image = convertGpl(map);
    auto* palette = unpack(image);
    auto* first = palette->entries[0].section;
    check(palette->count == 285 && std::strcmp(palette->entries[284].name, "gyosho-boy-goza") == 0 &&
              first->normals->count == 243 && !first->normals->data &&
              static_cast<u16*>(first->colors->data)[1] == 0x18e3,
          "Map section names, shared normals or indexed RGB565 colors changed");
    GplResource resource{};
    resource.palette = palette;
    check(!resource.HasSkin(), "Static geometry acquired a skinned buffer");
    for (u32 i = 0; i < palette->count; ++i) {
        const auto* bounds = resource.Aux(i);
        for (std::size_t j = 0; j < sizeof(GplAux); j += 4) {
            float value;
            std::memcpy(&value, bounds->data + j, sizeof(value));
            check(value == awl::bef32(map, be32(map, 8) + i * sizeof(GplAux) + j),
                  "Map bounding volume was not converted to host floats");
        }
    }

    image = convertGpl(disc.file("jimen-L-2-0-3.gpl"));
    palette = unpack(image);
    const auto* grid = reinterpret_cast<u8*>(palette->aux) + sizeof(GplAux);
    check(palette->auxSize == 28 && grid[0] == 2 && grid[1] == 0 && grid[2] == 3,
          "Terrain grid bytes were swapped with the bounds");
    image = convertGpl(disc.file("jimen-L-0-0-0.gpl"));
    check(unpack(image)->entries[0].section->display->count == 0, "Empty terrain gained a draw");

    const auto dome = disc.file("mapdome.gpl");
    image = convertGpl(dome);
    const auto* sky = unpack(image)->entries[0].section;
    check(!sky->normals && static_cast<float*>(sky->positions->data)[2] == 465.0f &&
              *static_cast<u32*>(sky->colors->data) == 0xffffff00,
          "Float vertices or packed constant RGB8 color changed");

    // The game's constant RGBA6 decoder reads the first two of three bytes.
    Buffer rgba6(dome.begin(), dome.end());
    const auto section = be32(dome, be32(dome, 16));
    const auto colors = section + be32(dome, section + 4);
    const auto data = section + be32(dome, colors);
    rgba6[colors + 6] = GX_RGBA6 << 4;
    rgba6[data] = 0x12;
    rgba6[data + 1] = 0x34;
    rgba6[data + 2] = 0x56;
    image = convertGpl(rgba6);
    const auto* color = unpack(image)->entries[0].section->colors;
    check(*static_cast<u16*>(color->data) == 0x1234 && static_cast<u8*>(color->data)[2] == 0x56,
          "Constant RGBA6 color lost its halfword or third byte");
}

void openingTextures(const awl::Disc& disc) {
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();

    // Retail tries every face slot, even on the three Koro models with only a base texture.
    // Dar has eyes and mouth but also warns when the loader tries the absent slot 2.
    for (s32 id : {32, 33, 34, 37}) {
        LoadChapterCharacterModel(id);
        ResidentResources assets{};
        CreateCharacterModel(&assets, id, nullptr);
        const auto* modifiers = assets.model->geometry->modifiers;
        check(modifiers->count == 1, "Unexpected opening model section count");
        const auto& section = modifiers->sections[0];
        const struct {
            u8 slot;
            TexturePalette* palette;
        } expected[] = {{0, assets.eyes}, {1, assets.mouth}, {255, assets.base}};
        std::size_t next = id == 37 ? 0 : 2;
        for (u32 i = 0; i < section.count; ++i) {
            const auto& item = section.items[i];
            if (item.command->type != 1) continue;
            check(next < std::size(expected) && item.command->slot == expected[next].slot,
                  "Opening model texture slots changed");
            const auto* palette = expected[next++].palette;
            check(palette && palette->count && item.texture && item.texture == palette->entries &&
                      item.list.words && item.list.length,
                  "Opening model lost its texture binding or texture display list");
        }
        check(next == std::size(expected), "Opening model lost a texture slot");
        const auto before = awl::gx::stats();
        assets.model->Render();
        const auto after = awl::gx::stats();
        check(after.displayLists > before.displayLists && after.unsupported == before.unsupported,
              "Opening model failed to submit its display lists");
        ReleaseCharacterModel(&assets);
        ReleaseChapterCharacterModel(id);
    }
}

void malformed(Bytes raw) {
    auto rejects = [](Bytes data) {
        try {
            convertGpl(data);
        } catch (const std::runtime_error&) {
            return;
        }
        throw std::runtime_error("Malformed GPL input reached the game loader");
    };
    rejects(raw.first(19));
    rejects(raw.first(raw.size() - 1));
    const auto section = be32(raw, be32(raw, 16));
    const auto display = section + be32(raw, section + 16);
    const auto commands = section + be32(raw, display + 4);
    const auto normals = section + be32(raw, section + 12);
    for (const auto position : {normals, commands + 2 * 16 + 8, commands + 2 * 16 + 12}) {
        Buffer data(raw.begin(), raw.end());
        data[position] = 0xff;
        rejects(data);
    }
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    const auto boy = disc.file("boy_0.arc!boy_0.gpl");
    skinned(boy);
    scenery(disc);
    malformed(boy);
    openingTextures(disc);
} catch (const std::exception& error) {
    std::cerr << "GPL test failed. " << error.what() << '\n';
    return 1;
}
