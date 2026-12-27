#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>

namespace awl {

// A same-size replacement with a different file ID must not inherit our writes.
struct FileStamp {
    std::uint64_t device, id, size, modified;
    bool operator==(const FileStamp&) const = default;
};

std::optional<FileStamp> gameFileStamp(const std::filesystem::path& path);

// Missing files are a valid first launch. Refuse links, other file types and
// files larger than the supplied buffer. The stamp reports the byte count.
enum class FileRead { Missing, Loaded, Error };
FileRead readGameFile(const std::filesystem::path& path, std::span<std::byte> data, FileStamp& stamp);

// Publish a complete file only if it still matches the version we read.
bool commitGameFile(const std::filesystem::path& path, std::span<const std::byte> data,
                    std::optional<FileStamp>& previous);

} // namespace awl
