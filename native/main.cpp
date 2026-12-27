#include "data/desktop_messages.h"
#include "disc.h"
#include "game/Frame.h"
#include "game/Scene.h"
#include "hints.h"
#include "input.h"
#include "launch.h"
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

// The console and audio callbacks count fields at the NTSC retrace rate.
constexpr Clock::duration fieldTime(unsigned count) {
    using Fields = std::chrono::duration<std::int64_t, std::ratio<1001, 60000>>;
    return std::chrono::duration_cast<Clock::duration>(Fields(count));
}

struct Options {
    fs::path disc;
    fs::path replay, record, screenshot, card, screenshots, captureList;
    std::vector<u32> captures;
    std::optional<awl::gx::Aspect> aspect;
    std::optional<unsigned> resolution;
    u32 frames{};
    bool headless{}, fullscreen{}, trace{}, takeOver{}, chooseDisc{};
    bool interpolate{}, filtering{}, pixelLighting{};
};

bool fullscreenShortcut(const SDL_KeyboardEvent& key) {
    const bool enter = key.scancode == SDL_SCANCODE_RETURN || key.scancode == SDL_SCANCODE_KP_ENTER;
    return key.scancode == SDL_SCANCODE_F11 || (enter && (key.mod & SDL_KMOD_ALT));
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

Options parse(const std::vector<std::string>& args) {
    Options opts;
    bool noCard = false;
    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string_view arg = args[i];
        auto value = [&]() -> std::string_view {
            if (++i >= args.size() || args[i].empty()) throw std::runtime_error("Missing value for " + std::string(arg));
            return args[i];
        };
        if (arg == "--help" || arg == "-h") {
            std::puts("Usage: hmawl [PATH | --iso PATH | --choose-disc] [--headless | --fullscreen] [--frames N] [--trace]\n"
                      "             [--replay TAPE [--take-over]] [--record TAPE] [--screenshot PNG]\n"
                      "             [--screenshots NEW_DIRECTORY --capture-frames LIST]\n"
                      "             [--card DIRECTORY | --no-card] [--aspect 4:3|16:9|16:10|21:9]\n"
                      "             [--resolution auto|1|2|3|4] [--interpolate] [--filtering] [--pixel-lighting]\n"
                      "Place a disc image beside the launcher, or choose it in the system file picker.\n"
                      "Use --screenshot for the final frame or list increasing frame numbers, one per line.\n"
                      "Resolution fits the window by default. Numbers select a multiple of the game resolution.\n"
                      "Use --interpolate for smoother motion and --filtering for anisotropic texture filtering.\n"
                      "Use --pixel-lighting to light 3D surfaces per pixel.\n"
                      "Live play uses the system data directory unless you specify --card DIRECTORY.\n"
                      "Headless runs and replays use an empty card slot unless you specify --card.\n"
                      "Use --take-over to switch to live controls after a windowed replay.\n"
                      "Press Escape for options. F11 or Alt+Enter toggles fullscreen.");
            std::_Exit(std::fflush(stdout) == 0 ? 0 : 1);
        } else if (arg == "--iso" || (!arg.empty() && arg.front() != '-')) {
            if (!opts.disc.empty()) throw std::runtime_error("Specify only one disc image.");
            opts.disc = awl::fromUtf8(arg == "--iso" ? value() : arg);
        } else if (arg == "--replay") opts.replay = awl::fromUtf8(value());
        else if (arg == "--record") opts.record = awl::fromUtf8(value());
        else if (arg == "--card") opts.card = awl::fromUtf8(value());
        else if (arg == "--no-card") noCard = true;
        else if (arg == "--choose-disc") opts.chooseDisc = true;
        else if (arg == "--screenshot") opts.screenshot = awl::fromUtf8(value());
        else if (arg == "--screenshots") opts.screenshots = awl::fromUtf8(value());
        else if (arg == "--capture-frames") opts.captureList = awl::fromUtf8(value());
        else if (arg == "--trace") opts.trace = true;
        else if (arg == "--headless") opts.headless = true;
        else if (arg == "--fullscreen") opts.fullscreen = true;
        else if (arg == "--interpolate") opts.interpolate = true;
        else if (arg == "--filtering") opts.filtering = true;
        else if (arg == "--pixel-lighting") opts.pixelLighting = true;
        else if (arg == "--take-over") opts.takeOver = true;
        else if (arg == "--aspect") {
            opts.aspect = awl::parseAspect(value());
            if (!opts.aspect) throw std::runtime_error("--aspect requires 4:3, 16:9, 16:10 or 21:9.");
        } else if (arg == "--resolution") {
            opts.resolution = awl::parseResolution(value());
            if (!opts.resolution) throw std::runtime_error("--resolution requires auto, 1, 2, 3 or 4.");
        } else if (arg == "--frames") {
            const auto text = value();
            const auto end = text.data() + text.size();
            const auto number = std::from_chars(text.data(), end, opts.frames);
            if (number.ec != std::errc() || number.ptr != end || !opts.frames)
                throw std::runtime_error("--frames needs a positive whole number");
        } else throw std::runtime_error("Unknown option " + std::string(arg) + ". See --help.");
    }
    if (opts.chooseDisc && (opts.headless || !opts.replay.empty()))
        throw std::runtime_error("--choose-disc requires a window without replay input.");
    if (opts.chooseDisc && !opts.disc.empty())
        throw std::runtime_error("Choose either --iso or --choose-disc.");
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
    // A recording can contain a diary overwrite. Only mount personal saves for live play.
    if (!noCard && opts.card.empty() && !opts.headless && opts.replay.empty())
        opts.card = awl::launch::cardDirectory();
    for (const auto& output : {opts.record, opts.screenshot}) {
        if (sameFile(output, opts.disc) || sameFile(output, opts.replay) || sameFile(output, opts.captureList))
            throw std::runtime_error("Output would overwrite an input file. Choose a different path for " + awl::utf8(output));
        if (!opts.card.empty() && sameFile(output, opts.card / awl::card::imageFilename))
            throw std::runtime_error("Output would overwrite slot A. Choose a different path for " + awl::utf8(output));
        if (!opts.card.empty() && sameFile(output, opts.card / awl::os::soundModeFilename))
            throw std::runtime_error("Output would overwrite the sound mode. Choose a different path for " + awl::utf8(output));
        if (!opts.card.empty() && sameFile(output, opts.card / awl::launch::discFilename))
            throw std::runtime_error("Output would overwrite the disc selection. Choose another output path.");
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
    if (captureFrames.empty()) return;
    const auto frame = GetFrameCount() + 1;
    auto batchPath = [](const char* suffix) {
        char name[24];
        std::snprintf(name, sizeof(name), "%06u%s", captureFrames.front(), suffix);
        return awl::utf8(capturePath / name);
    };
    if (captureFrames.front() == frame) {
        const auto path = batch ? batchPath(".png") : awl::utf8(capturePath);
        awl::gx::capture(path.c_str());
        captureFrames = captureFrames.subspan(1);
    }
    // Screen::ReadDrawSync presents the preceding draw. The midpoint drawn
    // in this iteration belongs immediately before the next real picture.
    if (batch && !captureFrames.empty() && captureFrames.front() == frame + 1)
        awl::gx::captureMidpoint(batchPath(".mid.png").c_str());
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) try {
#else
int main(int argc, char** argv) try {
#endif
    std::vector<std::string> args;
    for (int i = 0; i < argc; ++i) args.push_back(awl::utf8(fs::path(argv[i])));
    auto opts = parse(args);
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
    const bool live = !opts.headless && !tape;
    awl::setDesktopMessages(live);
    const auto profile = live ? opts.card : fs::path{};
    std::vector<fs::path> candidates;
    if (!opts.disc.empty()) candidates.push_back(opts.disc);
    else if (!opts.chooseDisc) candidates = awl::launch::discCandidates(profile);
    auto protectDisc = [&](const fs::path& path) {
        if (sameFile(opts.record, path) || sameFile(opts.screenshot, path))
            throw std::runtime_error("Output would overwrite an input file. Choose another output path.");
    };
    for (const auto& path : candidates) protectDisc(path);
    const bool interactive = live && opts.disc.empty() && (!opts.frames || opts.chooseDisc);
    const auto selection = awl::launch::openDisc(candidates, interactive);
    if (!selection.disc) return 0;
    protectDisc(selection.path);
    awl::dvd::mount(*selection.disc);
    if (!opts.card.empty()) {
        awl::card::mount(opts.card);
        awl::os::loadSoundMode(opts.card);
        if (selection.picked) awl::launch::rememberDisc(profile, selection.path);
    }

    // Replays are independent of local control bindings, audio levels and display preferences.
    const auto preferences = profile.empty() ? fs::path{} : profile / awl::settingsFilename;
    auto settings = awl::loadSettings(preferences);
    if (opts.fullscreen) settings.fullscreen = true;
    if (opts.interpolate) settings.interpolate = true;
    if (opts.filtering) settings.filtering = true;
    if (opts.pixelLighting) settings.pixelLighting = true;
    if (opts.resolution) settings.resolution = *opts.resolution;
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
    // Only warm pipelines compiled with the current GX material bindings.
    const auto pipelineDirectory = awl::launch::cacheDirectory() / "gx-v2" / "";
    fs::create_directories(pipelineDirectory);
    cache = awl::utf8(pipelineDirectory);
#endif
    auto deadline = Clock::now();
    bool hidden{}, minimized{};
    const auto paused = [&] { return !tape && (hidden || minimized); };
    awl::gx::configure({
        .headless = opts.headless, .fullscreen = settings.fullscreen, .aspect = settings.aspect,
        .cachePath = cache.c_str(),
        .event = [&](const SDL_Event& event) {
            if (!input) return;
            const bool wasPaused = paused();
            switch (event.type) {
            case SDL_EVENT_WINDOW_HIDDEN: hidden = true; break;
            case SDL_EVENT_WINDOW_SHOWN: hidden = false; break;
            case SDL_EVENT_WINDOW_MINIMIZED: minimized = true; break;
            case SDL_EVENT_WINDOW_MAXIMIZED:
            case SDL_EVENT_WINDOW_RESTORED: minimized = false; break;
            }
            if (paused() != wasPaused) {
                const bool suspend = paused() || menu.active();
                input->suspend(suspend);
                awl::audio::pause(suspend);
            }
            // Still process focus changes, device removal and button releases.
            if (paused() && (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
                             event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION)) return;

            const bool shortcut = event.type == SDL_EVENT_KEY_DOWN && fullscreenShortcut(event.key);
            if (!shortcut) input->event(event);
            // SDL can complete a fullscreen transition several event pumps later.
            // Toggle the requested value, then reconcile OS-initiated transitions.
            const bool previous = settings.fullscreen;
            if (shortcut && !event.key.repeat) {
                settings.fullscreen = !settings.fullscreen;
                awl::gx::setFullscreen(settings.fullscreen);
            } else if (event.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN || event.type == SDL_EVENT_WINDOW_LEAVE_FULLSCREEN) {
                settings.fullscreen = event.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN;
            }
            if (tape) return;
            if (previous != settings.fullscreen && !menu.active()) awl::saveSettings(preferences, settings);
            if (!shortcut) menu.event(event);
        },
        .paused = paused,
        .midpoint = [&] { return deadline + fieldTime(1); }});
    awl::gx::setResolution(settings.resolution);
    awl::gx::setFiltering(settings.filtering);
    awl::gx::setPixelLighting(settings.pixelLighting);
    awl::gx::setInterpolation(settings.interpolate);
    awl::PadInput sample;
    awl::vi::configure({
        .input = [&](u32 index) {
            if (opts.takeOver && tape && index == tape->frames()) {
                tape.reset();
                awl::setDesktopMessages(true);
                input->suspend(paused());
                if (paused()) awl::audio::pause(true);
                settings.fullscreen = awl::gx::fullscreen();
            }
            if (input && !tape) menu.run(*input);
            sample = tape ? tape->at(index) : input ? input->poll() : awl::PadInput{};
            if (input && !tape) awl::hints::update(settings.controls, input->activeGamepad());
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
                deadline += fieldTime(gSceneController->interval);
                std::this_thread::sleep_until(deadline);
            }
        }});
    awl_main();
    throw std::runtime_error("The console main loop returned unexpectedly.");
} catch (const std::exception& error) {
    sndQuit();
    if (argc == 1) awl::launch::showError(error.what());
    std::fprintf(stderr, "hmawl: %s\n", error.what());
    std::fflush(nullptr);
    std::_Exit(1);
}
