#include "sdk/card_image.h"
#include "sdk/card.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <bit>
#include <cerrno>
#include <cstdio>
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
    int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) {
        if (errno == ENOENT) return image;
        throw std::runtime_error("Cannot open slot A at " + path.string() + ". " + std::strerror(errno));
    }
    struct stat info{};
    const bool loaded = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
                        info.st_size == sizeof(Image) && read(fd, image.get(), sizeof(Image)) == sizeof(Image);
    close(fd);
    if (!loaded || !image->valid()) {
        throw std::runtime_error("Invalid AWL card at " + path.string() +
                                 ". The file was preserved. Choose another --card directory.");
    }
    previous = info;
    return image;
}

bool Storage::save(const Image& image) {
    auto temp = path.string() + ".XXXXXX";
    const int fd = mkstemp(temp.data());
    if (fd < 0) return false;
    struct stat fresh{}, current{};
    const bool stored = write(fd, &image, sizeof(Image)) == sizeof(Image) && fsync(fd) == 0 &&
                        fstat(fd, &fresh) == 0;
    bool committed = false;
    if (close(fd) == 0 && stored) {
        // Never replace a different card or a newer save from a second instance.
        if (!previous) {
            committed = link(temp.c_str(), path.c_str()) == 0;
        } else if (lstat(path.c_str(), &current) == 0 && current.st_dev == previous->st_dev &&
                   current.st_ino == previous->st_ino && current.st_size == previous->st_size &&
                   current.st_mtim.tv_sec == previous->st_mtim.tv_sec &&
                   current.st_mtim.tv_nsec == previous->st_mtim.tv_nsec) {
            committed = rename(temp.c_str(), path.c_str()) == 0;
        }
    }
    if (!previous || !committed) unlink(temp.c_str());
    if (committed) previous = fresh;
    return committed;
}
} // namespace awl::card
