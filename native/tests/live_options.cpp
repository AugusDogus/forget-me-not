// Drive the normal windowed launcher. The menu pumps SDL and presents its
// own frames while paused, so schedule captures by event pump, not game tick.
#include "game/Frame.h"
#include "sdk/gx.h"

#include <SDL3/SDL.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>

extern "C" {
bool __real_SDL_PollEvent(SDL_Event*);
int __real_main(int argc, char** argv);
}

namespace {
void send(Uint32 type, SDL_Scancode key = SDL_SCANCODE_UNKNOWN) {
    SDL_Event event{};
    event.type = type;
    if (key != SDL_SCANCODE_UNKNOWN) {
        event.key.down = type == SDL_EVENT_KEY_DOWN;
        event.key.scancode = key;
    }
    if (!SDL_PushEvent(&event)) {
        std::fprintf(stderr, "Could not inject menu input. %s\n", SDL_GetError());
        std::_Exit(2);
    }
}

void tap(SDL_Scancode key) {
    send(SDL_EVENT_KEY_DOWN, key);
    send(SDL_EVENT_KEY_UP, key);
}

void update() {
    if (GetFrameCount() < 1117) return; // Steady title screen, after the opening fade.
    constexpr std::array ratios{"4x3", "16x9", "16x10", "21x9"};
    constexpr auto back = SDL_SCANCODE_ESCAPE, ok = SDL_SCANCODE_RETURN, down = SDL_SCANCODE_DOWN;
    struct Shot {
        const char* name;
        std::array<SDL_Scancode, 5> keys;
    };
    constexpr std::array shots{
        Shot{"title", {}},
        Shot{"home", {back}},
        Shot{"display", {ok, down}},
        Shot{"sound", {back, down, ok}},
        // The equals key needs a readable name in the disc font.
        Shot{"keyboard", {back, down, ok, ok, SDL_SCANCODE_EQUALS}},
        Shot{"gamepad", {back, down, ok}},
        Shot{"resumed", {back, back}},
        // Reopen the menu before changing aspect so the scene freezes
        // at its original width. Resume to draw the next title at full width.
        Shot{"", {back, ok, down}},
        Shot{"resize", {SDL_SCANCODE_RIGHT}},
        Shot{"", {back, back}},
    };
    static unsigned step, paused;
    const auto ratio = step / shots.size();
    const auto frame = step++ % shots.size();
    if (ratio >= ratios.size()) {
        send(SDL_EVENT_QUIT);
        return;
    }
    const auto& shot = shots[frame];
    if (frame == 2) paused = GetFrameCount();
    if (frame >= 2 && frame <= 6 && GetFrameCount() != paused) {
        std::fprintf(stderr, "Game time advanced inside options at %s/%s.\n", ratios[ratio], shot.name);
        std::_Exit(2);
    }
    if (*shot.name) {
        const auto file = std::string(ratios[ratio]) + "-" + shot.name + ".png";
        awl::gx::capture(file.c_str());
    }
    for (auto key : shot.keys) {
        if (key != SDL_SCANCODE_UNKNOWN) tap(key);
    }
}
} // namespace

extern "C" int __wrap_main(int argc, char** argv) {
    if (!std::getenv("AWL_TEST_VIRTUAL_DISPLAY")) {
        std::fprintf(stderr, "Run live_options through CTest for an isolated display and profile.\n");
        return 2;
    }
    return __real_main(argc, argv);
}

extern "C" bool __wrap_SDL_PollEvent(SDL_Event* event) {
    static bool first = true;
    if (first) update();
    const bool more = __real_SDL_PollEvent(event);
    first = !more;
    return more;
}
