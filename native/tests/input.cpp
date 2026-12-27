#include "input.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>

#include <iostream>
#include <stdexcept>

namespace {
using namespace awl;

void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void key(Input& input, SDL_Scancode code, bool down = true) {
    SDL_Event event{};
    event.key.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.scancode = code;
    input.event(event);
}

void keyboard(Input& input) {
    key(input, SDL_SCANCODE_W);
    key(input, SDL_SCANCODE_A);
    key(input, SDL_SCANCODE_LSHIFT);
    key(input, SDL_SCANCODE_RSHIFT);
    key(input, SDL_SCANCODE_LSHIFT, false);
    auto pad = input.poll();
    check(pad.stickX == -1 && pad.stickY == 1 && pad.buttons == PadB, "Diagonal run failed");
    key(input, SDL_SCANCODE_D);
    key(input, SDL_SCANCODE_S);
    key(input, SDL_SCANCODE_RSHIFT, false);
    check(input.poll() == PadInput{}, "Opposite keys should cancel");

    key(input, SDL_SCANCODE_DOWN);
    key(input, SDL_SCANCODE_Q);
    pad = input.poll();
    check(pad.buttons == PadDown && pad.cStickY == -1 && pad.cStickX == -1,
          "Camera or title selection input missing");
    key(input, SDL_SCANCODE_DOWN, false);
    key(input, SDL_SCANCODE_SPACE);
    key(input, SDL_SCANCODE_RETURN);
    key(input, SDL_SCANCODE_R);
    key(input, SDL_SCANCODE_X);
    key(input, SDL_SCANCODE_Y);
    key(input, SDL_SCANCODE_F);
    pad = input.poll();
    check(pad.buttons == (PadA | PadStart | PadL | PadX | PadY | PadZ) &&
              pad.triggerL == 1 && pad.triggerR == 0,
          "Wrong keyboard action bindings");
    key(input, SDL_SCANCODE_R, false);
    key(input, SDL_SCANCODE_T);
    pad = input.poll();
    check(pad.buttons == (PadA | PadStart | PadR | PadX | PadY | PadZ) &&
              pad.triggerL == 0 && pad.triggerR == 1,
          "Keyboard right shoulder did not fully press the right trigger");
    SDL_Event lost{};
    lost.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    input.event(lost);
    check(input.poll() == PadInput{}, "Keys stayed held after losing focus");
}

void pump(Input& input) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        input.event(event);
    }
}

void gamepads() {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.vendor_id = 0xface;
    desc.product_id = 0xcafe;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1;
    desc.name = "AWL input test";
    const auto first = SDL_AttachVirtualJoystick(&desc);
    check(first != 0, "Cannot attach virtual controller");
    Input input;
    auto* pad = SDL_GetJoystickFromID(first);
    check(pad, "Controller present at startup was not opened");
    check(SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, SDL_JOYSTICK_AXIS_MIN) &&
              SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTY, SDL_JOYSTICK_AXIS_MAX) &&
              SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, SDL_JOYSTICK_AXIS_MAX) &&
              SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, SDL_JOYSTICK_AXIS_MIN) &&
              SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_JOYSTICK_AXIS_MIN) &&
              SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_JOYSTICK_AXIS_MAX) &&
              SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_SOUTH, true),
          "Cannot set virtual controls");
    pump(input);
    auto state = input.poll();
    check(state.stickX == -1 && state.stickY == -1 && state.cStickX == 1 && state.cStickY == 1,
          "Gamepad axis sign or range incorrect");
    check(state.triggerL == 0 && state.triggerR == 1 && state.buttons == PadA,
          "Wrong trigger or face button mapping");
    check(SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true),
          "Cannot press virtual left shoulder");
    pump(input);
    state = input.poll();
    check(state.triggerL == 0 && state.triggerR == 1 && state.buttons == (PadA | PadL),
          "Gamepad shoulder affected analog triggers");
    check(SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false),
          "Cannot release virtual left shoulder");
    pump(input);
    key(input, SDL_SCANCODE_W);
    state = input.poll();
    check(state.stickX == 0 && state.stickY == 1 && state.buttons == PadA,
          "Keyboard and controller state interfered");
    key(input, SDL_SCANCODE_W, false);
    check(SDL_DetachVirtualJoystick(first), "Cannot disconnect controller");
    pump(input);
    check(input.poll() == PadInput{}, "Disconnect left a controller button pressed");
    const auto second = SDL_AttachVirtualJoystick(&desc);
    pump(input);
    pad = SDL_GetJoystickFromID(second);
    check(pad && SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP, true),
          "Hot-plugged controller was not opened");
    pump(input);
    check(input.poll().buttons == PadUp, "Hot-plugged D-pad state missing");
    check(SDL_DetachVirtualJoystick(second), "Cannot detach second controller");
    pump(input);
    keyboard(input);
}
} // namespace

int main() {
    try {
        SDL_SetHint(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT, "0xface/0xcafe");
        check(SDL_Init(SDL_INIT_GAMEPAD), "Cannot initialize SDL gamepads");
        gamepads();
        SDL_Quit();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Input test failed. " << error.what() << " " << SDL_GetError() << '\n';
        SDL_Quit();
        return 1;
    }
}
