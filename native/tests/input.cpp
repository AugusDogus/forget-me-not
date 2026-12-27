#include "gamepad_layout.h"
#include "input.h"
#include "dolphin/pad.h"
#include "hsd/Controller.h"
#include "sdk/vi.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>

#include <iostream>
#include <stdexcept>

extern "C" {
void HSD_PadReset();
void HSD_PadRumbleRemoveAll();
s32 HSD_PadRumbleAdd(u8, s32, s32, u8, void*);
}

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
    key(input, SDL_SCANCODE_SPACE);
    key(input, SDL_SCANCODE_SPACE, false);
    check(input.poll().buttons == PadA && input.poll() == PadInput{},
          "A short keyboard tap should reach exactly one sample");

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
    key(input, SDL_SCANCODE_SPACE);
    check(input.poll() == PadInput{}, "Background window accepted a key press");
    SDL_Event gained{};
    gained.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
    input.event(gained);
    check(input.poll() == PadInput{}, "Background key press reached the game after switching back");
}

void remappedKeyboard(Input& input) {
    Controls controls;
    check(controls.bindKey(ControlL, SDL_SCANCODE_W) &&
          controls.bindKey(ControlA, SDL_SCANCODE_LSHIFT) &&
          controls.bindKey(ControlCUp, SDL_SCANCODE_RSHIFT), "Cannot rebind keyboard controls");
    input.configure(controls);
    key(input, SDL_SCANCODE_R);
    key(input, SDL_SCANCODE_SPACE);
    key(input, SDL_SCANCODE_RSHIFT);
    auto state = input.poll();
    check(state.stickY == 1 && state.triggerL == 0 && state.cStickY == 1 && state.buttons == PadB,
          "Remapped walk, B or C stick was overridden by the defaults");
    key(input, SDL_SCANCODE_R, false);
    key(input, SDL_SCANCODE_SPACE, false);
    key(input, SDL_SCANCODE_RSHIFT, false);
    key(input, SDL_SCANCODE_W);
    key(input, SDL_SCANCODE_UP);
    state = input.poll();
    check(state.triggerL == 1 && state.stickY == 0 && state.cStickY == 0 &&
          state.buttons == (PadL | PadUp), "A remapped key leaked into its old action");
    input.suspend(true);
    key(input, SDL_SCANCODE_LSHIFT);
    check(input.poll() == PadInput{}, "Menu keys reached the game while suspended");
    input.configure({});
    input.suspend(false);
    SDL_Event repeat{};
    repeat.key.type = SDL_EVENT_KEY_DOWN;
    repeat.key.scancode = SDL_SCANCODE_LSHIFT;
    repeat.key.repeat = true;
    input.event(repeat);
    check(input.poll() == PadInput{}, "Closing the menu leaked a held key into play");
    key(input, SDL_SCANCODE_LSHIFT);
    check(input.poll().buttons == PadB, "Fresh key press did not use restored defaults");
    key(input, SDL_SCANCODE_LSHIFT, false);
}

void pump(Input& input) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        input.event(event);
    }
}

struct Motor {
    Uint16 low{}, high{};
    static bool SDLCALL rumble(void* user, Uint16 low, Uint16 high) {
        auto& motor = *static_cast<Motor*>(user);
        motor.low = low;
        motor.high = high;
        return true;
    }
};

