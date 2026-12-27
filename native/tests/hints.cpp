#include "button_pictures.h"
#include "hints.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>

#include <cassert>
#include <cstdint>
#include <string>

using namespace awl;

namespace {
void checkPad(SDL_GamepadType type, std::array<std::string_view, 4> faces,
              std::string_view shoulder, std::string_view start) {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "AWL labels";
    desc.vendor_id = 0xface;
    desc.product_id = 0xcafe;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1;
    const auto id = SDL_AttachVirtualJoystick(&desc);
    assert(id && SDL_IsJoystickVirtual(id));
    const auto mapping = std::string("*,AWL labels,a:b0,b:b1,x:b2,y:b3,type:") +
                         SDL_GetGamepadStringForType(type) + ",";
    assert(SDL_SetGamepadMapping(id, mapping.c_str()));
    auto* pad = SDL_OpenGamepad(id);
    assert(pad && SDL_GetGamepadType(pad) == type);
    Controls controls;
    hints::update(controls, pad);
    for (std::size_t i = 0; i < faces.size(); ++i) assert(hints::label(static_cast<Control>(i)) == faces[i]);
    assert(hints::label(ControlR) == shoulder && hints::label(ControlStart) == start);
    assert(controls.bindButton(ControlA, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
    assert(controls.bindButton(ControlY, SDL_GAMEPAD_BUTTON_DPAD_LEFT));
    hints::update(controls, pad);
    assert(hints::label(ControlA) == shoulder && hints::label(ControlR) == faces[0]);
    assert(hints::label(ControlY) == "D-pad left");
    SDL_CloseGamepad(pad);
    assert(SDL_DetachVirtualJoystick(id));
}
} // namespace

int main() {
    assert(hints::label(ControlA).empty());
    assert(SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT, "0xface/0xcafe", SDL_HINT_OVERRIDE));
    assert(SDL_Init(SDL_INIT_GAMEPAD));
    checkPad(SDL_GAMEPAD_TYPE_XBOXONE, {"A", "B", "X", "Y"}, "RB", "Menu");
    checkPad(SDL_GAMEPAD_TYPE_PS5, {"Cross", "Circle", "Square", "Triangle"}, "R1", "Options");
    checkPad(SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO, {"B", "A", "Y", "X"}, "R", "+");
    Controls controls;
    hints::update(controls, nullptr);
    assert(hints::label(ControlA) == "Space" && hints::label(ControlB) == "Left Shift");
    assert(controls.bindKey(ControlA, SDL_SCANCODE_Y));
    hints::update(controls, nullptr);
    assert(hints::label(ControlA) == "Y" && hints::label(ControlY) == "Space");
    using hints::Family;
    const auto* image = hints::picture(Family::Keyboard, "Space");
    assert(image && reinterpret_cast<std::uintptr_t>(image) % 32 == 0);
    assert(hints::picture(Family::PlayStation, "Square") != nullptr);
    assert(hints::picture(Family::Xbox, "A") != hints::picture(Family::Nintendo, "A"));
    assert(hints::picture(Family::Keyboard, "Space") == image);
    assert(!hints::picture(Family::Keyboard, ""));
    SDL_Quit();
}
