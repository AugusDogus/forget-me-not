#pragma once

#include "pad.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>

#include <array>
#include <memory>

namespace awl {

// The caller owns SDL's gamepad subsystem and pumps its events.
class Input {
public:
    Input();
    ~Input();
    void event(const SDL_Event& event);
    PadInput poll();

private:
    enum class Motor { Unavailable, Stopped, Running };
    void connect();
    void rumble(bool enabled);

    std::unique_ptr<SDL_Gamepad, decltype(&SDL_CloseGamepad)> gamepad{nullptr, SDL_CloseGamepad};
    std::array<bool, SDL_SCANCODE_COUNT> keys{};
    Motor motor = Motor::Unavailable;
    bool focused = true;
};

} // namespace awl
