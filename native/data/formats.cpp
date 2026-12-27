#include "data/formats.h"
#include "data/layout.h"

#include <algorithm>
#include <limits>

namespace awl::data {
namespace {

std::optional<Buffer> convertResource(Bytes data, std::string_view path, unsigned depth);

// A message bank contains relative offsets, followed by a bytecode stream.
// Message::Step consumes that stream a byte at a time.
Buffer messages(Bytes data) {
    const auto count = be32(data, 4);
    const auto table = slice(data, 8, std::size_t(count) * 4);
    if (!count || data.back() != 0) throw std::runtime_error("Incomplete MES message bank");
    Buffer image(data.begin(), data.end());
    write(image, 0, be32(data, 0));
    write(image, 4, count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto offset = be32(table, i * 4);
        if (offset < table.size() + 8 || offset >= data.size()) {
            throw std::runtime_error("Invalid MES message offset at index " + std::to_string(i));
        }
        write(image, 8 + i * 4, offset);
    }
    return image;
}

// The recovered DecodeClz expects native words and trusted byte tokens. Check
// every match against the output prefix before letting it copy overlapping runs.
Buffer compressed(Bytes data) {
    const auto header = record<ClzHeader>(data);
    const auto size = be32(data, sizeof(ClzHeader));
    if (header.stride || !size || size != header.size) {
        throw std::runtime_error("Expected a single CLZ block matching the decompressed size");
    }
    std::size_t cursor = sizeof(ClzHeader) + sizeof(u32);
    u32 produced = 0;
    while (produced < size) {
        unsigned flags = byte(data, cursor++);
        for (int i = 0; i < 8 && produced < size; ++i, flags >>= 1) {
            if (!(flags & 1)) {
                byte(data, cursor++);
                ++produced;
                continue;
            }
            const auto match = slice(data, cursor, 2);
            cursor += 2;
            const unsigned distance = 4096 - (match[0] | ((match[1] & 0xf0) << 4));
            const unsigned length = (match[1] & 15) + 3;
            if (distance > produced || length > size - produced) {
                throw std::runtime_error("Invalid CLZ match at byte " + std::to_string(cursor - 2));
            }
            produced += length;
        }
    }
    Buffer image(data.begin(), data.end());
    write(image, 0, header);
    write(image, sizeof(ClzHeader), size);
    return image;
}

Buffer streamHeader(Bytes data) {
    static_assert(sizeof(StreamHeader) == Layout<StreamHeader>::size);
    static_assert(sizeof(StreamInfo) == Layout<DspHeader>::size);
    const auto header = record<StreamHeader>(data);
    if ((header.count != 2 && header.count != 4) || header.blockSize != 0x4000 ||
        data.size() != sizeof(header) + header.count * sizeof(StreamInfo))
        throw std::runtime_error("Invalid IDSP channel count, block size or header length");
    Buffer image(data.size());
    write(image, 0, header);
    for (int i = 0; i < header.count; ++i) {
        const auto at = sizeof(header) + i * sizeof(StreamInfo);
        const auto track = record<DspHeader>(data, at);
        if (!track.samples || track.rate != 48000 || track.format || track.loop ||
            track.pan > 128 || track.nibbles != track.samples + 2 * ((u64(track.samples) + 13) / 14))
            throw std::runtime_error("Invalid IDSP channel " + std::to_string(i));
        write(image, at, track);
    }
    return image;
}

// The FST stores offsets, not pointers. Rebuild payloads in entry order so
// ARCInitHandle and ArchiveManager::Contains can still use the native image.
Buffer archive(Bytes data, unsigned depth, bool streamHeaders) {
    static_assert(Layout<ARCHeader>::size == sizeof(ARCHeader));
    static_assert(Layout<ARCEntry>::size == sizeof(ARCEntry));
    const auto header = record<ARCHeader>(data);
    if (depth >= 8 || header.fstStart < int(sizeof(ARCHeader)) || header.fstStart % 4 ||
        header.fileStart < header.fstStart || std::size_t(header.fileStart) > data.size() ||
        header.fstSize > u32(header.fileStart - header.fstStart)) {
        throw std::runtime_error("Invalid ARC directory or nesting depth");
    }
    const auto table = slice(data, header.fstStart, header.fstSize);
    const auto root = record<ARCEntry>(table);
    const auto count = root.nextOrLength;
    if (!count || count > table.size() / sizeof(ARCEntry) || table.back() ||
        root.typeAndName != 0x01000000 || root.parentOrPosition) {
        throw std::runtime_error("Invalid ARC root or file name table");
    }
    const auto names = table.subspan(count * sizeof(ARCEntry));
    Buffer image(data.begin(), data.begin() + header.fileStart);
    write(image, 0, header);
    write(image, header.fstStart, root);
    std::vector<ARCEntry> directories{root};
    std::size_t end = header.fileStart;
    for (u32 i = 1; i < count; ++i) {
        while (directories.back().nextOrLength == i) directories.pop_back();
        const auto at = i * sizeof(ARCEntry);
        auto entry = record<ARCEntry>(table, at);
        const auto name = entry.typeAndName & 0xffffff;
        if (name >= names.size() || !names[name]) {
            throw std::runtime_error("Invalid ARC name at index " + std::to_string(i));
        }
        const auto type = entry.typeAndName >> 24;
        if (type == 1) {
            if (entry.parentOrPosition != directories.back().parentOrPosition ||
                entry.nextOrLength <= i || entry.nextOrLength > directories.back().nextOrLength) {
                throw std::runtime_error("Invalid ARC directory links at index " + std::to_string(i));
            }
            directories.push_back({0, i, entry.nextOrLength});
        } else {
            if (type || entry.parentOrPosition < end) {
                throw std::runtime_error("Invalid ARC file range at index " + std::to_string(i));
            }
            auto payload = slice(data, entry.parentOrPosition, entry.nextOrLength);
            end = std::size_t(entry.parentOrPosition) + entry.nextOrLength;
            const std::string_view child(reinterpret_cast<const char*>(names.data() + name));
            // All entries in StreamHeader.arc have the same anonymous name.
            auto converted = streamHeaders ? streamHeader(payload) : convertResource(payload, child, depth + 1);
            if (converted) payload = *converted;
            const auto position = (image.size() + 31) & ~std::size_t(31);
            if (position + payload.size() > std::numeric_limits<u32>::max()) {
                throw std::runtime_error("Converted ARC exceeds the SDK offset range");
            }
            entry.parentOrPosition = static_cast<u32>(position);
            entry.nextOrLength = static_cast<u32>(payload.size());
            image.resize(position);
            image.insert(image.end(), payload.begin(), payload.end());
        }
        write(image, header.fstStart + at, entry);
    }
    return image;
}

bool hasExtension(std::string_view path, std::string_view extension) {
    if (path.size() < extension.size()) return false;
    auto suffix = path.substr(path.size() - extension.size());
    return std::equal(suffix.begin(), suffix.end(), extension.begin(), [](char a, char b) {
        return (a >= 'A' && a <= 'Z' ? a + ('a' - 'A') : a) == b;
    });
}

std::optional<Buffer> convertResource(Bytes data, std::string_view path, unsigned depth) {
    // SKN starts with bone counts. ARC entries retain the extension.
    if (hasExtension(path, ".skn")) return convertSkn(data);
    if (hasExtension(path, ".sb")) return convertScript(data);
    if (data.size() < 4) return std::nullopt;
    switch (be32(data, 0)) {
    case 0x55aa382d: return archive(data, depth, hasExtension(path, "streamheader.arc"));
    case 0x434c5a00: return compressed(data);
    case 0xc1c7c3c6: return convertAgc(data);
    case 0x0020af30: return convertTpl(data);
    case 0x005bbc61: return convertGpl(data);
    case 0x007b7960: return convertAct(data);
    case 0x00ac7472: return convertAnm(data);
    case 0xf4e1eeed: return convertTam(data);
    case 0xe7e3f1f4: return convertCollision(data);
    case 0xf0f0e1ec: return convertMapEntries(data);
    case 0xedeff1f4: return convertObjectTree(data);
    case 0xf0e1f4e8: return convertRoutes(data);
    case 0x52494646: // RIFF
        if (data.size() >= 12 && be32(data, 8) == 0x53435220) return convertScript(data);
        return std::nullopt;
    case 0xece1ede2: return convertAmbient(data);
    case 0xece6efe7: return convertFog(data);
    case 0xecece7f4: return convertLightTable(data);
    case 0xcdc3b0b0: return messages(data);
    default: return std::nullopt;
    }
}

} // namespace

std::optional<Buffer> convert(Bytes data, std::string_view path) {
    try {
        return convertResource(data, path, 0);
    } catch (const std::runtime_error& error) {
        throw std::runtime_error("Cannot convert " + std::string(path) + ": " + error.what());
    }
}

} // namespace awl::data
