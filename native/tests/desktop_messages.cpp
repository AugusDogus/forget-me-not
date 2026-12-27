#include "data/desktop_messages.h"
#include "disc.h"
#include "game/Message.h"
#include "hints.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>

#include <algorithm>
#include <array>
#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void check(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

struct Prompt {
    std::vector<u8> commands;
    std::string text;
};

Prompt readPrompt(const u8* text, std::size_t limit) {
    Message reader;
    Prompt result;
    unsigned columns = 0;
    for (std::size_t i = 0; i < limit;) {
        const u8* token = text + i;
        const auto length = reader.Length(token);
        check(length <= limit - i, "Truncated prompt token");
        if (*token == 0) return result;
        if (*token == 1) {
            columns = 0;
            result.text += '\n';
        }
        if (*token == 2 || *token == 0x29 || (*token & 0xf0) == 0x80) {
            check(++columns <= 21, "Prompt exceeds the dialogue width");
        }
        if (*token == 2) {
            result.text += ' ';
        } else if ((*token & 0xf0) == 0x80) {
            const auto glyph = ((*token & 15) << 8) + token[1];
            if (glyph <= 9) result.text += '0' + glyph;
            else if (glyph == 10) result.text += '-';
            else if (glyph >= 11 && glyph <= 36) result.text += 'A' + glyph - 11;
            else if (glyph >= 216 && glyph <= 241) result.text += 'a' + glyph - 216;
            else if (glyph == 200) result.text += '.';
            else if (glyph == 210) result.text += '/';
            else if (glyph == 262) result.text += ':';
            else result.text += '?';
        } else {
            result.commands.insert(result.commands.end(), token, token + length);
        }
        i += length;
    }
    throw std::runtime_error("Unterminated prompt");
}

awl::Bytes entryAt(awl::Bytes bank, u32 index) {
    check(index < awl::be32(bank, 4), "Missing message entry");
    const auto offset = awl::be32(bank, 8 + 4 * index);
    const auto end = index + 1 == awl::be32(bank, 4) ? bank.size() : awl::be32(bank, 12 + 4 * index);
    return awl::slice(bank, offset, end - offset);
}

void checkControls(const awl::Disc& disc) {
    awl::Controls controls;
    const auto clock = entryAt(disc.file("console.mes"), 240);
    awl::setDesktopMessages(true);
    check(awl::desktopMessage(41, 240, clock.data()) == clock.data(), "Missing bindings changed the clock");
    awl::hints::update(controls, nullptr);
    auto checkBank = [&](u8 bank, const char* path, std::initializer_list<u32> prompts,
                         std::string_view expected = "Space") {
        const auto archive = disc.file(path);
        for (auto index : prompts) {
            const auto entry = entryAt(archive, index);
            awl::setDesktopMessages(false);
            check(awl::desktopMessage(bank, index, entry.data()) == entry.data(), "Controls leaked into replay mode");
            awl::setDesktopMessages(true);
            const auto* text = awl::desktopMessage(bank, index, entry.data());
            const auto prompt = readPrompt(text, entry.size());
            check(prompt.commands == readPrompt(entry.data(), entry.size()).commands,
                  "Button prompt changed line breaks, style, arguments or playback");
            check(prompt.text.find("Button") == std::string::npos && prompt.text.find("button") == std::string::npos,
                  "Unmapped button prompt");
            check(prompt.text.find(expected) != std::string::npos && prompt.text.find("the Space") == std::string::npos,
                  "Missing or incorrectly phrased keyboard prompt");
            if (bank == 52 && index == 27) {
                check(prompt.text == "Move the cursor\nwith W A S D\nor the arrow keys.\n"
                                     "Hold L Shift to\nmove it faster.\nSpace to decide.",
                      "Board tutorial did not use the movement, speed and selection keys");
            }
        }
    };
    checkBank(3, "carter.mes", {2, 167});
    checkBank(6, "ebony.mes", {70, 71}, "GBA links do not\nwork on desktop.\nL Shift cancels.");
    checkBank(8, "flora.mes", {4});
    checkBank(35, "takakura.mes", {9});
    checkBank(41, "console.mes", {213, 214, 240});
    checkBank(41, "console.mes", {243}, "and press Enter.");
    checkBank(51, "system.mes", {196, 197, 198, 199, 215, 218, 220, 222, 420, 437});
    checkBank(52, "minigame.mes", {0, 11, 27});
    checkBank(62, "itemdoc03.mes", {265, 266, 267, 268, 269, 271, 272, 273});

    const auto* before = awl::desktopMessage(41, 240, clock.data());
    controls.keys[awl::ControlA] = SDL_SCANCODE_0;
    controls.keys[awl::ControlB] = SDL_SCANCODE_TAB;
    controls.keys[awl::ControlR] = SDL_SCANCODE_RSHIFT;
    controls.keys[awl::ControlStart] = SDL_SCANCODE_KP_ENTER;
    controls.keys[awl::ControlStickUp] = SDL_SCANCODE_U;
    controls.keys[awl::ControlLeft] = SDL_SCANCODE_H;
    awl::hints::update(controls, nullptr);
    const auto* after = awl::desktopMessage(41, 240, clock.data());
    check(readPrompt(after, clock.size()).text == "R Shift: ON/OFF\n0: Set Time", "Clock ignored remapped controls");
    check(readPrompt(before, clock.size()).text == "T: ON/OFF\nSpace: Set Time", "Changing controls altered open text");
    check(awl::desktopMessage(41, 241, clock.data()) == clock.data(), "Changed an unrelated message");

    const auto board = entryAt(disc.file("minigame.mes"), 27);
    const auto tutorial = readPrompt(awl::desktopMessage(52, 27, board.data()), board.size());
    check(tutorial.text == "Move the cursor\nwith U A S D\nor the D-pad keys.\n"
                           "Hold Tab to\nmove it faster.\n0 to decide.",
          "Board tutorial kept default keys after remapping");
    checkBank(6, "ebony.mes", {70, 71}, "Tab cancels.");

    // Replacing START with an eight-column key can add up to six bytes.
    const auto cook = entryAt(disc.file("console.mes"), 243);
    const auto* remapped = awl::desktopMessage(41, 243, cook.data());
    const auto prompt = readPrompt(remapped, cook.size() + 6);
    check(prompt.text.ends_with("and press KP Enter.") && prompt.commands == readPrompt(cook.data(), cook.size()).commands,
          "Cooking lost its remapped Start key or input wait");
    controls.keys[awl::ControlStart] = SDL_SCANCODE_UNKNOWN;
    awl::hints::update(controls, nullptr);
    check(awl::desktopMessage(41, 243, cook.data()) == cook.data(), "Missing Start key produced a blank prompt");
}

