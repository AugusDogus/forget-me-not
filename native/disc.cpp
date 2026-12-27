#include "disc.h"
#include "paths.h"

#include "dolphin/arc.h"

extern "C" {
#include <libavutil/mem.h>
#include <libavutil/sha.h>
}
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <sys/mman.h>
#include <sys/stat.h>
#endif

#include <array>
#include <cerrno>
#include <cstdio>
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
constexpr std::size_t discSize = 1'459'978'240;
constexpr std::array<unsigned char, 20> discSha1 = {
    0x8d, 0x0f, 0x26, 0x06, 0x3d, 0x0e, 0xbf, 0x2e, 0xa3, 0xe7,
    0xa1, 0x8e, 0x86, 0xde, 0x01, 0xb8, 0xcc, 0x1e, 0x51, 0x91,
};

struct Unmap {
    void operator()(std::uint8_t* data) const {
#ifdef _WIN32
        UnmapViewOfFile(data);
#else
        munmap(data, discSize);
#endif
    }
};
using Mapping = std::unique_ptr<std::uint8_t, Unmap>;

void checkSize(std::uint64_t size) {
    if (size != discSize) {
        throw std::runtime_error("Expected a full " + std::to_string(discSize) +
                                 "-byte GameCube ISO, got " + std::to_string(size) + " bytes.");
    }
}

Mapping mapDisc(const std::filesystem::path& path) {
#ifdef _WIN32
    using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;
    HANDLE raw = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (raw == INVALID_HANDLE_VALUE)
        throw std::system_error(GetLastError(), std::system_category(), "Cannot open ISO " + utf8(path));
    Handle file(raw, CloseHandle);
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file.get(), &size))
        throw std::system_error(GetLastError(), std::system_category(), "Cannot size ISO " + utf8(path));
    checkSize(size.QuadPart);
    Handle mapping(CreateFileMappingW(file.get(), nullptr, PAGE_READONLY, 0, 0, nullptr), CloseHandle);
    void* data = mapping ? MapViewOfFile(mapping.get(), FILE_MAP_READ, 0, 0, discSize) : nullptr;
    if (!data)
        throw std::system_error(GetLastError(), std::system_category(), "Cannot map ISO " + utf8(path));
#else
    std::unique_ptr<FILE, int (*)(FILE*)> file(std::fopen(path.c_str(), "rb"), std::fclose);
    struct stat info {};
    if (!file || fstat(fileno(file.get()), &info) != 0) {
        throw std::runtime_error("Cannot open ISO " + path.string() + ". " + std::strerror(errno));
    }
    checkSize(info.st_size);
    void* data = mmap(nullptr, discSize, PROT_READ, MAP_PRIVATE, fileno(file.get()), 0);
    if (data == MAP_FAILED) {
        throw std::runtime_error("Cannot map ISO " + path.string() + ". " + std::strerror(errno));
    }
#endif
    return Mapping(static_cast<std::uint8_t*>(data));
}

// Both the DVD and ARC use the same file system table. Convert only this
// metadata to native byte order and validate all links before handing it to ARC.
class Directory {
public:
    static Directory disc(Bytes image) {
        if (std::memcmp(image.data(), "GYWEE9\0\0", 8) != 0 || be32(image, 0x1c) != 0xc2339f3d) {
            throw std::runtime_error("Expected a GYWEE9 revision 0 GameCube ISO (USA).");
        }
        const auto start = be32(image, 0x424);
        const auto size = be32(image, 0x428);
        if (start < 0x440) {
            throw std::runtime_error("Disc file table overlaps the GameCube header.");
        }
        return Directory(image, slice(image, start, size), std::size_t(start) + size);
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
        return Directory(data, slice(data, start, size), payload);
    }

    Bytes file(std::string_view name) {
        auto handle = arc();
        const auto index = ARCConvertPathToEntrynum(&handle, std::string(name).c_str());
        if (index < 0) {
            throw std::runtime_error("File not found on disc or in archive: " + std::string(name));
        }
        return entry(static_cast<u32>(index));
    }

    Bytes entry(u32 index) {
        auto handle = arc();
        ARCFileInfo file{};
        if (index >= entries.size() || !ARCFastOpen(&handle, static_cast<s32>(index), &file)) {
            throw std::runtime_error("File table entry " + std::to_string(index) +
                                     " is a directory or outside the table.");
        }
        return slice(data, file.startOffset, ARCGetLength(&file));
    }

private:
    Bytes data;
    std::vector<ARCEntry> entries;
    std::string names;

    Directory(Bytes source, Bytes table, std::size_t payload) : data(source) {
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
                if (pos < payload || pos > data.size() || size > data.size() - pos) {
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
    Mapping mapping;
    Bytes bytes;
    Directory root;

    explicit Image(const std::filesystem::path& path)
        : mapping(mapDisc(path)), bytes(mapping.get(), discSize), root(Directory::disc(bytes)) {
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
    std::array<unsigned char, 20> digest{};
    std::unique_ptr<AVSHA, decltype(&av_free)> hash(av_sha_alloc(), av_free);
    if (!hash || av_sha_init(hash.get(), 160) != 0)
        throw std::runtime_error("Could not initialize the disc SHA-1 check.");
    av_sha_update(hash.get(), image->bytes.data(), image->bytes.size());
    av_sha_final(hash.get(), digest.data());
    if (digest != discSha1) {
        throw std::runtime_error("Disc SHA-1 differs from GYWEE9 revision 0. Check your ISO dump.");
    }
}

Bytes Disc::file(std::string_view path) const {
    if (path.empty() || path.find('\0') != std::string_view::npos) {
        throw std::runtime_error("Expected a non-empty disc path without embedded nulls.");
    }
    auto end = path.find('!');
    auto data = image->root.file(path.substr(0, end));
    while (end != std::string_view::npos) {
        path.remove_prefix(end + 1);
        end = path.find('!');
        data = Directory::archive(data).file(path.substr(0, end));
    }
    return data;
}

Bytes Disc::entry(std::string_view archive, std::uint32_t index) const {
    return Directory::archive(file(archive)).entry(index);
}

ARCHandle Disc::filesystem() const {
    return image->root.arc();
}

Bytes Disc::bytes() const {
    return image->bytes;
}

} // namespace awl
