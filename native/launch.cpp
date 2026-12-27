#include "launch.h"

#include "paths.h"
#include "sdk/atomic_file.h"

#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_messagebox.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace awl::launch {
namespace fs = std::filesystem;
namespace {
constexpr char title[] = "Forget-Me-Not";
constexpr char required[] = "Choose a complete US GameCube disc image of Harvest Moon: A Wonderful Life (GYWEE9, revision 0).";
constexpr auto extensions = std::to_array<const char*>({
    ".iso", ".gcm",
#ifdef AWL_NOD
    ".rvz", ".wia", ".gcz", ".ciso",
#endif
});

Path applicationDirectory() {
    const auto* path = SDL_GetBasePath();
    if (!path) return {};
    Path dir = fromUtf8(path);
    if (dir.filename().empty()) dir = dir.parent_path();
#ifdef __APPLE__
    // Find the disc outside the bundle. Aurora still needs Contents/Resources.
    if (dir.filename() == "Resources" && dir.parent_path().filename() == "Contents")
        dir = dir.parent_path().parent_path();
    if (dir.extension() == ".app") dir = dir.parent_path();
#elif defined(__linux__)
    // The AppImage mount is temporary. Only use the outer file's folder
    // when this executable actually belongs to the advertised mount.
    const auto* image = std::getenv("APPIMAGE");
    const auto* mount = std::getenv("APPDIR");
    std::error_code error;
    if (image && mount && Path(image).is_absolute() && Path(mount).is_absolute() &&
        fs::equivalent(dir, mount, error) && fs::is_regular_file(image, error))
        return Path(image).parent_path();
#endif
    return dir;
}

Path remembered(const Path& profile) {
    if (profile.empty()) return {};
    std::array<char, 32768> buffer;
    FileStamp info{};
    if (readGameFile(profile / discFilename, std::as_writable_bytes(std::span(buffer)), info) != FileRead::Loaded)
        return {};
    std::string_view value(buffer.data(), info.size);
    if (value.ends_with('\n')) value.remove_suffix(1);
    if (value.empty() || value.find_first_of("\r\n\0", 0, 3) != value.npos) return {};
    try {
        const auto path = fromUtf8(value);
        return path.is_absolute() ? path : Path{};
    } catch (const fs::filesystem_error&) {
        // A saved path may no longer be valid in the host's character set.
        return {};
    }
}

struct Picker {
    std::atomic<bool> done{};
    std::string path, error;
};

void SDLCALL chosen(void* userdata, const char* const* files, int) {
    auto& result = *static_cast<Picker*>(userdata);
    if (!files) {
        result.error = SDL_GetError();
        if (result.error.empty()) result.error = "No file dialog is available.";
    } else if (*files) result.path = *files;
    result.done.store(true);
}

Path pickDisc() {
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
        throw std::runtime_error(std::string("Cannot open the disc picker. ") + SDL_GetError() + " Use --iso PATH.");
    std::string patterns;
    for (const auto* extension : extensions) {
        if (!patterns.empty()) patterns += ';';
        patterns += extension + 1; // SDL patterns omit the leading dot.
    }
    const SDL_DialogFileFilter filters[] = {{"GameCube disc images", patterns.c_str()}, {"All files", "*"}};
    Picker result;
    SDL_ShowOpenFileDialog(chosen, &result, nullptr, filters, std::size(filters), nullptr, false);
    // SDL delivers the callback on a platform thread or through the event pump.
    while (!result.done.load()) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    if (!result.error.empty())
        throw std::runtime_error("The disc picker failed. " + result.error + " Use --iso PATH.");
    return fromUtf8(result.path);
}

Selection verify(const Path& path) {
    auto disc = std::make_unique<Disc>(path);
    disc->verify();
    return {path, std::move(disc)};
}
} // namespace

Path cardDirectory() {
#ifdef _WIN32
    if (const auto* data = _wgetenv(L"APPDATA"); data && Path(data).is_absolute())
        return Path(data) / "forget-me-not";
    throw std::runtime_error("Cannot locate AppData. Specify --card DIRECTORY or use --no-card.");
#else
    if (const auto* data = std::getenv("XDG_DATA_HOME"); data && Path(data).is_absolute())
        return Path(data) / "forget-me-not";
    if (const auto* home = std::getenv("HOME"); home && Path(home).is_absolute()) {
#ifdef __APPLE__
        return Path(home) / "Library/Application Support/Forget-Me-Not";
#else
        return Path(home) / ".local/share/forget-me-not";
#endif
    }
    throw std::runtime_error("Cannot locate slot A. Please set HOME, specify --card DIRECTORY or use --no-card.");
#endif
}

