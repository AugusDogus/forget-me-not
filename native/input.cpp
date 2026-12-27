#include "input.h"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_properties.h>

#include <algorithm>

namespace awl {
namespace {
struct Button {
    PadButton pad;
    SDL_Scancode key;
    SDL_GamepadButton button;
};

constexpr Button buttons[] = {
    {PadA, SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_SOUTH},
    {PadB, SDL_SCANCODE_LSHIFT, SDL_GAMEPAD_BUTTON_EAST},
    {PadX, SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_WEST},
    {PadY, SDL_SCANCODE_Y, SDL_GAMEPAD_BUTTON_NORTH},
    {PadZ, SDL_SCANCODE_F, SDL_GAMEPAD_BUTTON_BACK},
    {PadL, SDL_SCANCODE_R, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
    {PadR, SDL_SCANCODE_T, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
    {PadStart, SDL_SCANCODE_RETURN, SDL_GAMEPAD_BUTTON_START},
    {PadLeft, SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT},
    {PadRight, SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
    {PadUp, SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP},
    {PadDown, SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
};
} // namespace

Input::Input() {
    connect();
}

Input::~Input() { rumble(false); }

void Input::connect() {
    int count = 0;
    auto* ids = SDL_GetGamepads(&count);
    if (!ids) {
        SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Cannot list gamepads. %s", SDL_GetError());
        return;
    }
    for (int i = 0; i < count && !gamepad; ++i) {
        gamepad.reset(SDL_OpenGamepad(ids[i]));
        if (!gamepad) {
            SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Cannot open gamepad %u. %s", ids[i], SDL_GetError());
        }
    }
    SDL_free(ids);
    if (gamepad && SDL_GetBooleanProperty(SDL_GetGamepadProperties(gamepad.get()),
                                           SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false)) {
        motor = Motor::Stopped;
    }
}

void Input::rumble(bool enabled) {
    if (motor == Motor::Unavailable || (!enabled && motor == Motor::Stopped)) return;
    // Renew the single GameCube motor while active. A stalled game cannot leave it running.
    const Uint16 strength = enabled ? SDL_MAX_UINT16 : 0;
    if (!SDL_RumbleGamepad(gamepad.get(), strength, strength, enabled ? 150 : 0)) {
        SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Gamepad rumble failed. %s", SDL_GetError());
        motor = Motor::Unavailable;
        return;
    }
    motor = enabled ? Motor::Running : Motor::Stopped;
}

void Input::event(const SDL_Event& event) {
    switch (event.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: {
        const auto key = event.key.scancode;
        if (focused && key > SDL_SCANCODE_UNKNOWN && key < SDL_SCANCODE_COUNT) {
            keys[key] = event.type == SDL_EVENT_KEY_DOWN;
        }
        break;
    }
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        keys.fill(false);
        focused = false;
        rumble(false);
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        focused = true;
        break;
    case SDL_EVENT_GAMEPAD_ADDED:
        if (!gamepad) {
            connect();
        }
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        if (gamepad && event.gdevice.which == SDL_GetGamepadID(gamepad.get())) {
            motor = Motor::Unavailable;
            gamepad.reset();
            connect();
        }
        break;
    }
}

PadInput Input::poll() {
    if (!focused) return {};
    rumble(padMotorRunning());
    PadInput input;
    auto* controller = gamepad.get();
    for (const auto& button : buttons) {
        if (keys[button.key] || (controller && SDL_GetGamepadButton(controller, button.button))) {
            input.buttons |= button.pad;
        }
    }
    if (keys[SDL_SCANCODE_RSHIFT]) {
        input.buttons |= PadB;
    }
    if (controller) {
        auto axis = [controller](SDL_GamepadAxis id) {
            const auto value = SDL_GetGamepadAxis(controller, id);
            return std::max(-1.0f, value / 32767.0f);
        };
        input.stickX = axis(SDL_GAMEPAD_AXIS_LEFTX);
        input.stickY = -axis(SDL_GAMEPAD_AXIS_LEFTY);
        input.cStickX = axis(SDL_GAMEPAD_AXIS_RIGHTX);
        input.cStickY = -axis(SDL_GAMEPAD_AXIS_RIGHTY);
        input.triggerL = std::max(0.0f, axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER));
        input.triggerR = std::max(0.0f, axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER));
    }
    // A keyboard shoulder represents a fully depressed GameCube trigger.
    if (keys[SDL_SCANCODE_R]) input.triggerL = 1;
    if (keys[SDL_SCANCODE_T]) input.triggerR = 1;

    // A keyboard direction takes over the entire stick so drift on the other
    // axis cannot turn a straight walk into a diagonal. HSD handles radial caps.
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_S]) {
        input.stickX = keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A];
        input.stickY = keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S];
    }
    const bool left = keys[SDL_SCANCODE_Q] || keys[SDL_SCANCODE_LEFT];
    const bool right = keys[SDL_SCANCODE_E] || keys[SDL_SCANCODE_RIGHT];
    if (left || right || keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_UP]) {
        input.cStickX = right - left;
        input.cStickY = keys[SDL_SCANCODE_UP] - keys[SDL_SCANCODE_DOWN];
    }
    return input;
}

} // namespace awl