void vibration(Input& input, const Motor& motor) {
    PadSample queue[4]{};
    RumbleEntry entries[2]{};
    HSD_PadInit(4, queue, 2, entries);
    vi::configure({.input = [&](u32) { return input.poll(); }, .frame = {}});
    struct Command { u16 op : 3; u16 frames : 13; };
    Command pulse[] = {{1, 2}, {2, 1}, {1, 1}, {0, 0}};
    check(HSD_PadRumbleAdd(1, 1, -2, 0, pulse), "Could not queue port two rumble");
    HSD_PadRenewStatus();
    check(!motor.low && !motor.high, "Port two vibrated the port one gamepad");
    check(HSD_PadRumbleAdd(0, 2, -2, 0, pulse), "Could not queue port one rumble");
    HSD_PadRenewStatus();
    check(motor.low && motor.high, "Game rumble did not reach the SDL gamepad");
    HSD_PadRenewStatus();
    check(motor.low && motor.high, "Game rumble ended one frame early");
    HSD_PadRenewStatus();
    check(!motor.low && !motor.high, "Motor off did not stop SDL rumble");
    HSD_PadRenewStatus();
    check(motor.low && motor.high, "Second motor pulse did not restart SDL rumble");
    HSD_PadRenewStatus();
    check(!motor.low && !motor.high, "End of rumble script left the motor running");
    check(HSD_PadRumbleAdd(0, 3, -2, 0, pulse), "Could not queue another pulse");
    HSD_PadRenewStatus();
    check(motor.low && motor.high, "New rumble script did not start");
    HSD_PadRumbleRemoveAll();
    HSD_PadRenewStatus();
    check(!motor.low && !motor.high, "Canceling rumble left the motor running");
    PADControlMotor(0, PAD_MOTOR_RUMBLE);
    input.poll();
    check(motor.low && motor.high, "Direct motor command did not start rumble");
    input.configure({.rumble = 50});
    check(motor.low == SDL_MAX_UINT16 / 2 && motor.high == motor.low,
          "Rumble strength did not update during an active pulse");
    input.configure({.rumble = 0});
    input.poll();
    check(!motor.low && !motor.high, "Disabling rumble left the motor running");
    input.configure({});
    input.poll();
    check(motor.low == SDL_MAX_UINT16, "Default rumble strength was not restored");
    input.suspend(true);
    check(!motor.low && !motor.high, "Opening options left the motor running");
    input.poll();
    check(!motor.low && !motor.high, "Menu polling restarted a suspended motor");
    input.suspend(false);
    input.poll();
    check(motor.low && motor.high, "Leaving options did not resume an active motor command");
    SDL_Event focus{};
    focus.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    input.event(focus);
    check(!motor.low && !motor.high, "Losing focus left the motor running");
    check(input.poll() == PadInput{}, "Background window accepted gamepad input");
    check(!motor.low && !motor.high, "A background window restarted rumble");
    focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
    input.event(focus);
    input.poll();
    check(motor.low && motor.high, "Focus gain did not resume an active motor command");
    PADControlMotor(0, PAD_MOTOR_STOP_HARD);
    input.poll();
    check(!motor.low && !motor.high, "Hard stop left the motor running");
    HSD_PadReset();
    vi::configure({});
}

