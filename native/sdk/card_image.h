#pragma once

#include "dolphin/types.h"
#include "sdk/atomic_file.h"

#include <array>
#include <filesystem>
#include <memory>
#include <optional>
#include <string_view>

namespace awl::card {
inline constexpr s32 sector = 0x2000;
inline constexpr s32 reserved = 5;
inline constexpr s32 blocks = 64;
inline constexpr s32 capacity = (blocks - reserved) * sector;
inline constexpr s32 maxFiles = 127;
inline constexpr u32 unused = 0xffffffff;

// Private slot format. Guest filenames are directory data, never host paths.
struct Entry {
    char name[32]{};
    u32 length{}, time{};
    u32 iconAddr{unused}, commentAddr{unused};
    u16 iconFormat{}, iconSpeed{}, block{};
    u8 bannerFormat{}, attributes{4};
};

struct Image {
    static constexpr std::array<char, 8> signature{'A', 'W', 'L', 'C', 'A', 'R', 'D', 1};
    std::array<char, 8> magic = signature;
    std::array<Entry, maxFiles> files{};
    std::array<u8, capacity> data{};

    s32 find(std::string_view name) const;
    s32 fileCount() const;
    s32 usedBytes() const;
    bool valid() const;
};

class Storage {
public:
    std::unique_ptr<Image> load(const std::filesystem::path& directory);
    bool save(const Image& image);

private:
    std::filesystem::path path;
    std::optional<FileStamp> previous;
};
} // namespace awl::card
