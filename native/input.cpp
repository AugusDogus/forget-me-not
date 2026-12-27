#include "input.h"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_properties.h>

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace awl {
namespace {
constexpr PadButton buttons[] = {
    PadA, PadB, PadX, PadY, PadZ, PadL, PadR, PadStart, PadLeft, PadRight, PadUp, PadDown
};
static_assert(std::size(buttons) == ControlStickLeft);
constexpr Controls defaults{};
constexpr int center = 8000;
} // namespace

Input::Input() {
    connect();
}

Input::~Input() { rumble(false); }

void Input::configure(const Controls& next) {
    controls = next;
    if (motor == Motor::Running) rumble(controls.rumble > 0);
}

void Input::release() {
    keys.reset();
    pressedKeys.reset();
    pressedButtons.reset();
    rumble(false);
}

void Input::suspend(bool paused) {
    if (suspended == paused) return;
    suspended = paused;
    release();
    if (suspended || !gamepad) return;

    // Until released, a button or stick used to close the menu belongs to it.
    for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; ++i) {
        blockedButtons[i] = SDL_GetGamepadButton(gamepad.get(), static_cast<SDL_GamepadButton>(i));
    }
    for (int i = 0; i < SDL_GAMEPAD_AXIS_COUNT; ++i) {
        blockedAxes[i] = std::abs(SDL_GetGamepadAxis(gamepad.get(), static_cast<SDL_GamepadAxis>(i))) > center;
    }
}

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
    enabled = enabled && controls.rumble > 0;
    if (motor == Motor::Unavailable || (!enabled && motor == Motor::Stopped)) return;
    // Renew the single GameCube motor while active. A stalled game cannot leave it running.
    const Uint16 strength = enabled ? SDL_MAX_UINT16 * std::min(controls.rumble, 100) / 100 : 0;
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
        if (focused && !suspended && !event.key.repeat &&
            key > SDL_SCANCODE_UNKNOWN && key < SDL_SCANCODE_COUNT) {
            keys[key] = event.type == SDL_EVENT_KEY_DOWN;
            if (keys[key]) pressedKeys.set(key);
        }
        break;
    }
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP: {
        const auto button = event.gbutton.button;
        if (gamepad && event.gbutton.which == SDL_GetGamepadID(gamepad.get()) &&
            button < SDL_GAMEPAD_BUTTON_COUNT) {
            if (event.type == SDL_EVENT_GAMEPAD_BUTTON_UP) blockedButtons.reset(button);
            else if (focused && !suspended && !blockedButtons[button]) pressedButtons.set(button);
        }
        break;
    }
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        focused = false;
        release();
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        focused = true;
        break;
    case SDL_EVENT_GAMEPAD_ADDED:
        if (!gamepad) connect();
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        if (gamepad && event.gdevice.which == SDL_GetGamepadID(gamepad.get())) {
            motor = Motor::Unavailable;
            gamepad.reset();
            pressedButtons.reset();
            blockedButtons.reset();
            blockedAxes.reset();
            connect();
        }
        break;
    }
}

PadInput Input::poll() {
    if (!focused || suspended) return {};
    rumble(padMotorRunning());

    // Preserve taps that began and ended between two samples.
    const auto held = keys | std::exchange(pressedKeys, {});
    const auto tapped = std::exchange(pressedButtons, {});
    auto key = [&](Control control) {
        const auto code = controls.keys[control];
        return code > SDL_SCANCODE_UNKNOWN && code < SDL_SCANCODE_COUNT && held[code];
    };
    PadInput input;
    auto* controller = gamepad.get();
    for (std::size_t i = 0; i < controls.buttons.size(); ++i) {
        const auto button = controls.buttons[i];
        bool active = key(static_cast<Control>(i));
        if (controller && button >= 0 && button < SDL_GAMEPAD_BUTTON_COUNT) {
            const bool down = SDL_GetGamepadButton(controller, button);
            if (!down) blockedButtons.reset(button);
            active |= tapped[button] || (down && !blockedButtons[button]);
        }
        if (active) input.buttons |= buttons[i];
    }
    if (held[SDL_SCANCODE_RSHIFT] && controls.keys[ControlB] == SDL_SCANCODE_LSHIFT &&
        std::ranges::find(controls.keys, SDL_SCANCODE_RSHIFT) == controls.keys.end()) {
        input.buttons |= PadB;
    }
    if (controller) {
        auto axis = [&](SDL_GamepadAxis id) {
            const auto value = SDL_GetGamepadAxis(controller, id);
            if (blockedAxes[id]) {
                if (std::abs(value) > center) return 0.0f;
                blockedAxes.reset(id);
            }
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
    if (key(ControlL)) input.triggerL = 1;
    if (key(ControlR)) input.triggerR = 1;

    // A keyboard direction takes over the entire stick so drift on the other
    // axis cannot turn a straight walk into a diagonal. HSD handles radial caps.
    if (key(ControlStickLeft) || key(ControlStickRight) || key(ControlStickUp) || key(ControlStickDown)) {
        input.stickX = key(ControlStickRight) - key(ControlStickLeft);
        input.stickY = key(ControlStickUp) - key(ControlStickDown);
    }
    // Keep arrow keys as C-stick aliases only while both actions use their defaults.
    auto camera = [&](Control direction, Control arrow) {
        return key(direction) || (controls.keys[direction] == defaults.keys[direction] &&
                                  controls.keys[arrow] == defaults.keys[arrow] && key(arrow));
    };
    const bool left = camera(ControlCLeft, ControlLeft), right = camera(ControlCRight, ControlRight);
    const bool up = camera(ControlCUp, ControlUp), down = camera(ControlCDown, ControlDown);
    if (left || right || up || down) {
        input.cStickX = right - left;
        input.cStickY = up - down;
    }
    return input;
}

} // namespace awl