Path cacheDirectory() {
#ifdef _WIN32
    if (const auto* local = _wgetenv(L"LOCALAPPDATA"); local && Path(local).is_absolute())
        return Path(local) / "forget-me-not/cache";
#else
    if (const auto* cache = std::getenv("XDG_CACHE_HOME"); cache && Path(cache).is_absolute())
        return Path(cache) / "hmawl";
    if (const auto* home = std::getenv("HOME"); home && Path(home).is_absolute()) {
#ifdef __APPLE__
        return Path(home) / "Library/Caches/Forget-Me-Not";
#else
        return Path(home) / ".cache/hmawl";
#endif
    }
#endif
    return fs::temp_directory_path() / "forget-me-not";
}

std::vector<Path> discCandidates(const Path& profile) {
    std::vector<Path> images;
    auto add = [&](const Path& candidate) {
        std::error_code error;
        if (!candidate.empty() && fs::is_regular_file(candidate, error) &&
            std::find(images.begin(), images.end(), candidate) == images.end())
            images.push_back(candidate);
    };
    add(remembered(profile));
    const auto app = applicationDirectory();
    Path project = app;
    while (project.has_relative_path() && project.filename() != "build") project = project.parent_path();
    if (project.filename() == "build") project = project.parent_path() / "orig/GYWEE9";
    else project.clear();
    // Avoid scanning an arbitrary working directory when launched by a file manager.
    for (const auto& folder : {app, profile, Path("orig/GYWEE9"), project}) {
        if (folder.empty()) continue;
        for (const auto* extension : extensions) add(folder / (std::string("game") + extension));
        std::error_code error;
        std::vector<Path> others;
        for (fs::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
            const auto& path = it->path();
            if (path.filename().native().front() == '.') continue;
            const auto ext = utf8(path.extension());
            for (const auto* supported : extensions) {
                if (SDL_strcasecmp(ext.c_str(), supported) == 0) others.push_back(path);
            }
        }
        std::sort(others.begin(), others.end());
        for (const auto& image : others) add(image);
    }
    return images;
}

Selection openDisc(const std::vector<Path>& candidates, bool interactive) {
#ifdef __linux__
    // SDL uses this identifier for both the Wayland app ID and X11 class.
    if (!SDL_SetAppMetadata(title, nullptr, "org.forget-me-not.hmawl"))
        std::fprintf(stderr, "Could not set the desktop application name. %s\n", SDL_GetError());
#endif
    std::string failure;
    for (const auto& path : candidates) {
        try {
            return verify(path);
        } catch (const std::runtime_error& error) {
            if (failure.empty()) failure = error.what();
        }
    }
    if (!interactive)
        throw std::runtime_error((failure.empty() ? "No disc image found." : failure) + std::string(" ") + required +
                                 " Use --iso PATH.");
    while (true) {
        if (!failure.empty()) showError((failure + "\n\n" + required).c_str());
        const auto path = pickDisc();
        if (path.empty()) return {};
        try {
            auto selection = verify(path);
            selection.picked = true;
            return selection;
        } catch (const std::runtime_error& error) {
            failure = error.what();
        }
    }
}

void rememberDisc(const Path& profile, const Path& path) {
    if (profile.empty()) return;
    const auto file = profile / discFilename;
    const auto previous = remembered(profile);
    auto stamp = gameFileStamp(file);
    const auto location = fs::absolute(path);
    if (previous == location) return;
    const auto text = utf8(location) + "\n";
    if ((stamp && previous.empty()) || text.size() > 32768 || text.find_first_of("\r\n") != text.size() - 1 ||
        !commitGameFile(file, std::as_bytes(std::span(text)), stamp)) {
        std::fprintf(stderr, "Cannot remember the disc in %s. You may need to choose it next time.\n",
                     utf8(file).c_str());
    }
}

void showError(const char* message) {
    if (!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, message, nullptr))
        std::fprintf(stderr, "Cannot show startup error. %s\n", SDL_GetError());
}

} // namespace awl::launch
