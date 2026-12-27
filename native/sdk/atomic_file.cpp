#include "sdk/atomic_file.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>

namespace awl {
namespace fs = std::filesystem;

#ifdef _WIN32
namespace {
HANDLE openGameFile(const fs::path& path) {
    return CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                       FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
}

std::optional<FileStamp> stampOf(HANDLE file) {
    BY_HANDLE_FILE_INFORMATION info{};
    if (GetFileType(file) != FILE_TYPE_DISK || !GetFileInformationByHandle(file, &info) ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) return {};
    auto join = [](DWORD high, DWORD low) { return (std::uint64_t(high) << 32) | low; };
    return FileStamp{info.dwVolumeSerialNumber, join(info.nFileIndexHigh, info.nFileIndexLow),
                     join(info.nFileSizeHigh, info.nFileSizeLow),
                     join(info.ftLastWriteTime.dwHighDateTime, info.ftLastWriteTime.dwLowDateTime)};
}
} // namespace

std::optional<FileStamp> gameFileStamp(const fs::path& path) {
    HANDLE file = openGameFile(path);
    if (file == INVALID_HANDLE_VALUE) return {};
    auto stamp = stampOf(file);
    CloseHandle(file);
    return stamp;
}

FileRead readGameFile(const fs::path& path, std::span<std::byte> data, FileStamp& stamp) {
    HANDLE file = openGameFile(path);
    if (file == INVALID_HANDLE_VALUE) {
        const DWORD error = GetLastError();
        return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? FileRead::Missing : FileRead::Error;
    }
    const auto info = stampOf(file);
    DWORD count{};
    const bool read = info && info->size <= data.size() && info->size <= MAXDWORD &&
                      ReadFile(file, data.data(), DWORD(info->size), &count, nullptr) && count == info->size;
    CloseHandle(file);
    if (!read) return FileRead::Error;
    stamp = *info;
    return FileRead::Loaded;
}

bool commitGameFile(const fs::path& path, std::span<const std::byte> data, std::optional<FileStamp>& previous) {
    if (data.size() > MAXDWORD) return false;
    const auto temp = path.wstring() + L".tmp-" + std::to_wstring(GetCurrentProcessId()) +
                      L"-" + std::to_wstring(GetTickCount64());
    HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD count{};
    const bool stored = WriteFile(file, data.data(), DWORD(data.size()), &count, nullptr) &&
                        count == data.size() && FlushFileBuffers(file);
    // Last-write time is finalized only after closing the writing handle.
    if (CloseHandle(file) && stored) {
        const auto fresh = gameFileStamp(temp);
        if (fresh && (!previous || gameFileStamp(path) == previous) &&
            MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_WRITE_THROUGH | (previous ? MOVEFILE_REPLACE_EXISTING : 0))) {
            previous = fresh;
            return true;
        }
    }
    DeleteFileW(temp.c_str());
    return false;
}
#else
namespace {
FileStamp stampOf(const struct stat& info) {
#ifdef __APPLE__
    const auto modified = info.st_mtimespec;
#else
    const auto modified = info.st_mtim;
#endif
    return {std::uint64_t(info.st_dev), std::uint64_t(info.st_ino), std::uint64_t(info.st_size),
            std::uint64_t(modified.tv_sec) * 1'000'000'000 + modified.tv_nsec};
}
} // namespace

std::optional<FileStamp> gameFileStamp(const fs::path& path) {
    struct stat info{};
    if (lstat(path.c_str(), &info) != 0 || !S_ISREG(info.st_mode)) return {};
    return stampOf(info);
}

FileRead readGameFile(const fs::path& path, std::span<std::byte> data, FileStamp& stamp) {
    const int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) return errno == ENOENT ? FileRead::Missing : FileRead::Error;
    struct stat info{};
    const bool loaded = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
                        info.st_size >= 0 && info.st_size <= std::ssize(data) &&
                        read(fd, data.data(), info.st_size) == info.st_size;
    close(fd);
    if (!loaded) return FileRead::Error;
    stamp = stampOf(info);
    return FileRead::Loaded;
}

bool commitGameFile(const fs::path& path, std::span<const std::byte> data, std::optional<FileStamp>& previous) {
    auto temp = path.string() + ".XXXXXX";
    const int fd = mkstemp(temp.data());
    if (fd < 0) return false;
    struct stat fresh{};
    const bool stored = write(fd, data.data(), data.size()) == std::ssize(data) && fsync(fd) == 0 &&
                        fstat(fd, &fresh) == 0;
    bool committed = false;
    if (close(fd) == 0 && stored) {
        if (!previous) {
            committed = link(temp.c_str(), path.c_str()) == 0;
        } else if (gameFileStamp(path) == previous) {
            committed = rename(temp.c_str(), path.c_str()) == 0;
        }
    }
    if (!previous || !committed) unlink(temp.c_str());
    if (committed) previous = stampOf(fresh);
    return committed;
}
#endif
} // namespace awl
