#include "options.h"

#include "gamepad_layout.h"

#include <algorithm>
#include <cstdlib>

namespace awl {

Options::Options(Settings& settings, const std::filesystem::path& file)
    : settings(settings), file(file) {}

bool Options::active() const { return page != Page::Closed; }

int Options::rows() const {
    switch (page) {
    case Page::Closed:
    case Page::Disconnected: return 0;
    case Page::Home: return destinations.size();
    case Page::Display: return DisplayCount + 2;
    case Page::Sound: return 6;
    case Page::Keyboard: return settings.controls.keys.size() + 2;
    case Page::Gamepad: return settings.controls.buttons.size() + 2;
    case Page::Quit:
    case Page::SaveError:
    case Page::QuitError: return 2;
    }
}

void Options::adjustDisplay(int direction) {
    auto next = settings;
    switch (row) {
    case Fullscreen: next.fullscreen = !settings.fullscreen; break;
    case AspectRatio: {
        constexpr std::array shapes{gx::Aspect::Original, gx::Aspect::Wide,
                                    gx::Aspect::Wide16x10, gx::Aspect::UltraWide};
        const int index = std::find(shapes.begin(), shapes.end(), settings.aspect) - shapes.begin();
        next.aspect = shapes[(index + direction + shapes.size()) % shapes.size()];
        break;
    }
    case Resolution: next.resolution = (settings.resolution + 5 + direction) % 5; break;
    case Motion: next.interpolate = !settings.interpolate; break;
    case Filtering: next.filtering = !settings.filtering; break;
    case Lighting: next.pixelLighting = !settings.pixelLighting; break;
    }
    applyDisplay(next);
}

void Options::applyDisplay(const Settings& next) {
    // SDL pumps these events before starting the next GX frame. Apply each
    // change here, including a change and Back in the same batch of events.
    auto apply = [](auto& current, auto value, auto set) {
        if (current == value) return;
        set(value);
        current = value;
    };
    apply(settings.fullscreen, next.fullscreen, gx::setFullscreen);
    apply(settings.aspect, next.aspect, gx::setAspect);
    apply(settings.resolution, next.resolution, gx::setResolution);
    apply(settings.interpolate, next.interpolate, gx::setInterpolation);
    apply(settings.filtering, next.filtering, gx::setFiltering);
    apply(settings.pixelLighting, next.pixelLighting, gx::setPixelLighting);
}

void Options::toggleComparison() {
    // Override only the renderer. A fullscreen shortcut can save preferences
    // while comparing, and must keep the user's own display settings.
    comparing = !comparing;
    const bool enhance = settings.resolution <= 1 && !settings.filtering && !settings.pixelLighting;
    const unsigned scale = enhance ? 0 : 1;
    gx::setResolution(comparing ? scale : settings.resolution);
    gx::setFiltering(comparing ? enhance : settings.filtering);
    gx::setPixelLighting(comparing ? enhance : settings.pixelLighting);
}

void Options::reset() {
    const Settings defaults;
    switch (page) {
    case Page::Display:
        applyDisplay(defaults);
        break;
    case Page::Sound:
        settings.master = defaults.master;
        settings.music = defaults.music;
        settings.effects = defaults.effects;
        settings.controls.rumble = defaults.controls.rumble;
        break;
    case Page::Keyboard:
        settings.controls.keys = defaults.controls.keys;
        break;
    case Page::Gamepad:
        settings.controls.buttons = defaults.controls.buttons;
        break;
    default: break;
    }
}

void Options::open(Page destination) {
    if (active()) return;
    if (comparing) toggleComparison();
    saved = settings;
    horizontal = vertical = 0;
    page = destination;
    row = 0;
}

void Options::close(bool save) {
    const bool quit = page == Page::Quit || page == Page::QuitError;
    if (save && saved && settings != *saved && !saveSettings(file, settings)) {
        page = quit ? Page::QuitError : Page::SaveError;
        row = 0;
        return;
    }
    if (quit) gx::requestQuit();
    page = Page::Closed;
}

void Options::command(Command action) {
    if (!active()) {
        if (action == Command::Back) open(Page::Home);
        return;
    }
    if (page == Page::Disconnected) return;
    if (mode != Mode::Browse) {
        if (action == Command::Back || (mode == Mode::Reset && action == Command::Accept)) {
            if (action == Command::Accept) reset();
            mode = Mode::Browse;
        }
        return;
    }
    if (action == Command::Up || action == Command::Down) {
        row = (row + (action == Command::Up ? -1 : 1) + rows()) % rows();
        return;
    }
    const bool accept = action == Command::Accept;
    if (page == Page::SaveError || page == Page::QuitError) {
        if (accept) close(row == 0);
        else if (action == Command::Back) {
            page = Page::Home;
            row = 0;
        }
        return;
    }
    if (page == Page::Home) {
        if (action == Command::Back || (accept && destinations[row].page == Page::Closed)) {
            close();
        } else if (accept) {
            page = destinations[row].page;
            row = 0;
        }
        return;
    }
    if (page == Page::Quit && accept && row == 1) {
        close();
    } else if (action == Command::Back || (accept && (page == Page::Quit || row == rows() - 1))) {
        row = std::ranges::find(destinations, page, &Destination::page) - destinations.begin();
        page = Page::Home;
    } else if (row == rows() - 2) {
        if (accept) mode = Mode::Reset;
    } else if (row < rows() - 2) {
        const int direction = action == Command::Left ? -1 : 1;
        if (page == Page::Display) {
            adjustDisplay(direction);
        } else if (page == Page::Sound) {
            int* levels[]{&settings.master, &settings.music, &settings.effects, &settings.controls.rumble};
            int& level = *levels[row];
            level = std::clamp(level + direction * 5, 0, 100);
        } else if (accept) {
            mode = Mode::Capture;
        }
    }
}

void Options::key(const SDL_KeyboardEvent& press) {
    usingPad = false;
    if (page == Page::Disconnected) {
        if (!press.repeat && (press.scancode == SDL_SCANCODE_RETURN || press.scancode == SDL_SCANCODE_KP_ENTER))
            close();
        return;
    }
    if (press.scancode == SDL_SCANCODE_F11) return;
    if (press.scancode == SDL_SCANCODE_ESCAPE) {
        if (!press.repeat) command(Command::Back);
    } else if (mode == Mode::Capture) {
        if (page == Page::Keyboard && !press.repeat && settings.controls.bindKey(row, press.scancode))
            mode = Mode::Browse;
    } else if (active()) {
        switch (press.scancode) {
        case SDL_SCANCODE_W: case SDL_SCANCODE_UP: command(Command::Up); break;
        case SDL_SCANCODE_S: case SDL_SCANCODE_DOWN: command(Command::Down); break;
        case SDL_SCANCODE_A: case SDL_SCANCODE_LEFT: command(Command::Left); break;
        case SDL_SCANCODE_D: case SDL_SCANCODE_RIGHT: command(Command::Right); break;
        case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_SPACE:
            if (!press.repeat) command(Command::Accept);
            break;
        default: break;
        }
    } else if (press.scancode == SDL_SCANCODE_F9 && !press.repeat &&
               std::ranges::find(settings.controls.keys, press.scancode) == settings.controls.keys.end()) {
        toggleComparison();
    }
}

void Options::button(const SDL_GamepadButtonEvent& press) {
    if (press.button >= SDL_GAMEPAD_BUTTON_COUNT) return;
    auto* pad = SDL_GetGamepadFromID(press.which);
    const auto button = GamepadLayout(pad).logical(static_cast<SDL_GamepadButton>(press.button));
    const bool down = press.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
    if (button == SDL_GAMEPAD_BUTTON_BACK) back = down ? press.which : 0;
    if (button == SDL_GAMEPAD_BUTTON_START) start = down ? press.which : 0;
    if (!down) return;
    lastPad = press.which;
    usingPad = true;
    if (page == Page::Disconnected) {
        if (button == SDL_GAMEPAD_BUTTON_START && pad) close();
    } else if (button == SDL_GAMEPAD_BUTTON_GUIDE ||
        ((button == SDL_GAMEPAD_BUTTON_START || button == SDL_GAMEPAD_BUTTON_BACK) && back && back == start)) {
        command(Command::Back);
    } else if (mode == Mode::Capture) {
        if (page == Page::Gamepad && settings.controls.bindButton(row, button)) mode = Mode::Browse;
        if (page == Page::Keyboard && button == SDL_GAMEPAD_BUTTON_EAST) command(Command::Back);
    } else if (active()) {
        switch (button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP: command(Command::Up); break;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: command(Command::Down); break;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: command(Command::Left); break;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: command(Command::Right); break;
        case SDL_GAMEPAD_BUTTON_SOUTH: command(Command::Accept); break;
        case SDL_GAMEPAD_BUTTON_EAST: command(Command::Back); break;
        default: break;
        }
    }
}

void Options::axis(const SDL_GamepadAxisEvent& motion) {
    if (!active() || mode != Mode::Browse) return;
    if (motion.axis != SDL_GAMEPAD_AXIS_LEFTX && motion.axis != SDL_GAMEPAD_AXIS_LEFTY) return;
    const bool x = motion.axis == SDL_GAMEPAD_AXIS_LEFTX;
    int& held = x ? horizontal : vertical;
    if (std::abs(motion.value) < 9000) held = 0;
    if (std::abs(motion.value) < 18000 || held == (motion.value > 0 ? 1 : -1)) return;
    held = motion.value > 0 ? 1 : -1;
    lastPad = motion.which;
    usingPad = true;
    if (x) command(held > 0 ? Command::Right : Command::Left);
    else command(held > 0 ? Command::Down : Command::Up);
}

void Options::event(const SDL_Event& event) {
    switch (event.type) {
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        focused = false;
        mode = Mode::Browse;
        [[fallthrough]];
    case SDL_EVENT_GAMEPAD_REMOVED:
        if (event.type == SDL_EVENT_GAMEPAD_REMOVED && lastPad == event.gdevice.which) {
            lastPad = 0;
            usingPad = false;
        }
        if (page == Page::Gamepad) mode = Mode::Browse;
        back = start = 0;
        horizontal = vertical = 0;
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED: focused = true; break;
    case SDL_EVENT_KEY_DOWN:
        if (focused) key(event.key);
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        if (focused) button(event.gbutton);
        break;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        if (focused) axis(event.gaxis);
        break;
    }
}

} // namespace awl
