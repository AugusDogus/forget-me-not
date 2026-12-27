#include "disc.h"
#include "game/Frame.h"
#include "game/Scene.h"
#include "input.h"
#include "options.h"
#include "paths.h"
#include "sdk/audio.h"
#include "sdk/boot.h"
#include "sdk/card.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/musyx.h"
#include "sdk/os.h"
#include "sdk/vi.h"
#include "settings.h"
#include "tape.h"
#include "trace.h"

#include <SDL3/SDL_init.h>

#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <vector>

// The only renamed entry point in src/game/Main.cpp.
void awl_main();

namespace {
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

struct Options {
    fs::path disc;
    fs::path replay, record, screenshot, card, screenshots, captureList;
    std::vector<u32> captures;
    std::optional<awl::gx::Aspect> aspect;
    u32 frames{};
    bool headless{}, fullscreen{}, trace{}, takeOver{};
};

fs::path defaultDisc() {
    constexpr auto disc = "orig/GYWEE9/game.iso";
    if (fs::exists(disc)) return disc;
    // Both build/linux and build/port/<mode> can be launched outside the checkout.
    std::error_code error;
    auto dir = fs::read_symlink("/proc/self/exe", error).parent_path();
    while (dir.has_relative_path() && dir.filename() != "build") dir = dir.parent_path();
    if (dir.filename() == "build") {
        const auto candidate = dir.parent_path() / disc;
        if (fs::exists(candidate)) return candidate;
    }
    return disc;
}

bool sameFile(const fs::path& first, const fs::path& second) {
    if (first.empty() || second.empty()) return false;
    return fs::weakly_canonical(fs::absolute(first)) == fs::weakly_canonical(fs::absolute(second)) ||
           (fs::exists(first) && fs::exists(second) && fs::equivalent(first, second));
}

std::vector<u32> readCaptures(const fs::path& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open capture list " + awl::utf8(path));
    std::vector<u32> frames;
    std::string line;
    for (; std::getline(file, line);) {
        if (line.ends_with('\r')) line.pop_back();
        u32 frame{};
        const auto end = line.data() + line.size();
        const auto result = std::from_chars(line.data(), end, frame);
        if (result.ec != std::errc{} || result.ptr != end || !frame || (!frames.empty() && frame <= frames.back()))
            throw std::runtime_error(awl::utf8(path) + ":" + std::to_string(frames.size() + 1) +
                                     ": Expected increasing positive frame numbers, one per line.");
        frames.push_back(frame);
    }
    if (file.bad()) throw std::runtime_error("Cannot read capture list " + awl::utf8(path));
    if (frames.empty()) throw std::runtime_error("The capture list needs positive frame numbers.");
    return frames;
}

fs::path defaultCard() {
    if (const char* data = std::getenv("XDG_DATA_HOME"); data && fs::path(data).is_absolute())
        return fs::path(data) / "forget-me-not";
    if (const char* home = std::getenv("HOME"); home && fs::path(home).is_absolute())
        return fs::path(home) / ".local/share/forget-me-not";
    throw std::runtime_error("Cannot locate slot A. Please set HOME, specify --card DIRECTORY or use --no-card.");
}

Options parse(int argc, char** argv) {
    Options opts;
    bool noCard = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        auto value = [&]() -> std::string_view {
            if (++i >= argc || !*argv[i]) throw std::runtime_error("Missing value for " + std::string(arg));
            return argv[i];
        };
        if (arg == "--help" || arg == "-h") {
            std::puts("Usage: hmawl [--iso PATH] [--headless | --fullscreen] [--frames N] [--trace]\n"
                      "             [--replay TAPE [--take-over]] [--record TAPE] [--screenshot PNG]\n"
                      "             [--screenshots NEW_DIRECTORY --capture-frames LIST]\n"
                      "             [--card DIRECTORY | --no-card] [--aspect 4:3|16:9|16:10|21:9]\n"
                      "Looks for orig/GYWEE9/game.iso in the working directory, then the build's project.\n"
                      "Use --screenshot for the final frame or list increasing frame numbers, one per line.\n"
                      "Live play saves to $XDG_DATA_HOME/forget-me-not or ~/.local/share/forget-me-not.\n"
                      "Headless runs and replays use an empty card slot unless you specify --card.\n"
                      "Use --take-over to switch to live controls after a windowed replay.\n"
                      "Press Escape for options or F11 to toggle fullscreen.");
            std::_Exit(std::fflush(stdout) == 0 ? 0 : 1);
        } else if (arg == "--iso") opts.disc = value();
        else if (arg == "--replay") opts.replay = value();
        else if (arg == "--record") opts.record = value();
        else if (arg == "--card") opts.card = value();
        else if (arg == "--no-card") noCard = true;
        else if (arg == "--screenshot") opts.screenshot = value();
        else if (arg == "--screenshots") opts.screenshots = value();
        else if (arg == "--capture-frames") opts.captureList = value();
        else if (arg == "--trace") opts.trace = true;
        else if (arg == "--headless") opts.headless = true;
        else if (arg == "--fullscreen") opts.fullscreen = true;
        else if (arg == "--take-over") opts.takeOver = true;
        else if (arg == "--aspect") {
            opts.aspect = awl::parseAspect(value());
            if (!opts.aspect) throw std::runtime_error("--aspect requires 4:3, 16:9, 16:10 or 21:9.");
        } else if (arg == "--frames") {
            const auto text = value();
            const auto end = text.data() + text.size();
            const auto number = std::from_chars(text.data(), end, opts.frames);
            if (number.ec != std::errc() || number.ptr != end || !opts.frames)
                throw std::runtime_error("--frames needs a positive whole number");
        } else throw std::runtime_error("Unknown option " + std::string(arg) + ". See --help.");
    }
    if (opts.headless && opts.fullscreen)
        throw std::runtime_error("Choose either --headless or --fullscreen.");
    if (opts.takeOver && (opts.headless || opts.replay.empty()))
        throw std::runtime_error("--take-over requires --replay TAPE in a window with live input.");
    if (opts.takeOver && !opts.screenshot.empty() && !opts.frames)
        throw std::runtime_error("Use --frames N to select the screenshot frame after taking over.");
    if (noCard && !opts.card.empty())
        throw std::runtime_error("Choose either --card or --no-card.");
    if (opts.screenshots.empty() != opts.captureList.empty())
        throw std::runtime_error("Use --screenshots DIRECTORY and --capture-frames FILE together.");
    if (!opts.screenshots.empty()) {
        if (!opts.screenshot.empty())
            throw std::runtime_error("Choose either --screenshot or --screenshots.");
        if (fs::exists(opts.screenshots))
            throw std::runtime_error("Choose a new directory for --screenshots to preserve existing files.");
        if (!opts.record.empty() && sameFile(fs::absolute(opts.record).parent_path(), opts.screenshots))
            throw std::runtime_error("Save the recording outside the screenshot directory.");
        opts.captures = readCaptures(opts.captureList);
        if (opts.frames && opts.captures.back() > opts.frames)
            throw std::runtime_error("The capture list requests a screenshot past the last frame.");
        if (!opts.frames && opts.replay.empty()) opts.frames = opts.captures.back();
    }
    if (opts.disc.empty()) opts.disc = defaultDisc();
    // A recording can contain a diary overwrite. Only mount personal saves for live play.
    if (!noCard && opts.card.empty() && !opts.headless && opts.replay.empty())
        opts.card = defaultCard();
    for (const auto& output : {opts.record, opts.screenshot}) {
        if (sameFile(output, opts.disc) || sameFile(output, opts.replay) || sameFile(output, opts.captureList))
            throw std::runtime_error("Output would overwrite an input file. Choose a different path for " + output.string());
        if (!opts.card.empty() && sameFile(output, opts.card / awl::card::imageFilename))
            throw std::runtime_error("Output would overwrite slot A. Choose a different path for " + output.string());
        if (!opts.card.empty() && sameFile(output, opts.card / awl::os::soundModeFilename))
            throw std::runtime_error("Output would overwrite the sound mode. Choose a different path for " + output.string());
        if (!opts.card.empty() && sameFile(output, opts.card / awl::settingsFilename))
            throw std::runtime_error("Output would overwrite the settings. Choose a different path for " + awl::utf8(output));
    }
    if (sameFile(opts.record, opts.screenshot))
        throw std::runtime_error("Choose different files for the recording and screenshot.");
#ifndef AWL_AURORA
    if (!opts.headless || !opts.screenshot.empty() || !opts.screenshots.empty())
        throw std::runtime_error("This build has no renderer. Use --headless or rebuild with -DAWL_AURORA=ON.");
#endif
    return opts;
}

