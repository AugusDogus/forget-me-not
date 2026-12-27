// This test links the real launcher and renderer. Feed their SDL event pump
// once per display update, including while the options menu pauses game time.
#include "game/AgcWindow.h"
#include "game/Frame.h"
#include "game/Preload.h"
#include "sdk/musyx.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>

extern "C" {
extern Agc* activeMenu;
extern Agc* gWindowAtlas;
bool __real_SDL_PollEvent(SDL_Event*);
bool __real_SDL_SetWindowFullscreen(SDL_Window*, bool);
int __real_main(int argc, char** argv);
}

namespace {
SDL_JoystickID device;
unsigned fullscreenRequests;
bool fullscreen;

void check(bool ok, const char* action) {
    if (ok) return;
    std::fprintf(stderr, "Virtual input test failed to %s. %s\n", action, SDL_GetError());
    std::_Exit(2);
}

void attach() {
    int count = 0;
    auto* ids = SDL_GetGamepads(&count);
    check(ids && count == 0, "isolate virtual devices");
    SDL_free(ids);
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "AWL test gamepad";
    desc.vendor_id = 0xface;
    desc.product_id = 0xcafe;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1;
    device = SDL_AttachVirtualJoystick(&desc);
    check(device && SDL_IsJoystickVirtual(device), "attach a gamepad");
}

void button(SDL_GamepadButton button, bool down) {
    auto* pad = SDL_GetJoystickFromID(device);
    check(pad && SDL_SetJoystickVirtualButton(pad, button, down), "change a virtual button");
    SDL_UpdateJoysticks();
}

void send(Uint32 type, SDL_Scancode code = SDL_SCANCODE_UNKNOWN, SDL_Keymod mod = SDL_KMOD_NONE, bool repeat = false) {
    SDL_Event event{};
    event.type = type;
    if (code != SDL_SCANCODE_UNKNOWN) {
        event.key.down = type == SDL_EVENT_KEY_DOWN;
        event.key.scancode = code;
        event.key.mod = mod;
        event.key.repeat = repeat;
    }
    check(SDL_PushEvent(&event), "send an SDL event");
}

void tap(SDL_Scancode key) {
    send(SDL_EVENT_KEY_DOWN, key);
    send(SDL_EVENT_KEY_UP, key);
}

void altEnter(SDL_Scancode key) {
    send(SDL_EVENT_KEY_DOWN, key, SDL_KMOD_LALT);
    send(SDL_EVENT_KEY_DOWN, key, SDL_KMOD_LALT, true);
    send(SDL_EVENT_KEY_UP, key);
}

void update() {
    static bool earlyTap = false;
    static unsigned replayFrame;
    if (replayFrame) {
        check(GetFrameCount() > replayFrame && !awl::musyx::stats().paused, "continue a minimized replay");
        send(SDL_EVENT_WINDOW_RESTORED);
        replayFrame = 0;
    }
    if (!earlyTap && GetFrameCount() >= 2) {
        // Must be discarded during a replay, including at the handoff.
        tap(SDL_SCANCODE_F);
        earlyTap = true;
        if (std::getenv("AWL_TEST_REPLAY")) {
            replayFrame = GetFrameCount();
            send(SDL_EVENT_WINDOW_MINIMIZED);
        }
    }
    if (GetFrameCount() < 12 || !gWindowAtlas || !activeMenu ||
        !gPreloadManager || !gPreloadManager->groups[0].textures) return;

    static int step = 0;
    static unsigned frame;
    auto paused = [] { return GetFrameCount() == frame && awl::musyx::stats().paused; };
    auto resumed = [] { return GetFrameCount() > frame && !awl::musyx::stats().paused; };
    switch (step++) {
    case 0: attach(); break;
    case 1: tap(SDL_SCANCODE_SPACE); break;
    case 3: button(SDL_GAMEPAD_BUTTON_WEST, true); break;
    case 4: button(SDL_GAMEPAD_BUTTON_WEST, false); break;
    case 5: send(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_LSHIFT); break;
    case 6: send(SDL_EVENT_WINDOW_FOCUS_LOST); break;
    case 7: tap(SDL_SCANCODE_W); tap(SDL_SCANCODE_ESCAPE); break;
    case 8: send(SDL_EVENT_WINDOW_FOCUS_GAINED); break;

    // Open on the controller, select Keyboard, bind A to V and resume.
    case 9: button(SDL_GAMEPAD_BUTTON_BACK, true); button(SDL_GAMEPAD_BUTTON_START, true); break;
    case 10: button(SDL_GAMEPAD_BUTTON_BACK, false); button(SDL_GAMEPAD_BUTTON_START, false); break;
    case 11: case 13: button(SDL_GAMEPAD_BUTTON_DPAD_DOWN, true); break;
    case 12: case 14: button(SDL_GAMEPAD_BUTTON_DPAD_DOWN, false); break;
    case 15: case 16: tap(SDL_SCANCODE_RETURN); break;
    case 17: tap(SDL_SCANCODE_V); break;
    case 18: case 19: tap(SDL_SCANCODE_ESCAPE); break;
    case 20: tap(SDL_SCANCODE_SPACE); break;
    case 21: tap(SDL_SCANCODE_V); break;

    // Adjust the master volume. Hold East through resume without pressing B.
    case 23: tap(SDL_SCANCODE_ESCAPE); break;
    case 24: tap(SDL_SCANCODE_DOWN); break;
    case 25: tap(SDL_SCANCODE_RETURN); break;
    case 26: tap(SDL_SCANCODE_LEFT); break;
    case 27: tap(SDL_SCANCODE_ESCAPE); break;
    case 28: button(SDL_GAMEPAD_BUTTON_EAST, true); break;
    case 30: button(SDL_GAMEPAD_BUTTON_EAST, false); break;

    // Unplug a held button, use the keyboard, then connect a new controller.
    case 31: button(SDL_GAMEPAD_BUTTON_SOUTH, true); break;
    case 32: check(SDL_DetachVirtualJoystick(device), "unplug the first controller"); break;
    case 33: tap(SDL_SCANCODE_Y); break;
    case 34: attach(); break;
    case 35: button(SDL_GAMEPAD_BUTTON_EAST, true); break;
    case 36: button(SDL_GAMEPAD_BUTTON_EAST, false); break;

    // Alt+Enter toggles once despite key repeat. Plain Enter still presses Start.
    case 37: altEnter(SDL_SCANCODE_RETURN); break;
    case 38:
        check(fullscreenRequests == 1 && fullscreen, "enter fullscreen with Alt+Enter");
        tap(SDL_SCANCODE_F11);
        break;
    case 39:
        check(fullscreenRequests == 2 && !fullscreen, "leave fullscreen with F11");
        tap(SDL_SCANCODE_RETURN);
        break;

    // Restoring a hidden window still leaves it hidden until shown.
    case 40: frame = GetFrameCount(); send(SDL_EVENT_WINDOW_MINIMIZED); break;
    case 41:
        check(paused(), "pause the game and audio while minimized");
        tap(SDL_SCANCODE_Y);
        send(SDL_EVENT_WINDOW_HIDDEN);
        send(SDL_EVENT_WINDOW_RESTORED);
        break;
    case 42: check(paused(), "remain paused while hidden"); send(SDL_EVENT_WINDOW_SHOWN); break;
    case 43: check(resumed(), "resume after showing the window"); tap(SDL_SCANCODE_ESCAPE); break;

    // Alt+Enter must not select Display, and showing options must leave audio paused.
    case 44: frame = GetFrameCount(); altEnter(SDL_SCANCODE_KP_ENTER); break;
    case 45:
        check(fullscreenRequests == 3 && fullscreen, "toggle fullscreen in options");
        tap(SDL_SCANCODE_F11);
        send(SDL_EVENT_WINDOW_HIDDEN);
        break;
    case 46:
        check(fullscreenRequests == 4 && !fullscreen, "leave fullscreen in options");
        check(paused(), "pause hidden options");
        send(SDL_EVENT_WINDOW_SHOWN);
        break;
    case 47: check(paused(), "keep options paused after restore"); tap(SDL_SCANCODE_ESCAPE); break;
    // The next display update precedes AdvanceFrame. Audio has already resumed.
    case 48: check(!awl::musyx::stats().paused, "close options with one Escape"); break;
    case 49: check(resumed(), "resume without selecting a menu item"); tap(SDL_SCANCODE_ESCAPE); break;

    // Closing a minimized window must still exit with the menu open.
    case 50: send(SDL_EVENT_WINDOW_MINIMIZED); break;
    case 51: send(SDL_EVENT_QUIT); break;
    }
}
} // namespace

extern "C" int __wrap_main(int argc, char** argv) {
    if (!std::getenv("AWL_TEST_VIRTUAL_DISPLAY")) {
        std::fprintf(stderr, "Run the live_input test through CTest to use an isolated display and profile.\n");
        return 2;
    }
    return __real_main(argc, argv);
}

// Xvfb has no window manager to confirm fullscreen transitions. Verify
// exactly which requests reached SDL and still let SDL handle each one.
extern "C" bool __wrap_SDL_SetWindowFullscreen(SDL_Window* window, bool enabled) {
    ++fullscreenRequests;
    fullscreen = enabled;
    return __real_SDL_SetWindowFullscreen(window, enabled);
}

extern "C" bool __wrap_SDL_PollEvent(SDL_Event* event) {
    static bool first = true;
    if (first) update();
    const bool more = __real_SDL_PollEvent(event);
    first = !more;
    return more;
}
