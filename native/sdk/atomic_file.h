#pragma once

#include <sys/stat.h>
#include <unistd.h>

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iterator>
#include <optional>
#include <span>

namespace awl {

// Publish only a complete file. Preserve a different file or newer write from a second instance.
inline bool commitGameFile(const std::filesystem::path& path, std::span<const std::byte> data,
                           std::optional<struct stat>& previous) {
    auto temp = path.string() + ".XXXXXX";
    const int fd = mkstemp(temp.data());
    if (fd < 0) return false;
    struct stat fresh{}, current{};
    const bool stored = write(fd, data.data(), data.size()) == std::ssize(data) && fsync(fd) == 0 &&
                        fstat(fd, &fresh) == 0;
    bool committed = false;
    if (close(fd) == 0 && stored) {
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

} // namespace awl