#if SDL_VERSION_ATLEAST(3, 4, 0)
void cubeAdapter(Input& input, SDL_VirtualJoystickDesc desc) {
    const auto standard = SDL_AttachVirtualJoystick(&desc);
    pump(input);
    auto* other = SDL_GetJoystickFromID(standard);
    check(other && !GamepadLayout(SDL_GetGamepadFromID(standard)).cubeAdapter(),
          "Cannot open the standard gamepad alongside the GameCube adapter");
    desc.name = "AWL GameCube adapter";
    desc.nbuttons = 12;
    const auto id = SDL_AttachVirtualJoystick(&desc);
    // Match SDL's GameCube adapter mapping, including the independent L/R clicks.
    check(id && SDL_SetGamepadMapping(id, "*,*,type:gamecube,a:b0,b:b2,x:b1,y:b3,dpleft:b4,dpright:b5,"
                                          "dpdown:b6,dpup:b7,start:b8,rightshoulder:b9,misc4:b10,misc3:b11,"
                                          "leftx:a0,lefty:a1~,rightx:a2,righty:a3~,lefttrigger:a4,righttrigger:a5,"),
          "Cannot attach a virtual GameCube adapter");
    pump(input);
    auto* pad = SDL_GetGamepadFromID(id);
    const GamepadLayout layout(pad);
    check(layout.cubeAdapter(), "GameCube adapter was not recognized");
    for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; ++i) {
        const auto button = static_cast<SDL_GamepadButton>(i);
        check(layout.logical(layout.physical(button)) == button &&
              layout.physical(layout.logical(button)) == button,
              "GameCube adapter bindings must round trip");
    }
    auto* device = SDL_GetGamepadJoystick(pad);
    auto press = [&](int button, bool down) {
        check(SDL_SetJoystickVirtualButton(device, button, down), "Cannot change GameCube button");
        pump(input);
    };
    auto tap = [&](int button, PadButton expected) {
        press(button, true);
        press(button, false);
        check(input.poll().buttons == expected && input.poll().buttons == 0,
              "A GameCube tap did not reach the correct action exactly once");
    };
    tap(11, PadL);
    check(input.activeGamepad() == pad, "The L click did not select the GameCube controller");
    tap(10, PadR);
    tap(9, PadZ);
    tap(1, PadB);
    tap(2, PadX);
    check(SDL_SetJoystickVirtualAxis(device, 4, SDL_JOYSTICK_AXIS_MAX) &&
          SDL_SetJoystickVirtualAxis(device, 5, SDL_JOYSTICK_AXIS_MIN),
          "Cannot set GameCube trigger travel");
    press(10, true);
    input.poll();
    const auto held = input.poll();
    check(held.buttons == PadR && held.triggerL == 1 && held.triggerR == 0,
          "Digital GameCube clicks and analog pressure interfered");
    input.suspend(true);
    input.resumeFromMenu(true);
    const auto resumed = input.poll();
    check(!resumed.buttons && resumed.triggerL == 0 && resumed.triggerR == 0,
          "A held GameCube click or trigger leaked out of the menu");
    press(10, false);
    tap(10, PadR);
    Controls controls;
    check(controls.bindButton(ControlA, layout.logical(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) &&
          controls.buttons[ControlA] == SDL_GAMEPAD_BUTTON_BACK, "Z was not saved as portable Back");
    input.configure(controls);
    tap(9, PadA);
    tap(0, PadZ);
    check(SDL_SetJoystickVirtualButton(other, SDL_GAMEPAD_BUTTON_BACK, true),
          "Cannot press Back on the standard controller");
    pump(input);
    check(input.activeGamepad() == SDL_GetGamepadFromID(standard) && input.poll().buttons == PadA,
          "The GameCube binding did not carry over to the standard controller");
    tap(11, PadL);
    input.configure({});

    // The Switch 2 GameCube pad has an extra left shoulder. Keep it bindable.
    check(SDL_SetGamepadMapping(id, "*,*,type:gamecube,rightshoulder:b9,misc4:b10,misc3:b11,leftshoulder:b8,") &&
          GamepadLayout(pad).logical(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) == SDL_GAMEPAD_BUTTON_MISC3,
          "The extra GameCube shoulder collided with the left trigger click");
    check(SDL_SetGamepadMapping(id, "*,*,type:gamecube,rightshoulder:b9,misc4:b10,misc3:b11,back:b8,") &&
          !GamepadLayout(pad).cubeAdapter(), "A GameCube pad with Back used the adapter layout");
    check(SDL_SetGamepadMapping(id, "*,*,type:gamecube,rightshoulder:b9,leftshoulder:b8,") &&
          !GamepadLayout(pad).cubeAdapter(), "A GameCube pad without clicks used the adapter layout");
    check(SDL_SetGamepadMapping(id, "*,*,type:standard,rightshoulder:b9,misc4:b10,misc3:b11,") &&
          !GamepadLayout(pad).cubeAdapter(), "A standard pad with extra buttons used the adapter layout");
    check(SDL_DetachVirtualJoystick(id) && SDL_DetachVirtualJoystick(standard),
          "Cannot disconnect GameCube adapter or standard controller");
    pump(input);
}
#endif