u32 frameEvents;
fs::path capturePath;
std::span<const u32> captureFrames;
bool batch;

} // namespace

extern "C" void AwlObserveFrame(unsigned events) {
    frameEvents = events;
    if (captureFrames.empty() || captureFrames.front() != GetFrameCount() + 1) return;
    if (batch) {
        char name[16];
        std::snprintf(name, sizeof(name), "%06u.png", captureFrames.front());
        awl::gx::capture(awl::utf8(capturePath / name).c_str());
    } else {
        awl::gx::capture(awl::utf8(capturePath).c_str());
    }
    captureFrames = captureFrames.subspan(1);
}

int main(int argc, char** argv) try {
    auto opts = parse(argc, argv);
    std::optional<awl::Tape> tape;
    if (!opts.replay.empty()) {
        tape.emplace(opts.replay);
        if (opts.takeOver && opts.frames && opts.frames <= tape->frames())
            throw std::runtime_error("Set --frames past the end of the replay, or omit it to keep playing.");
        if (!opts.frames && !opts.takeOver) opts.frames = tape->frames();
        if (opts.frames && !opts.captures.empty() && opts.captures.back() > opts.frames)
            throw std::runtime_error("The capture list requests a screenshot past the end of the replay.");
    }
    if (!opts.frames && (opts.headless || !opts.screenshot.empty()))
        throw std::runtime_error("Use --frames N or --replay TAPE to set the last frame.");
    const awl::Disc disc(opts.disc);
    disc.verify();
    awl::dvd::mount(disc);
    if (!opts.card.empty()) {
        awl::card::mount(opts.card);
        awl::os::loadSoundMode(opts.card);
    }

    // Replays are independent of local control bindings, audio levels and display preferences.
    const auto preferences = !opts.headless && !tape && !opts.card.empty()
        ? opts.card / awl::settingsFilename : fs::path{};
    auto settings = awl::loadSettings(preferences);
    if (opts.fullscreen) settings.fullscreen = true;
    if (opts.aspect) settings.aspect = *opts.aspect;
    awl::Options menu(settings, preferences);
    std::optional<awl::Input> input;
    if (!opts.headless) {
        if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) throw std::runtime_error(SDL_GetError());
        input.emplace();
        input->configure(settings.controls);
        if (tape) input->suspend(true);
        awl::audio::setLevels(settings.master, settings.music, settings.effects);
        awl::musyx::configure(awl::musyx::Output::Device);
    }
    if (!opts.screenshots.empty()) {
        if (!fs::create_directories(opts.screenshots))
            throw std::runtime_error("Cannot create a new screenshot directory " + awl::utf8(opts.screenshots));
        capturePath = opts.screenshots;
        batch = true;
    } else if (!opts.screenshot.empty()) {
        capturePath = opts.screenshot;
        opts.captures.push_back(opts.frames);
    }
    captureFrames = opts.captures;
    std::optional<awl::Recorder> recorder;
    if (!opts.record.empty()) recorder.emplace(opts.record);
    std::string cache;
