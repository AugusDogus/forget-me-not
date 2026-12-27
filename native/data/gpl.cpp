#include "data/formats.h"
#include "data/layout.h"

#include <limits>

namespace awl::data {
namespace {

std::size_t at(const void* offset) {
    return reinterpret_cast<std::uintptr_t>(offset);
}

template<class T>
T* offset(std::size_t position) {
    return reinterpret_cast<T*>(position);
}

void checkName(Bytes data, std::size_t position) {
    if (position >= data.size() || !std::memchr(data.data() + position, 0, data.size() - position)) {
        throw std::runtime_error("Unterminated GPL name at " + std::to_string(position));
    }
}

// Each section owns its nested offsets. Keep the console payload together so
// skinned normals can still point six bytes into the position array and the
// display lists retain their original alignment and big-endian GX bytecode.
struct Payload {
    Bytes source;
    std::span<u8> bytes;
    std::size_t delta;

    template<class T>
    void relocate(T*& pointer, std::size_t length) const {
        slice(source, at(pointer), length);
        pointer = offset<T>(delta + at(pointer));
    }

    void array(GplAttribute& attr, std::size_t count, unsigned width) const {
        const auto pos = at(attr.data);
        if (!pos || pos % width) throw std::runtime_error("Missing or misaligned GPL array");
        relocate(attr.data, count * width);
        if (width == 1) return;
        for (std::size_t i = pos; i < pos + count * width; i += width) {
            if (width == 2) write(bytes, i, be16(source, i));
            else write(bytes, i, be32(source, i));
        }
    }

    void vectors(GplAttribute& attr) const {
        constexpr unsigned widths[] = {1, 1, 2, 2, 4};
        const auto type = attr.format >> 4;
        if (type > GX_F32) throw std::runtime_error("Invalid GPL vertex format");
        array(attr, std::size_t(attr.count) * attr.components, widths[type]);
    }

