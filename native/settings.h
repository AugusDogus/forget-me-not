#pragma once

#include "sdk/gx.h"

#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_scancode.h>

#include <array>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string_view>

namespace awl {

// The first twelve actions are physical GameCube buttons. The keyboard also
// supplies directions for the two analog sticks.
enum Control : std::size_t {
    ControlA, ControlB, ControlX, ControlY, ControlZ, ControlL, ControlR, ControlStart,
    ControlLeft, ControlRight, ControlUp, ControlDown,
    ControlStickLeft, ControlStickRight, ControlStickUp, ControlStickDown,
    ControlCLeft, ControlCRight, ControlCUp, ControlCDown, ControlCount
};

const char* controlName(std::size_t index);
std::optional<gx::Aspect> parseAspect(std::string_view value);
std::string_view formatAspect(gx::Aspect aspect);
std::optional<unsigned> parseResolution(std::string_view value);
std::string_view formatResolution(unsigned scale);

struct Controls {
    int rumble{100};
    std::array<SDL_Scancode, ControlCount> keys{
        SDL_SCANCODE_SPACE, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_X, SDL_SCANCODE_Y,
        SDL_SCANCODE_F, SDL_SCANCODE_R, SDL_SCANCODE_T, SDL_SCANCODE_RETURN,
        SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN,
        SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_W, SDL_SCANCODE_S,
        SDL_SCANCODE_Q, SDL_SCANCODE_E, SDL_SCANCODE_I, SDL_SCANCODE_K
    };
    std::array<SDL_GamepadButton, ControlStickLeft> buttons{
        SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST,
        SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
        SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_DPAD_LEFT,
        SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN
    };

    // Swap an already bound input so every action stays reachable.
    bool bindKey(std::size_t index, SDL_Scancode key);
    bool bindButton(std::size_t index, SDL_GamepadButton button);
    bool operator==(const Controls&) const = default;
};

struct Settings {
    bool fullscreen{};
    gx::Aspect aspect{gx::Aspect::Original};
    unsigned resolution{}; // Zero fits the window. Fixed render scales run from 1 to 4.
    bool interpolate{};
    bool filtering{};
    bool pixelLighting{};
    int master{100}, music{100}, effects{100};
    Controls controls{};
    bool operator==(const Settings&) const = default;
};

inline constexpr char settingsFilename[] = "settings.ini";

// Empty paths keep a session entirely in memory. Loading never writes a file.
Settings loadSettings(const std::filesystem::path& file);
bool saveSettings(const std::filesystem::path& file, const Settings& settings);

} // namespace awl