#ifdef AWL_AURORA
    const auto* xdg = std::getenv("XDG_CACHE_HOME");
    const auto* home = std::getenv("HOME");
    fs::path base = xdg && *xdg ? fs::path(xdg) :
                    home && *home ? fs::path(home) / ".cache" : fs::current_path();
    // Only warm pipelines compiled with the current GX material bindings.
    cache = (base / "hmawl" / "gx-v1" / "").string();
    fs::create_directories(cache);
#endif
    awl::gx::configure({
        .headless = opts.headless, .fullscreen = settings.fullscreen, .aspect = settings.aspect,
        .cachePath = cache.c_str(),
        .event = [&](const SDL_Event& event) {
            if (!input) return;
            input->event(event);
            // SDL can complete a fullscreen transition several event pumps later.
            // Toggle the requested value, then reconcile OS-initiated transitions.
            const bool previous = settings.fullscreen;
            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat && event.key.scancode == SDL_SCANCODE_F11) {
                settings.fullscreen = !settings.fullscreen;
                awl::gx::setFullscreen(settings.fullscreen);
            } else if (event.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN || event.type == SDL_EVENT_WINDOW_LEAVE_FULLSCREEN) {
                settings.fullscreen = event.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN;
            }
            if (tape) return;
            if (previous != settings.fullscreen && !menu.active()) awl::saveSettings(preferences, settings);
            menu.event(event);
        }});
    awl::PadInput sample;
    auto deadline = Clock::now();
    awl::vi::configure({
        .input = [&](u32 index) {
            if (opts.takeOver && tape && index == tape->frames()) {
                tape.reset();
                input->suspend(false);
                settings.fullscreen = awl::gx::fullscreen();
            }
            if (input && !tape) menu.run(*input);
            sample = tape ? tape->at(index) : input ? input->poll() : awl::PadInput{};
            return sample;
        },
        .frame = [&](const awl::vi::Frame& frame) {
            if (opts.trace) awl::trace(frame, frameEvents);
            if (recorder) recorder->append(sample);
            if (frame.number == opts.frames || awl::gx::shouldQuit()) {
                if (recorder) recorder->finish();
                if (input) sndQuit();
                awl::gx::shutdown();
                if (input) {
                    input.reset();
                    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
                }
                // The console loop never returns. Avoid running static destructors
                // on live game objects after their platform has shut down.
                std::_Exit(std::fflush(nullptr) == 0 ? 0 : 1);
            }
            if (!opts.headless) {
                const auto now = Clock::now();
                if (frame.number == 1 || deadline + std::chrono::milliseconds(100) < now) deadline = now;
                // Match the NTSC retrace clock used by the disc and audio callbacks.
                using Fields = std::chrono::duration<std::int64_t, std::ratio<1001, 60000>>;
                deadline += std::chrono::duration_cast<Clock::duration>(Fields(gSceneController->interval));
                std::this_thread::sleep_until(deadline);
            }
        }});
    awl_main();
    throw std::runtime_error("The console main loop returned unexpectedly.");
} catch (const std::exception& error) {
    sndQuit();
    std::fprintf(stderr, "hmawl: %s\n", error.what());
    std::fflush(nullptr);
    std::_Exit(1);
}