    void colors(GplAttribute& attr) const {
        switch (attr.format >> 4) {
        case GX_RGB565:
        case GX_RGBA4: return array(attr, attr.count, 2);
        case GX_RGB8:
        case GX_RGBX8:
        case GX_RGBA8:
            // DecodeGplColor reads a packed word for a constant color. GX
            // reads each channel independently for an indexed color array.
            if (attr.count == 1) return array(attr, 1, 4);
            return array(attr, attr.count * ((attr.format >> 4) == GX_RGB8 ? 3 : 4), 1);
        case GX_RGBA6:
            // The retail constant-color decoder reads only a halfword.
            if (attr.count == 1) {
                slice(source, at(attr.data), 3);
                return array(attr, 1, 2);
            }
            return array(attr, attr.count * 3, 1);
        default: throw std::runtime_error("Invalid GPL color format");
        }
    }
};

struct Section {
    GplSection header;
    GplAttribute positions, colors, normals;
    GplDisplay display;
};

GplSection* convertSection(Buffer& image, Bytes source, std::size_t original) {
    Section out{};
    auto& header = out.header;
    auto& display = out.display;
    header = record<GplSection>(source);
    if (!header.positions || !header.display || header.texCoordCount > 8 ||
        bool(header.texCoords) != bool(header.texCoordCount)) {
        throw std::runtime_error("Invalid GPL section at " + std::to_string(original));
    }
    display = record<GplDisplay>(source, at(header.display));
    if (display.count && !display.commands) throw std::runtime_error("Missing GPL display commands");
    const auto commands = slice(source, at(display.commands), display.count * Layout<GplCommand>::size);
    const auto coords = slice(source, at(header.texCoords), header.texCoordCount * Layout<GplTexCoord>::size);
    constexpr auto mask = alignof(Section) - 1;
    const auto base = (image.size() + mask) & ~mask;
    const auto list = sizeof(Section) + header.texCoordCount * sizeof(GplTexCoord);
    const auto end = base + list + display.count * sizeof(GplCommand);
    const auto start = end + ((original - end) & 31); // Preserve the section's cache-line offset.
    image.resize(start);
    image.insert(image.end(), source.begin(), source.end());
    const Payload payload{source, std::span(image).subspan(start), start - base};

    out.positions = record<GplAttribute>(source, at(header.positions));
    const auto positions = at(out.positions.data);
    const bool skinned = out.positions.components == 6;
    if (skinned) {
        if (!header.normals || (out.positions.format >> 4) != GX_S16) {
            throw std::runtime_error("Invalid GPL skinned position format");
        }
        // CopyVertices transfers the whole cache line containing the last vertex.
        slice(source, positions, (out.positions.count * 12 + 31) & ~31);
    } else if (out.positions.components != 3) {
        throw std::runtime_error("Invalid GPL position component count");
    }
    payload.vectors(out.positions);
    header.positions = offset<GplAttribute>(offsetof(Section, positions));
    if (header.colors) {
        out.colors = record<GplAttribute>(source, at(header.colors));
        payload.colors(out.colors);
        header.colors = offset<GplAttribute>(offsetof(Section, colors));
    }
    if (header.normals) {
        auto& normals = out.normals;
        normals = record<GplAttribute>(source, at(header.normals));
        if (skinned) {
            if (at(normals.data) != positions + 6 || normals.components != 6 ||
                normals.count != out.positions.count || normals.format != out.positions.format) {
                throw std::runtime_error("Invalid interleaved GPL position and normal array");
            }
            normals.data = offset<void>(at(out.positions.data) + 6);
        } else if (normals.data) {
            if (normals.components != 3) throw std::runtime_error("Invalid GPL normal component count");
            payload.vectors(normals);
        }
        header.normals = offset<GplAttribute>(offsetof(Section, normals));
    }
    for (std::size_t i = 0; i < header.texCoordCount; ++i) {
        auto tex = record<GplTexCoord>(coords, i * Layout<GplTexCoord>::size);
        if (tex.components != 2) throw std::runtime_error("Invalid GPL texture coordinate component count");
        payload.vectors(tex);
        if (tex.texturePath) {
            checkName(source, at(tex.texturePath));
            payload.relocate(tex.texturePath, 1);
        }
        write(image, base + sizeof(Section) + i * sizeof(GplTexCoord), tex);
    }
    if (header.texCoords) header.texCoords = offset<GplTexCoord>(sizeof(Section));

    for (std::size_t i = 0; i < display.count; ++i) {
        auto command = record<GplCommand>(commands, i * Layout<GplCommand>::size);
        if (bool(command.data) != bool(command.length) ||
            (command.data && ((original + at(command.data)) % 32 || command.length % 32))) {
            throw std::runtime_error("Invalid GPL display list at " + std::to_string(original + at(command.data)));
        }
        if (command.data) payload.relocate(command.data, command.length);
        write(image, base + list + i * sizeof(GplCommand), command);
    }
    if (display.data) payload.relocate(display.data, 0);
    display.commands = offset<GplCommand>(list);
    header.display = offset<GplDisplay>(offsetof(Section, display));
    write(image, base, out);
    return offset<GplSection>(base);
}

} // namespace

Buffer convertGpl(Bytes data) {
    auto header = record<GeoPalette>(data);
    if (header.version != 0x005bbc61 || !header.count || header.count > std::numeric_limits<u16>::max()) {
        throw std::runtime_error("Invalid GPL version or section count");
    }
    const auto entries = at(header.entries);
    const auto table = slice(data, entries, header.count * Layout<GplEntry>::size);
    const auto names = at(record<GplEntry>(table).name);
    if (entries < Layout<GeoPalette>::size || names >= data.size() || names % 4 ||
        bool(header.auxSize) != bool(header.aux)) {
        throw std::runtime_error("Invalid GPL table offsets");
    }
    const auto tail = data.subspan(names);
    header.entries = offset<GplEntry>(sizeof(GeoPalette));
    Buffer image(sizeof(GeoPalette) + header.count * sizeof(GplEntry));
    const auto strings = image.size();
    image.insert(image.end(), tail.begin(), tail.end());

    if (header.auxSize) {
        // Each model has two Vec bounds. Terrain adds byte-sized grid indices.
        const auto bounds = header.count * sizeof(GplAux);
        if (at(header.aux) < names || at(header.aux) % 4 ||
            (header.auxSize != bounds && !(header.count == 1 && header.auxSize == bounds + 4))) {
            throw std::runtime_error("Invalid GPL auxiliary bounds");
        }
        const auto source = slice(data, at(header.aux), header.auxSize);
        const auto dest = strings + at(header.aux) - names;
        for (std::size_t i = 0; i < bounds; i += 4) write(image, dest + i, be32(source, i));
        header.aux = offset<GplAux>(dest);
    }
    write(image, 0, header);
    for (std::size_t i = 0; i < header.count; ++i) {
        auto entry = record<GplEntry>(table, i * Layout<GplEntry>::size);
        const auto from = at(entry.section);
        const auto to = i + 1 < header.count
                            ? at(record<GplEntry>(table, (i + 1) * Layout<GplEntry>::size).section)
                            : names;
        if (from < entries + table.size() || from >= to || to > names || at(entry.name) < names) {
            throw std::runtime_error("Invalid GPL section offsets at index " + std::to_string(i));
        }
        checkName(tail, at(entry.name) - names);
        entry.name = offset<char>(strings + at(entry.name) - names);
        entry.section = convertSection(image, slice(data, from, to - from), from);
        write(image, sizeof(GeoPalette) + i * sizeof(GplEntry), entry);
    }
    return image;
}

} // namespace awl::data