void gamepads() {
    Motor motor, otherMotor;
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.vendor_id = 0xface;
    desc.product_id = 0xcafe;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1;
    desc.name = "AWL input test";
    desc.Rumble = Motor::rumble;
    desc.userdata = &motor;
    const auto first = SDL_AttachVirtualJoystick(&desc);
    check(first != 0, "Cannot attach virtual controller");
    Input input;
    auto* pad = SDL_GetJoystickFromID(first);
    check(pad, "Controller present at startup was not opened");
    check(!input.activeGamepad(), "An idle controller claimed the controls at startup");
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
    check(input.activeGamepad() == SDL_GetGamepadFromID(first), "The active controller was not identified");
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
    check(!input.activeGamepad(), "A held controller button overrode a fresh keyboard action");
    check(state.stickX == 0 && state.stickY == 1 && state.buttons == PadA,
          "Keyboard and controller state interfered");
    key(input, SDL_SCANCODE_W, false);
    Controls controls;
    check(controls.bindButton(ControlA, SDL_GAMEPAD_BUTTON_NORTH), "Cannot rebind A");
    input.configure(controls);
    check(input.poll().buttons == PadY, "Controller did not apply the swapped buttons");
    input.suspend(true);
    check(input.poll() == PadInput{}, "Suspended controller was not neutral");
    input.suspend(false);
    check(input.poll() == PadInput{}, "Held buttons, sticks or triggers leaked from options");
    check(SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_SOUTH, false) &&
          SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, 0),
          "Cannot release virtual controls");
    pump(input);
    check(input.poll() == PadInput{}, "Releasing controls after options caused an action");
    check(SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_SOUTH, true) &&
          SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, SDL_JOYSTICK_AXIS_MAX),
          "Cannot reactivate virtual controls");
    pump(input);
    check(SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_SOUTH, false),
          "Cannot release a short controller tap");
    pump(input);
    state = input.poll();
    check(state.stickX == 1 && state.buttons == PadY && input.poll().buttons == 0,
          "A short controller tap should reach exactly one sample after resuming");
    input.configure({});
    check(SDL_IsJoystickVirtual(first), "Refusing to test rumble on a physical device");
    vibration(input, motor);
    check(SDL_DetachVirtualJoystick(first), "Cannot disconnect controller");
    pump(input);
    check(!input.activeGamepad() && input.takeGamepadLoss() && !input.takeGamepadLoss(),
          "Losing the active controller must pause play exactly once");
    check(input.poll() == PadInput{}, "Disconnect left a controller button pressed");
    const auto second = SDL_AttachVirtualJoystick(&desc);
    pump(input);
    pad = SDL_GetJoystickFromID(second);
    check(pad && SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP, true),
          "Hot-plugged controller was not opened");
    pump(input);
    check(input.poll().buttons == PadUp, "Hot-plugged D-pad state missing");
    check(SDL_IsJoystickVirtual(second), "Refusing to test rumble on a physical device");
    vibration(input, motor);
    // A handheld has a built-in controller that stays connected when docked.
    PADControlMotor(0, PAD_MOTOR_RUMBLE);
    input.poll();
    check(motor.low && motor.high, "The original controller did not start vibrating");
    desc.userdata = &otherMotor;
    const auto external = SDL_AttachVirtualJoystick(&desc);
    pump(input);
    auto* dock = SDL_GetJoystickFromID(external);
    check(dock && SDL_SetJoystickVirtualButton(dock, SDL_GAMEPAD_BUTTON_SOUTH, true),
          "External controller was ignored while the built-in controller was connected");
    pump(input);
    check(input.poll().buttons == PadA, "Pressing the external controller did not take over");
    check(!motor.low && !motor.high && otherMotor.low && otherMotor.high,
          "Rumble did not follow the active controller");
    check(SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, 500), "Cannot simulate idle drift");
    pump(input);
    check(input.activeGamepad() == SDL_GetGamepadFromID(external), "Drift changed the active input hints");
    check(input.poll().buttons == PadA, "Idle drift on the built-in controller took over gameplay");
    key(input, SDL_SCANCODE_F12);
    key(input, SDL_SCANCODE_F12, false);
    const auto idle = SDL_AttachVirtualJoystick(&desc);
    pump(input);
    auto* spare = SDL_GetJoystickFromID(idle);
    check(spare && SDL_SetJoystickVirtualButton(spare, SDL_GAMEPAD_BUTTON_LEFT_STICK, true),
          "Cannot press an unbound button on the idle controller");
    pump(input);
    check(SDL_DetachVirtualJoystick(idle), "Cannot detach an idle controller");
    pump(input);
    check(input.activeGamepad() == SDL_GetGamepadFromID(external) && !input.takeGamepadLoss(),
          "An unbound input or idle controller disconnect changed the active device");
    check(SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, SDL_JOYSTICK_AXIS_MAX),
          "Cannot move the built-in controller's stick");
    pump(input);
    state = input.poll();
    check(input.activeGamepad() == SDL_GetGamepadFromID(second), "A deliberate movement did not change hints");
    check(state.buttons == PadUp && state.stickX == 1 && !otherMotor.low && motor.low,
          "Deliberate stick movement did not restore the built-in controller");
    check(SDL_SetJoystickVirtualButton(dock, SDL_GAMEPAD_BUTTON_SOUTH, false) &&
          SDL_SetJoystickVirtualButton(dock, SDL_GAMEPAD_BUTTON_EAST, true),
          "Cannot switch back to the external controller");
    pump(input);
    PADControlMotor(0, PAD_MOTOR_STOP_HARD);
    check(input.poll().buttons == PadB && !otherMotor.low && !motor.low,
          "Controller state was mixed across devices");
    check(SDL_DetachVirtualJoystick(external), "Cannot detach the external controller");
    pump(input);
    check(input.takeGamepadLoss() && !input.activeGamepad(),
          "A connected fallback suppressed the active controller disconnect");
    check(input.poll().buttons == PadUp, "Disconnecting the active controller lost the fallback");
    input.suspend(true);
    check(SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_START, true), "Cannot resume with Start");
    pump(input);
    input.resumeFromMenu(true);
    check(input.activeGamepad() == SDL_GetGamepadFromID(second) && input.poll() == PadInput{},
          "Resuming with Start did not select the replacement controller or leaked a button");
    check(SDL_DetachVirtualJoystick(second), "Cannot detach second controller");
    pump(input);
    check(input.takeGamepadLoss(), "Losing the controller that resumed play did not pause again");

    for (bool replay : {false, true}) {
        const auto id = SDL_AttachVirtualJoystick(&desc);
        pump(input);
        auto* device = SDL_GetJoystickFromID(id);
        check(device && SDL_IsJoystickVirtual(id), "Cannot connect the replacement gamepad");
        input.suspend(replay);
        check(SDL_SetJoystickVirtualButton(device, SDL_GAMEPAD_BUTTON_WEST, true), "Cannot press West");
        pump(input);
        if (!replay) {
            key(input, SDL_SCANCODE_W);
            key(input, SDL_SCANCODE_W, false);
        }
        check(!input.activeGamepad(), "A controller displaced the keyboard or claimed a replay");
        check(SDL_DetachVirtualJoystick(id), "Cannot disconnect the replacement gamepad");
        pump(input);
        check(!input.takeGamepadLoss(), "Disconnect interrupted keyboard play or a replay");
        input.suspend(false);
        input.poll();
    }
    keyboard(input);
    remappedKeyboard(input);
#if SDL_VERSION_ATLEAST(3, 4, 0)
    cubeAdapter(input, desc);
#endif
}
} // namespace

int main() {
    try {
        check(SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT, "0xface/0xcafe",
                                      SDL_HINT_OVERRIDE), "Cannot isolate virtual gamepads");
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
