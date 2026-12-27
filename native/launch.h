#pragma once

#include "disc.h"

#include <filesystem>
#include <memory>
#include <vector>

namespace awl::launch {
using Path = std::filesystem::path;
inline constexpr char discFilename[] = "disc.path";

Path cardDirectory();
Path cacheDirectory();
std::vector<Path> discCandidates(const Path& profile);

struct Selection {
    Path path;
    std::unique_ptr<Disc> disc;
    bool picked{};
};

// Return an empty selection only if the player cancelled the system picker.
Selection openDisc(const std::vector<Path>& candidates, bool interactive);
void rememberDisc(const Path& profile, const Path& path);
void showError(const char* message);
} // namespace awl::launch
