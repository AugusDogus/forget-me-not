#include "button_pictures.h"
#include "hints.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_version.h>

#include <cassert>
#include <cstdint>
#include <string>

using namespace awl;

static bool alternateLayout;
extern "C" SDL_Keycode __real_SDL_GetKeyFromScancode(SDL_Scancode, SDL_Keymod, bool);
extern "C" SDL_Keycode __wrap_SDL_GetKeyFromScancode(SDL_Scancode code, SDL_Keymod mods, bool event) {
    if (alternateLayout && mods == SDL_KMOD_NONE && !event) {
        if (code == SDL_SCANCODE_W) return SDLK_Z;
        if (code == SDL_SCANCODE_A) return SDLK_Q;
        if (code == SDL_SCANCODE_Y) return SDLK_COMMA;
        if (code == SDL_SCANCODE_X) return 0xe9; // No accented E in the keycap font.
    }
    return __real_SDL_GetKeyFromScancode(code, mods, event);
}

namespace {
void checkPad(SDL_GamepadType type, std::array<std::string_view, 4> faces,
              std::string_view shoulder, std::string_view trigger, std::string_view start, bool adapter = false) {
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
                         SDL_GetGamepadStringForType(type) + "," +
                         (adapter ? "rightshoulder:b4,misc3:b5,misc4:b6,start:b7," : "");
    assert(SDL_SetGamepadMapping(id, mapping.c_str()));
    auto* pad = SDL_OpenGamepad(id);
    assert(pad && SDL_GetGamepadType(pad) == type);
    Controls controls;
    hints::update(controls, pad);
    assert(!hints::usingKeyboard() && hints::label(ControlStickUp).empty());
    assert(hints::rightTriggerLabel() == trigger);
    for (std::size_t i = 0; i < faces.size(); ++i) assert(hints::label(static_cast<Control>(i)) == faces[i]);
    assert(hints::buttonName(pad, SDL_GAMEPAD_BUTTON_EAST) == faces[1]);
    assert(hints::label(ControlR) == shoulder && hints::label(ControlStart) == start);
    if (adapter) {
        assert(hints::label(ControlZ) == "Z" && hints::label(ControlL) == "L");
        assert(hints::buttonName(pad, SDL_GAMEPAD_BUTTON_BACK) == "Z");
    }
    assert(controls.bindButton(ControlA, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
    assert(controls.bindButton(ControlY, SDL_GAMEPAD_BUTTON_DPAD_LEFT));
    hints::update(controls, pad);
    assert(hints::label(ControlA) == shoulder && hints::label(ControlR) == faces[0]);
    assert(hints::rightTriggerLabel() == trigger);
    assert(hints::label(ControlY) == "D-pad left");
    SDL_CloseGamepad(pad);
    assert(SDL_DetachVirtualJoystick(id));
}
} // namespace

int main() {
    assert(hints::label(ControlA).empty());
    assert(hints::buttonName(nullptr, SDL_GAMEPAD_BUTTON_SOUTH) == "South");
    assert(SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT, "0xface/0xcafe", SDL_HINT_OVERRIDE));
    assert(SDL_Init(SDL_INIT_GAMEPAD));
    checkPad(SDL_GAMEPAD_TYPE_XBOXONE, {"A", "B", "X", "Y"}, "RB", "RT", "Menu");
    checkPad(SDL_GAMEPAD_TYPE_PS5, {"Cross", "Circle", "Square", "Triangle"}, "R1", "R2", "Options");
    checkPad(SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO, {"B", "A", "Y", "X"}, "R", "ZR", "+");
#if SDL_VERSION_ATLEAST(3, 4, 0)
    checkPad(SDL_GAMEPAD_TYPE_GAMECUBE, {"A", "X", "B", "Y"}, "R", "R", "Start");
    checkPad(SDL_GAMEPAD_TYPE_GAMECUBE, {"A", "B", "X", "Y"}, "R", "R", "Start", true);
#endif
    Controls controls;
    hints::update(controls, nullptr);
    assert(hints::usingKeyboard() && hints::label(ControlStickUp) == "W");
    assert(hints::rightTriggerLabel() == "T");
    assert(hints::label(ControlA) == "Space" && hints::label(ControlB) == "Left Shift");
    assert(controls.bindKey(ControlA, SDL_SCANCODE_Y));
    assert(controls.bindKey(ControlR, SDL_SCANCODE_W));
    hints::update(controls, nullptr);
    assert(hints::rightTriggerLabel() == "W" && hints::label(ControlStickUp) == "T");
    assert(hints::label(ControlA) == "Y" && hints::label(ControlY) == "Space");
    using hints::Family;
    alternateLayout = true;
    hints::update(controls, nullptr);
    assert(hints::label(ControlA) == "," && hints::label(ControlX) == "X");
    assert(hints::label(ControlStickLeft) == "Q" && hints::rightTriggerLabel() == "Z");
    assert(controls.keys[ControlA] == SDL_SCANCODE_Y && controls.keys[ControlR] == SDL_SCANCODE_W);
    alternateLayout = false;
    hints::update(controls, nullptr);
    assert(hints::label(ControlA) == "Y" && hints::rightTriggerLabel() == "W");
    const auto* image = hints::picture(Family::Keyboard, "Space");
    assert(image && reinterpret_cast<std::uintptr_t>(image) % 32 == 0);
    assert(hints::picture(Family::PlayStation, "Square") != nullptr);
    assert(hints::picture(Family::Xbox, "A") != hints::picture(Family::Nintendo, "A"));
    assert(hints::picture(Family::Keyboard, "Space") == image);
    assert(hints::picture(Family::Keyboard, "?"));
    assert(!hints::picture(Family::Keyboard, ""));
    SDL_Quit();
}
