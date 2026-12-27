#include "disc.h"
#include "disc_image.h"
#include "dolphin/arc.h"

#include <cstring>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

// The SDK's ARC path comparison uses the MSL ASCII lowercase table.
extern "C" {
u8 __lower_map[256];
}

namespace awl {
namespace {
// Both the DVD and ARC use the same file system table. Convert only this
// metadata to native byte order and validate all links before handing it to ARC.
class Directory {
public:
    static Directory disc(const DiscImage& source) {
        const auto image = source.view(0, 0x440);
        if (std::memcmp(image.data(), "GYWEE9\0\0", 8) != 0 || be32(image, 0x1c) != 0xc2339f3d) {
            throw std::runtime_error("Expected a GYWEE9 revision 0 GameCube ISO (USA).");
        }
        const auto start = be32(image, 0x424);
        const auto size = be32(image, 0x428);
        if (start < 0x440) {
            throw std::runtime_error("Disc file table overlaps the GameCube header.");
        }
        if (size > 65536) throw std::runtime_error("Invalid disc file table size.");
        return Directory(source.size, source.view(start, size), std::size_t(start) + size);
    }

    static Directory archive(Bytes data) {
        if (data.size() < sizeof(ARCHeader) || be32(data, 0) != 0x55aa382d) {
            throw std::runtime_error("Expected an uncompressed GameCube ARC archive.");
        }
        const auto start = be32(data, 4);
        const auto size = be32(data, 8);
        const auto payload = be32(data, 12);
        if (start < sizeof(ARCHeader) || start > payload || size > payload - start ||
            payload > data.size()) {
            throw std::runtime_error("Invalid ARC file table or payload offset.");
        }
        return Directory(data.size(), slice(data, start, size), payload);
    }

    struct Extent { u32 offset, length; };

    Extent file(std::string_view name) {
        auto handle = arc();
        const auto index = ARCConvertPathToEntrynum(&handle, std::string(name).c_str());
        if (index < 0) {
            throw std::runtime_error("File not found on disc or in archive: " + std::string(name));
        }
        return entry(static_cast<u32>(index));
    }

    Extent entry(u32 index) {
        auto handle = arc();
        ARCFileInfo file{};
        if (index >= entries.size() || !ARCFastOpen(&handle, static_cast<s32>(index), &file)) {
            throw std::runtime_error("File table entry " + std::to_string(index) +
                                     " is a directory or outside the table.");
        }
        return {file.startOffset, ARCGetLength(&file)};
    }

private:
    std::vector<ARCEntry> entries;
    std::string names;

    Directory(std::size_t capacity, Bytes table, std::size_t payload) {
        // The largest table on GYWEE9 is the DVD's 47,158-byte root table.
        constexpr std::size_t stride = 12;
        if (table.size() < stride || table.size() > 65536 || be32(table, 0) != 0x01000000 ||
            be32(table, 4) != 0) {
            throw std::runtime_error("Invalid root directory or file table size.");
        }
        const auto count = be32(table, 8);
        if (count == 0 || count > table.size() / stride || table.back() != 0) {
            throw std::runtime_error("Invalid file count or unterminated file name table.");
        }
        const auto strings = table.subspan(count * stride);
        names.assign(strings.begin(), strings.end());
        entries.reserve(count);
        entries.push_back({0x01000000, 0, count});
        u32 parent = 0;
        for (u32 i = 1; i < count; ++i) {
            while (i == entries[parent].nextOrLength) {
                parent = entries[parent].parentOrPosition;
            }
            const auto offset = i * stride;
            const auto tag = be32(table, offset);
            const auto pos = be32(table, offset + 4);
            const auto size = be32(table, offset + 8);
            const auto name = tag & 0x00ffffff;
            if (name >= names.size() || names[name] == '\0') {
                throw std::runtime_error("Invalid name at file table entry " + std::to_string(i));
            }
            if ((tag >> 24) == 0) {
                if (pos < payload || pos > capacity || size > capacity - pos) {
                    throw std::runtime_error("File extends outside its container at entry " +
                                             std::to_string(i));
                }
            } else {
                if ((tag >> 24) != 1 || pos != parent || size <= i ||
                    size > entries[parent].nextOrLength) {
                    throw std::runtime_error("Invalid directory links at entry " + std::to_string(i));
                }
                parent = i;
            }
            entries.push_back({tag, pos, size});
        }
    }

public:
    ARCHandle arc() {
        ARCHandle handle{};
        handle.FSTStart = entries.data();
        handle.entryNum = static_cast<u32>(entries.size());
        handle.FSTStringStart = names.data();
        return handle;
    }
};
} // namespace

struct Disc::Image {
    DiscImage source;
    Directory root;

    explicit Image(const std::filesystem::path& path)
        : source(path), root(Directory::disc(source)) {
        static std::once_flag lowerMap;
        std::call_once(lowerMap, [] {
            for (unsigned c = 0; c < 256; ++c) {
                __lower_map[c] = static_cast<u8>(c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c);
            }
        });
    }
};

Disc::Disc(const std::filesystem::path& path) : image(std::make_unique<Image>(path)) {}
Disc::~Disc() = default;

void Disc::verify() const {
    image->source.verify();
}

Bytes Disc::file(std::string_view path) const {
    if (path.empty() || path.find('\0') != std::string_view::npos) {
        throw std::runtime_error("Expected a non-empty disc path without embedded nulls.");
    }
    auto end = path.find('!');
    auto extent = image->root.file(path.substr(0, end));
    auto data = image->source.view(extent.offset, extent.length);
    while (end != std::string_view::npos) {
        path.remove_prefix(end + 1);
        end = path.find('!');
        extent = Directory::archive(data).file(path.substr(0, end));
        data = slice(data, extent.offset, extent.length);
    }
    return data;
}

Bytes Disc::entry(std::string_view archive, std::uint32_t index) const {
    const auto data = file(archive);
    const auto extent = Directory::archive(data).entry(index);
    return slice(data, extent.offset, extent.length);
}

ARCHandle Disc::filesystem() const {
    return image->root.arc();
}

Bytes Disc::bytes(std::size_t offset, std::size_t length) const {
    return image->source.view(offset, length);
}

} // namespace awl
