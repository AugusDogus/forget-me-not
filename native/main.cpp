#include "disc.h"
#include "game/EventInterpreter.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "input.h"
#include "sdk/boot.h"
#include "sdk/card.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/musyx.h"
#include "sdk/os.h"
#include "sdk/vi.h"
#include "tape.h"

#include <SDL3/SDL_init.h>

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <thread>

// The only renamed entry point in src/game/Main.cpp.
void awl_main();
extern "C" AnimalRecord* GetCowRecordByIndex(AnimalData*, u32);

namespace {
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

struct Options {
    fs::path disc = "orig/GYWEE9/game.iso";
    fs::path replay, record, screenshot, card;
    u32 frames{};
    bool headless{}, trace{}, takeOver{};
};

bool sameFile(const fs::path& first, const fs::path& second) {
    if (first.empty() || second.empty()) return false;
    return fs::weakly_canonical(fs::absolute(first)) == fs::weakly_canonical(fs::absolute(second)) ||
           (fs::exists(first) && fs::exists(second) && fs::equivalent(first, second));
}

Options parse(int argc, char** argv) {
    Options opts;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        auto value = [&]() -> std::string_view {
            if (++i >= argc || !*argv[i]) throw std::runtime_error("Missing value for " + std::string(arg));
            return argv[i];
        };
        if (arg == "--help" || arg == "-h") {
            std::puts("Usage: hmawl [--iso PATH] [--headless] [--frames N] [--trace]\n"
                      "             [--replay TAPE [--take-over]] [--record TAPE] [--card DIRECTORY]\n"
                      "             [--screenshot PNG]\n"
                      "The default input is orig/GYWEE9/game.iso. Screenshots use the last requested frame.\n"
                      "Use --take-over to switch to live controls after a windowed replay.");
            std::_Exit(std::fflush(stdout) == 0 ? 0 : 1);
        } else if (arg == "--iso") opts.disc = value();
        else if (arg == "--replay") opts.replay = value();
        else if (arg == "--record") opts.record = value();
        else if (arg == "--card") opts.card = value();
        else if (arg == "--screenshot") opts.screenshot = value();
        else if (arg == "--trace") opts.trace = true;
        else if (arg == "--headless") opts.headless = true;
        else if (arg == "--take-over") opts.takeOver = true;
        else if (arg == "--frames") {
            const auto text = value();
            const auto end = text.data() + text.size();
            const auto number = std::from_chars(text.data(), end, opts.frames);
            if (number.ec != std::errc() || number.ptr != end || !opts.frames)
                throw std::runtime_error("--frames needs a positive whole number");
        } else throw std::runtime_error("Unknown option " + std::string(arg) + ". See --help.");
    }
    if (opts.takeOver && (opts.headless || opts.replay.empty()))
        throw std::runtime_error("--take-over requires --replay TAPE in a window with live input.");
    if (opts.takeOver && !opts.screenshot.empty() && !opts.frames)
        throw std::runtime_error("Use --frames N to select the screenshot frame after taking over.");
    for (const auto& output : {opts.record, opts.screenshot}) {
        if (sameFile(output, opts.disc) || sameFile(output, opts.replay))
            throw std::runtime_error("Output would overwrite an input file. Choose a different path for " + output.string());
        if (!opts.card.empty() && sameFile(output, opts.card / awl::card::imageFilename))
            throw std::runtime_error("Output would overwrite slot A. Choose a different path for " + output.string());
        if (!opts.card.empty() && sameFile(output, opts.card / awl::os::soundModeFilename))
            throw std::runtime_error("Output would overwrite the sound mode. Choose a different path for " + output.string());
    }
    if (sameFile(opts.record, opts.screenshot))
        throw std::runtime_error("Choose different files for the recording and screenshot.");
#ifndef AWL_AURORA
    if (!opts.headless || !opts.screenshot.empty())
        throw std::runtime_error("This build has no renderer. Use --headless or rebuild with -DAWL_AURORA=ON.");
#endif
    return opts;
}

u32 frameEvents;
const char* capturePath;
u32 captureFrame;