void checkGamepad(const awl::Disc& disc) {
    check(SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT, "0xface/0xcafe", SDL_HINT_OVERRIDE),
          "Cannot isolate the virtual gamepad");
    check(SDL_Init(SDL_INIT_GAMEPAD), "Cannot start SDL gamepad support");
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "AWL prompts";
    desc.vendor_id = 0xface;
    desc.product_id = 0xcafe;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1;
    const auto id = SDL_AttachVirtualJoystick(&desc);
    check(id && SDL_IsJoystickVirtual(id), "Cannot attach a virtual gamepad");
    const auto mapping = std::string("*,AWL prompts,a:b0,b:b1,x:b2,y:b3,type:") +
                         SDL_GetGamepadStringForType(SDL_GAMEPAD_TYPE_PS5) + ",";
    check(SDL_SetGamepadMapping(id, mapping.c_str()), "Cannot set PlayStation button labels");
    auto* pad = SDL_OpenGamepad(id);
    check(pad && SDL_GetGamepadType(pad) == SDL_GAMEPAD_TYPE_PS5, "Cannot open the virtual PlayStation gamepad");
    awl::Controls controls;
    std::swap(controls.buttons[awl::ControlR], controls.buttons[awl::ControlX]);
    awl::hints::update(controls, pad);
    const auto prompt = [&](u8 bank, const char* path, u32 index) {
        const auto entry = entryAt(disc.file(path), index);
        const auto result = readPrompt(awl::desktopMessage(bank, index, entry.data()), entry.size());
        check(result.commands == readPrompt(entry.data(), entry.size()).commands, "Changed gamepad prompt controls");
        return result.text;
    };
    check(awl::hints::label(awl::ControlR) == "Square" &&
              prompt(41, "console.mes", 240) == "R2: ON/OFF\nCross: Set Time",
          "Alarm used the remappable shoulder instead of the analog trigger");
    check(prompt(52, "minigame.mes", 27) == "Move the cursor\nwith the left stick\nor the D-pad.\n"
                                            "Hold Circle to\nmove it faster.\nCross to decide.",
          "Board tutorial did not follow the gamepad");
    check(prompt(6, "ebony.mes", 70).ends_with("Press Circle\nto return."), "Link prompt lost the cancel button");
    std::swap(controls.buttons[awl::ControlB], controls.buttons[awl::ControlY]);
    std::swap(controls.buttons[awl::ControlLeft], controls.buttons[awl::ControlY]);
    awl::hints::update(controls, pad);
    check(prompt(52, "minigame.mes", 27).starts_with("Move the cursor\naround the board\nwith the left stick."),
          "Board tutorial advertised a remapped D-pad");
    check(prompt(6, "ebony.mes", 71).ends_with("Press Triangle\nto return."), "Long link button did not fit");
    SDL_CloseGamepad(pad);
    check(SDL_DetachVirtualJoystick(id), "Cannot detach the virtual gamepad");
    SDL_Quit();
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a GYWEE9 ISO");
    const awl::Disc disc(argv[1]);
    const auto bank = disc.file("console.mes");
    const auto count = awl::be32(bank, 4);
    constexpr std::array<u32, 10> changed{142, 143, 146, 147, 151, 158, 161, 167, 174, 175};
    check(count > changed.back(), "Missing save prompts in console.mes");
    check(awl::desktopMessage(41, changed.front(), bank.data()) == bank.data(),
          "Desktop text must default to off");
    for (u32 i = 0; i < count; ++i) {
        const auto entry = entryAt(bank, i);
        const u8* original = entry.data();
        check(awl::desktopMessage(41, i, original) == original, "Desktop text leaked into replay mode");
        awl::setDesktopMessages(true);
        check(awl::desktopMessage(51, i, original) == original, "Changed a different message bank");
        const u8* text = awl::desktopMessage(41, i, original);
        const bool replaced = std::ranges::find(changed, i) != changed.end();
        check((text != original) == replaced, "Unexpected desktop save prompt selection");
        if (replaced) {
            check(readPrompt(original, entry.size()).commands == readPrompt(text, entry.size()).commands,
                  "Desktop prompt changed line breaks, arguments or input handling");
        }
        awl::setDesktopMessages(false);
    }
    checkControls(disc);
    checkGamepad(disc);
} catch (const std::exception& error) {
    std::cerr << "Desktop message test failed. " << error.what() << '\n';
    return 1;
}
