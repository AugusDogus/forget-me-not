#pragma once

#include "settings.h"

#include <SDL3/SDL_events.h>

#include <optional>

namespace awl {
class Input;

// The host calls run at the end of a live frame, before sampling gameplay
// input. Escape and the physical menu controls are independent of remapping.
class Options {
public:
    Options(Settings& settings, const std::filesystem::path& file);
    void event(const SDL_Event& event);
    void run(Input& input);

    bool active() const;
    void draw() const;

private:
    enum class Page { Closed, Home, Display, Sound, Keyboard, Gamepad, Quit, SaveError, QuitError, Disconnected };
    enum class Command { Up, Down, Left, Right, Accept, Back };
    enum class Mode { Browse, Capture, Reset };
    enum DisplayRow { Fullscreen, AspectRatio, Resolution, Motion, Filtering, Lighting, DisplayCount };

    struct Destination {
        Page page;
        const char* label;
    };
    static constexpr std::array destinations{
        Destination{Page::Display, "Display"}, Destination{Page::Sound, "Sound & Rumble"},
        Destination{Page::Keyboard, "Keyboard"}, Destination{Page::Gamepad, "Gamepad"},
        Destination{Page::Closed, "Resume"}, Destination{Page::Quit, "Quit Game"},
    };

    int rows() const;
    void command(Command action);
    void reset();
    void open(Page destination);
    void close(bool save = true);
    void adjustDisplay(int direction);
    void applyDisplay(const Settings& next);
    void toggleComparison();
    void button(const SDL_GamepadButtonEvent& press);
    void key(const SDL_KeyboardEvent& press);
    void axis(const SDL_GamepadAxisEvent& motion);

    Settings& settings;
    std::filesystem::path file;
    // Retain the snapshot until run has discarded all menu input, including
    // an open and close delivered in a single event pump.
    std::optional<Settings> saved;
    Page page = Page::Closed;
    Mode mode = Mode::Browse;
    int row{};
    int horizontal{}, vertical{};
    SDL_JoystickID back{}, start{}, lastPad{};
    bool focused = true;
    bool usingPad{};
    bool comparing{};
};

} // namespace awl