void trace(const awl::vi::Frame& frame) {
    const auto& scene = *gSceneController;
    const auto gx = awl::gx::stats();
    const auto& pad = frame.pad;
    std::printf("frame=%u vi=%u scene=%d mode=%d next=%d events=%u elapsed_ms=%u buttons=%u "
                "pressed=%u released=%u repeat=%u interval=%u flips=%u draws=%zu vertices=%zu copies=%zu rng=%u",
                GetFrameCount(), frame.retraces, scene.currentScene, scene.currentMode, scene.nextScene,
                frameEvents, GetFrameTime(), pad.held, pad.pressed, pad.released, pad.repeat, scene.interval,
                frame.flips, gx.draws, gx.vertices, gx.copies, AwlRandomState());
    // Chapter initialization has not yet finished setting up the scene.
    if (gEventManager && gSaveGame && gClock && scene.currentScene != 0) {
        const auto& event = *gEventManager;
        const auto& script = event.script;
        const auto& position = gSaveGame->positions[0];
        const auto* cow = GetCowRecordByIndex(&gSaveGame->animals, 0);
        const auto& order = gSaveGame->orderSelection;
        unsigned tilled = 0, wet = 0, planted = 0, wateredCrops = 0;
        u16 water = 0;
        for (const auto& plot : gSaveGame->crops) {
            tilled += plot.field07 == 2;
            planted += plot.seed != 0;
            wet += plot.water != 0;
            wateredCrops += plot.seed != 0 && plot.water != 0;
            water = std::max(water, plot.water);
        }
        std::printf(" event=%d trigger=%d first=%d second=%d state=%d pc=%u status=%d"
                    " message=%d reply=%d ticks=%u room=%d x=%.9g y=%.9g z=%.9g item=%d"
                    " tilled=%u hoe_uses=%d can=%d can_uses=%d wet=%u water=%d planted=%u"
                    " wet_crops=%u seeds=%d shelf_seeds=%d milk=%d herbs=%d cooking_xp=%d"
                    " bin_milk=%d payment=%d money=%d order_item=%d order_qty=%d"
                    " shelf_medicine=%d order_animal=%d reserved_stall=%d"
                    " cow_affection=%d stall_feed=%d",
                    event.eventId, event.type, event.first, event.second, event.state,
                    script.pc, script.status, script.message, script.reply, gClock->ticks,
                    gSaveGame->rooms[0], position.x, position.y, position.z, gSaveGame->player.item,
                    tilled, gSaveGame->player.hoeUses[0].value, gSaveGame->counts[0],
                    gSaveGame->player.wateringCanUses[0].value, wet, water, planted,
                    wateredCrops, gSaveGame->rucksack.Quantity(FirstSeed), gSaveGame->shelf.Quantity(FirstSeed),
                    gSaveGame->rucksack.Quantity(8), gSaveGame->rucksack.Quantity(1075),
                    gSaveGame->player.cookingSkill.points,
                    gSaveGame->productStorage.Quantity(8), gSaveGame->field11A4C.amount.value,
                    gSaveGame->money.amount.value, order.slots[0].item, order.slots[0].quantity,
                    gSaveGame->shelf.Quantity(5), order.data.purchase, gSaveGame->barn.Find(0x42),
                    cow ? cow->Affection() : -1, gSaveGame->barn.stalls[0].feed[1]);
    }
    std::putchar('\n');
    std::fflush(stdout);
}
} // namespace

extern "C" void AwlObserveFrame(unsigned events) {
    frameEvents = events;
    if (capturePath && captureFrame == GetFrameCount() + 1) awl::gx::capture(capturePath);
}

int main(int argc, char** argv) try {
    auto opts = parse(argc, argv);
    std::optional<awl::Tape> tape;
    if (!opts.replay.empty()) {
        tape.emplace(opts.replay);
        if (opts.takeOver && opts.frames && opts.frames <= tape->frames())
            throw std::runtime_error("Set --frames past the end of the replay, or omit it to keep playing.");
        if (!opts.frames && !opts.takeOver) opts.frames = tape->frames();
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

    std::optional<awl::Input> input;
    if (!opts.headless) {
        if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) throw std::runtime_error(SDL_GetError());
        input.emplace();
        awl::musyx::configure(awl::musyx::Output::Device);
    }
    std::optional<awl::Recorder> recorder;
    if (!opts.record.empty()) recorder.emplace(opts.record);
    if (!opts.screenshot.empty()) {
        capturePath = opts.screenshot.c_str();
        captureFrame = opts.frames;
    }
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
    awl::gx::configure({.headless = opts.headless, .cachePath = cache.c_str(),
                        .event = [&](const SDL_Event& event) { if (input) input->event(event); }});
    awl::PadInput sample;
    auto deadline = Clock::now();
    awl::vi::configure({
        .input = [&](u32 index) {
            if (opts.takeOver && tape && index == tape->frames()) tape.reset();
            sample = tape ? tape->at(index) : input ? input->poll() : awl::PadInput{};
            return sample;
        },
        .frame = [&](const awl::vi::Frame& frame) {
            if (opts.trace) trace(frame);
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
                deadline += std::chrono::nanoseconds(1000000000ULL * gSceneController->interval / 60);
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
