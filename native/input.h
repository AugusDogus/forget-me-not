#pragma once

#include "pad.h"
#include "settings.h"

#include <SDL3/SDL_events.h>

#include <bitset>
#include <memory>
#include <vector>

namespace awl {

// The caller owns SDL's gamepad subsystem and pumps events, even when the
// options menu has suspended gameplay.
class Input {
public:
    Input();
    ~Input();
    void configure(const Controls& controls);
    void suspend(bool paused);
    void resumeFromMenu(bool usingPad);
    void event(const SDL_Event& event);
    PadInput poll();
    // Borrowed until the next SDL event. Null until a gamepad is used, and
    // whenever the keyboard supplied the last action.
    SDL_Gamepad* activeGamepad() const;
    bool takeGamepadLoss();

private:
    enum class Motor { Unavailable, Stopped, Running };
    struct Gamepad {
        SDL_JoystickID id;
        std::unique_ptr<SDL_Gamepad, decltype(&SDL_CloseGamepad)> handle;
    };
    SDL_Gamepad* controller() const;
    void connect(SDL_JoystickID id);
    void activate(SDL_JoystickID id);
    void resetController();
    void rumble(bool enabled);
    void release();

    // The active pad is first. Keep the others open to receive button events.
    std::vector<Gamepad> gamepads;
    Controls controls{};
    std::bitset<SDL_SCANCODE_COUNT> keys, pressedKeys;
    std::bitset<SDL_GAMEPAD_BUTTON_COUNT> pressedButtons, blockedButtons;
    std::bitset<SDL_GAMEPAD_AXIS_COUNT> blockedAxes;
    Motor motor = Motor::Unavailable;
    bool focused = true;
    bool suspended = false;
    bool usingGamepad{};
    bool gamepadLost{};
};

} // namespace awl
