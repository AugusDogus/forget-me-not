#pragma once

#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_version.h>

namespace awl {

// Saved bindings use standard SDL positions. GameCube adapters expose Z as
// the right shoulder and the digital L/R clicks separately from trigger travel.
class GamepadLayout {
public:
    explicit GamepadLayout(SDL_Gamepad* pad) {
#if SDL_VERSION_ATLEAST(3, 4, 0)
        adapter = pad && SDL_GetGamepadType(pad) == SDL_GAMEPAD_TYPE_GAMECUBE &&
                  SDL_GamepadHasButton(pad, SDL_GAMEPAD_BUTTON_MISC3) &&
                  SDL_GamepadHasButton(pad, SDL_GAMEPAD_BUTTON_MISC4) &&
                  SDL_GamepadHasButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) &&
                  !SDL_GamepadHasButton(pad, SDL_GAMEPAD_BUTTON_BACK);
#else
        (void)pad;
#endif
    }

    bool cubeAdapter() const { return adapter; }

    SDL_GamepadButton physical(SDL_GamepadButton logical) const {
        if (adapter) {
            for (auto binding : bindings) {
                if (binding.logical == logical) return binding.physical;
            }
        }
        return logical;
    }

    SDL_GamepadButton logical(SDL_GamepadButton physical) const {
        if (adapter) {
            for (auto binding : bindings) {
                if (binding.physical == physical) return binding.logical;
            }
        }
        return physical;
    }

private:
    struct Binding { SDL_GamepadButton logical, physical; };
    static constexpr Binding bindings[] = {
        {SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST},
        {SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_EAST},
        {SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
        {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_MISC4},
        {SDL_GAMEPAD_BUTTON_MISC4, SDL_GAMEPAD_BUTTON_BACK},
        {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_MISC3},
        {SDL_GAMEPAD_BUTTON_MISC3, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
    };
    bool adapter{};
};

} // namespace awl
