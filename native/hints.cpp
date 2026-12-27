#include "hints.h"

#include "button_pictures.h"
#include "game/SlotDisplay.h"
#include "gamepad_layout.h"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_version.h>

#include <string>

extern "C" {
Agc* GetOperationGuideGraphics();
extern AgcHeader* rucksackHeader;
}

namespace awl::hints {
namespace {
Family current = Family::Keyboard;
std::array<std::string, ControlCLeft> labels;
std::array<const void*, 4> buttons;

Family style(SDL_GamepadType type) {
    switch (type) {
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5: return Family::PlayStation;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return Family::Nintendo;
#if SDL_VERSION_ATLEAST(3, 4, 0)
    case SDL_GAMEPAD_TYPE_GAMECUBE: return Family::GameCube;
#endif
    case SDL_GAMEPAD_TYPE_XBOX360:
    case SDL_GAMEPAD_TYPE_XBOXONE: return Family::Xbox;
    default: return Family::Generic;
    }
}

std::string_view padLabel(SDL_Gamepad* pad, SDL_GamepadType type, const GamepadLayout& layout,
                          SDL_GamepadButton logical) {
    const auto button = layout.physical(logical);
    if (layout.cubeAdapter()) {
        if (button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) return "Z";
        if (button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) return "ZL";
        if (button == SDL_GAMEPAD_BUTTON_MISC3) return "L";
        if (button == SDL_GAMEPAD_BUTTON_MISC4) return "R";
    }
    // SDL's mapping strings name positions. Query the actual printed face.
    switch (pad ? SDL_GetGamepadButtonLabel(pad, button) : SDL_GAMEPAD_BUTTON_LABEL_UNKNOWN) {
    case SDL_GAMEPAD_BUTTON_LABEL_A: return "A";
    case SDL_GAMEPAD_BUTTON_LABEL_B: return "B";
    case SDL_GAMEPAD_BUTTON_LABEL_X: return "X";
    case SDL_GAMEPAD_BUTTON_LABEL_Y: return "Y";
    case SDL_GAMEPAD_BUTTON_LABEL_CROSS: return "Cross";
    case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE: return "Circle";
    case SDL_GAMEPAD_BUTTON_LABEL_SQUARE: return "Square";
    case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE: return "Triangle";
    default: break;
    }
    const bool sony = style(type) == Family::PlayStation;
    const bool nintendo = style(type) == Family::Nintendo;
    const bool cube = style(type) == Family::GameCube;
    switch (button) {
    case SDL_GAMEPAD_BUTTON_SOUTH: return "South";
    case SDL_GAMEPAD_BUTTON_EAST: return "East";
    case SDL_GAMEPAD_BUTTON_WEST: return "West";
    case SDL_GAMEPAD_BUTTON_NORTH: return "North";
    case SDL_GAMEPAD_BUTTON_START:
        if (type == SDL_GAMEPAD_TYPE_XBOXONE) return "Menu";
        if (type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5) return "Options";
        return nintendo ? "+" : "Start";
    case SDL_GAMEPAD_BUTTON_BACK:
        if (type == SDL_GAMEPAD_TYPE_XBOXONE) return "View";
        if (type == SDL_GAMEPAD_TYPE_PS5) return "Create";
        if (type == SDL_GAMEPAD_TYPE_PS4) return "Share";
        return nintendo ? "-" : sony ? "Select" : "Back";
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
        if (!pad) return "Left shoulder";
        return sony ? "L1" : nintendo || cube ? "L" : "LB";
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
        if (!pad) return "Right shoulder";
        return sony ? "R1" : nintendo || cube ? "R" : "RB";
    case SDL_GAMEPAD_BUTTON_LEFT_STICK: return pad ? "L3" : "Left stick";
    case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return pad ? "R3" : "Right stick";
    case SDL_GAMEPAD_BUTTON_DPAD_UP: return "D-pad up";
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return "D-pad down";
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return "D-pad left";
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return "D-pad right";
    case SDL_GAMEPAD_BUTTON_RIGHT_PADDLE1: return "R4";
    case SDL_GAMEPAD_BUTTON_LEFT_PADDLE1: return "L4";
    case SDL_GAMEPAD_BUTTON_RIGHT_PADDLE2: return "R5";
    case SDL_GAMEPAD_BUTTON_LEFT_PADDLE2: return "L5";
    case SDL_GAMEPAD_BUTTON_TOUCHPAD: return "Touchpad";
    default:
        if (const char* name = SDL_GetGamepadStringForButton(button)) return name;
        return {};
    }
}

bool bind(AgcQuadData& quad, Control control, int x, int y) {
    const void* data = buttons[control];
    if (!data) return false;
    quad.left = x - 16;
    quad.right = x + 16;
    quad.top = y - 16;
    quad.bottom = y + 16;
    quad.u0 = quad.v0 = 0;
    quad.u1 = quad.v1 = 1;
    GXTexObj texture;
    GXInitTexObj(&texture, const_cast<void*>(data), size, size, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&texture, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&texture, GX_TEXMAP0);
    return true;
}
} // namespace

std::string_view keyName(SDL_Scancode code) {
    // Keep physical bindings portable. Only their legends follow the active
    // keyboard layout, and both the keycaps and menu need printable ASCII.
    const auto key = SDL_GetKeyFromScancode(code, SDL_KMOD_NONE, false);
    if (key >= '!' && key <= '~') {
        const std::string_view name = SDL_GetKeyName(key);
        if (name.size() == 1) return name;
    }
    return SDL_GetScancodeName(code);
}

std::string_view buttonName(SDL_Gamepad* pad, SDL_GamepadButton button) {
    return padLabel(pad, pad ? SDL_GetGamepadType(pad) : SDL_GAMEPAD_TYPE_UNKNOWN, GamepadLayout(pad), button);
}

void update(const Controls& controls, SDL_Gamepad* pad) {
    const auto type = pad ? SDL_GetGamepadType(pad) : SDL_GAMEPAD_TYPE_UNKNOWN;
    const auto family = pad ? style(type) : Family::Keyboard;
    const GamepadLayout layout(pad);
    for (std::size_t i = 0; i < labels.size(); ++i) {
        std::string_view name;
        if (!pad) name = keyName(controls.keys[i]);
        else if (i < controls.buttons.size()) name = padLabel(pad, type, layout, controls.buttons[i]);
        if (family == current && labels[i] == name) continue;
        labels[i] = name;
        if (i < buttons.size()) buttons[i] = picture(family, name);
    }
    current = family;
}

bool usingKeyboard() { return current == Family::Keyboard; }

std::string_view label(Control control) {
    return control < labels.size() ? std::string_view(labels[control]) : std::string_view{};
}

// The alarm reads analog pressure. Only the keyboard sends both the
// remappable shoulder button and the trigger axis from a single binding.
std::string_view rightTriggerLabel() {
    switch (current) {
    case Family::Keyboard: return label(ControlR);
    case Family::PlayStation: return "R2";
    case Family::Nintendo: return "ZR";
    case Family::GameCube: return "R";
    default: return "RT";
    }
}

// The original actions cover the letters on the controller. Give each one
// a column above its keycap, leaving room for the pulsing words on A and B.
extern "C" void AwlPositionGuideActions(SlotDisplay::Screen* guide) {
    if (labels[ControlA].empty()) return;
    constexpr Point positions[] = {{167, -177}, {107, -177}, {271, -178}, {231, -177}};
    for (unsigned i = 0; i < buttons.size(); ++i) {
        auto& button = guide->buttons[i];
        const auto* frame = guide->resource->FrameAt(0, i, 0);
        button.group.position.x = positions[i].x - frame->x;
        button.group.position.y = -146 - frame->y;
        if (guide->slots[i]) {
            auto& action = guide->icons[i].group.position;
            action.x = positions[i].x;
            action.y = positions[i].y;
        }
    }
    guide->border.scale.x = 1.66f;
    guide->border.group.position.x = -15;
    // The separator is part of the border texture. At this scale its new
    // centre lies 13 pixels left of the original, so move all three labels.
    guide->clock.periodLabel.position.x = 153;
    guide->clock.hourLabel.position.x = 193;
    guide->clock.minuteLabel.position.x = 233;
    if (guide->showSelection) {
        guide->selectionButton.group.position.x = -78;
        guide->selectionBorder.group.position.x = -78;
        if (guide->selection) guide->selectionIcon.group.position.x = 22;
    }
}

extern "C" bool AwlBindButtonPicture(Agc* atlas, const AgcQuadData* entry, AgcQuadData* output) {
    if (labels[ControlA].empty() || !atlas->header) return false;
    if (atlas == GetOperationGuideGraphics()) {
        // Root zero also holds the stick. Root one contains the command art.
        if (!atlas->header->rootCount || atlas->RootAt(0)->groupCount < 4) return false;
        for (unsigned i = 0; i < buttons.size(); ++i) {
            if (entry == atlas->QuadAt(0, i, 0, 0)) {
                *output = *entry;
                return bind(*output, static_cast<Control>(i), 0, 0);
            }
        }
    } else if (atlas->header == rucksackHeader && atlas->header->rootCount > 4 &&
               atlas->RootAt(4)->groupCount >= 2) {
        // Town Map and Help each have a second quad containing the caption.
        for (unsigned i = 0; i < 2; ++i) {
            if (entry == atlas->QuadAt(4, i, 0, 0)) {
                *output = *entry;
                return bind(*output, i ? ControlY : ControlX, i ? 0 : 10, i ? -8 : -11);
            }
        }
    }
    return false;
}
} // namespace awl::hints
