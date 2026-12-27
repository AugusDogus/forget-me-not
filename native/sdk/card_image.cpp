#include "sdk/card_image.h"
#include "paths.h"
#include "sdk/card.h"

#include <bit>
#include <cstring>
#include <stdexcept>
#include <type_traits>

namespace awl::card {
static_assert(std::endian::native == std::endian::little);
static_assert(sizeof(Entry) == 56 && std::is_trivially_copyable_v<Image> &&
              std::has_unique_object_representations_v<Image>);

s32 Image::find(std::string_view name) const {
    for (s32 i = 0; i < maxFiles && files[i].length; ++i) {
        const auto& entry = files[i];
        if (std::string_view(entry.name, strnlen(entry.name, sizeof(entry.name))) == name) return i;
    }
    return -1;
}

s32 Image::fileCount() const {
    s32 count = 0;
    while (count < maxFiles && files[count].length) ++count;
    return count;
}

s32 Image::usedBytes() const {
    const s32 count = fileCount();
    if (!count) return 0;
    const auto& last = files[count - 1];
    return (last.block - reserved) * sector + last.length;
}

bool Image::valid() const {
    // AWL creates files and formats the entire card, never deletes a file.
    // Allocations are contiguous, so every block is owned by at most one file.
    if (magic != signature) return false;
    u32 used = 0;
    const auto count = fileCount();
    for (s32 i = 0; i < maxFiles; ++i) {
        const auto& entry = files[i];
        if (!entry.length) continue;
        if (i >= count || !entry.name[0] || entry.length % sector || entry.length > capacity - used ||
            entry.block != reserved + used / sector ||
            find({entry.name, strnlen(entry.name, sizeof(entry.name))}) != i) {
            return false;
        }
        used += entry.length;
    }
    return true;
}

std::unique_ptr<Image> Storage::load(const std::filesystem::path& directory) {
    std::filesystem::create_directories(directory);
    path = std::filesystem::absolute(directory) / imageFilename;
    previous.reset();
    auto image = std::make_unique<Image>();
    FileStamp info{};
    const auto result = readGameFile(path, std::as_writable_bytes(std::span(image.get(), 1)), info);
    if (result == FileRead::Missing) return image;
    if (result == FileRead::Error || info.size != sizeof(Image) || !image->valid()) {
        throw std::runtime_error("Invalid or unreadable AWL card at " + utf8(path) +
                                 ". The file was preserved. Check permissions or choose another --card directory.");
    }
    previous = info;
    return image;
}

bool Storage::save(const Image& image) {
    return commitGameFile(path, std::as_bytes(std::span(&image, 1)), previous);
}
} // namespace awl::card
