#include "disc_image.h"
#include "paths.h"

#ifdef AWL_NOD
#include <nod.h>
#endif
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

#include <algorithm>
#include <array>
#include <bitset>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace awl {
namespace {
constexpr auto discSize = DiscImage::size;
constexpr std::array<unsigned char, 20> discSha1 = {
    0x8d, 0x0f, 0x26, 0x06, 0x3d, 0x0e, 0xbf, 0x2e, 0xa3, 0xe7,
    0xa1, 0x8e, 0x86, 0xde, 0x01, 0xb8, 0xcc, 0x1e, 0x51, 0x91,
};

void checkSize(std::uint64_t size) {
    if (size != discSize) {
        throw std::runtime_error("Expected a full " + std::to_string(discSize) +
                                 "-byte GameCube ISO, got " + std::to_string(size) + " bytes.");
    }
}

std::uint8_t* mapDisc(const std::filesystem::path& path) {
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
    return static_cast<std::uint8_t*>(data);
}

#ifdef AWL_NOD
[[noreturn]] void packedError(const std::string& operation) {
    const char* message = nod_error_message();
    throw std::runtime_error(operation + ". " + (message ? message : "Check the disc image."));
}
#endif
} // namespace

void DiscImage::Unmap::operator()(std::uint8_t* data) const {
#ifdef _WIN32
    UnmapViewOfFile(data);
#else
    munmap(data, size);
#endif
}

struct DiscImage::Packed {
#ifdef AWL_NOD
    // Reserve addresses for the disc, but populate only blocks the game reads.
    // Verification uses a separate bounded buffer, so it never fills this cache.
    static constexpr std::size_t blockSize = 128 * 1024;
    std::unique_ptr<NodHandle, decltype(&nod_free)> handle{nullptr, nod_free};
    std::bitset<(size + blockSize - 1) / blockSize> loaded;
    std::uint8_t* data{};

    explicit Packed(const std::filesystem::path& path) {
        NodDiscOptions options{};
        options.preloader_threads = 2;
        NodHandle* disc{};
        if (nod_disc_open(utf8(path).c_str(), &options, &disc) != NOD_RESULT_OK)
            packedError("Cannot open packed disc " + utf8(path));
        handle.reset(disc);
        checkSize(nod_disc_size(disc));
#ifdef _WIN32
        data = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, size, MEM_RESERVE, PAGE_READWRITE));
        if (!data) throw std::bad_alloc();
#else
        void* memory = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (memory == MAP_FAILED) throw std::bad_alloc();
        data = static_cast<std::uint8_t*>(memory);
#endif
    }

    ~Packed() {
#ifdef _WIN32
        VirtualFree(data, 0, MEM_RELEASE);
#else
        munmap(data, size);
#endif
    }

    void read(std::size_t offset, std::span<std::uint8_t> destination) {
        if (nod_seek(handle.get(), offset, SEEK_SET) != std::int64_t(offset))
            packedError("Cannot seek to disc offset " + std::to_string(offset));
        while (!destination.empty()) {
            const auto got = nod_read(handle.get(), destination.data(), destination.size());
            if (got <= 0) packedError("Cannot read packed disc at offset " + std::to_string(offset));
            destination = destination.subspan(got);
            offset += got;
        }
    }

    Bytes view(std::size_t offset, std::size_t length) {
        auto range = slice({data, size}, offset, length);
        if (range.empty()) return range;
        for (auto index = offset / blockSize; index * blockSize < offset + length; ++index) {
            if (loaded.test(index)) continue;
            const auto start = index * blockSize;
            const auto count = std::min(blockSize, size - start);
#ifdef _WIN32
            if (!VirtualAlloc(data + start, count, MEM_COMMIT, PAGE_READWRITE)) throw std::bad_alloc();
#endif
            read(start, {data + start, count});
            loaded.set(index);
        }
        return range;
    }

    void update(AVSHA* hash) {
        std::vector<std::uint8_t> buffer(1024 * 1024);
        for (std::size_t offset = 0; offset < size; offset += buffer.size()) {
            const auto count = std::min(buffer.size(), size - offset);
            read(offset, {buffer.data(), count});
            av_sha_update(hash, buffer.data(), count);
        }
    }
#endif
};

DiscImage::DiscImage(const std::filesystem::path& path) {
    auto extension = utf8(path.extension());
    for (auto& c : extension) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (extension == ".rvz" || extension == ".wia" || extension == ".gcz" || extension == ".ciso") {
#ifdef AWL_NOD
        packed = std::make_unique<Packed>(path);
#else
        throw std::runtime_error("Use an uncompressed ISO or rebuild with -DAWL_NOD=ON for packed discs.");
#endif
    } else {
        iso.reset(mapDisc(path));
    }
}

DiscImage::~DiscImage() = default;

Bytes DiscImage::view(std::size_t offset, std::size_t length) const {
#ifdef AWL_NOD
    if (packed) return packed->view(offset, length);
#endif
    return slice({iso.get(), size}, offset, length);
}

void DiscImage::verify() const {
    std::array<unsigned char, 20> digest{};
    std::unique_ptr<AVSHA, decltype(&av_free)> hash(av_sha_alloc(), av_free);
    if (!hash || av_sha_init(hash.get(), 160) != 0)
        throw std::runtime_error("Could not initialize the disc SHA-1 check.");
    if (iso) av_sha_update(hash.get(), iso.get(), size);
#ifdef AWL_NOD
    else packed->update(hash.get());
#endif
    av_sha_final(hash.get(), digest.data());
    if (digest != discSha1)
        throw std::runtime_error("Disc SHA-1 differs from GYWEE9 revision 0. Use a full, unscrubbed US disc image.");
}

} // namespace awl
