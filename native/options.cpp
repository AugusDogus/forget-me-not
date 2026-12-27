#include "options.h"

#include <algorithm>
#include <cstdlib>

namespace awl {

Options::Options(Settings& settings, const std::filesystem::path& file)
    : settings(settings), file(file) {}

bool Options::active() const { return page != Page::Closed; }

int Options::rows() const {
    switch (page) {
    case Page::Closed: return 0;
    case Page::Home: return destinations.size();
    case Page::Display: return 4;
    case Page::Sound: return 6;
    case Page::Keyboard: return settings.controls.keys.size() + 2;
    case Page::Gamepad: return settings.controls.buttons.size() + 2;
    case Page::Quit:
    case Page::SaveError:
    case Page::QuitError: return 2;
    }
}

void Options::applyDisplay(bool fullscreen, gx::Aspect aspect) {
    // SDL pumps these events before starting the next GX frame. Apply each
    // change here, including a change and Back in the same batch of events.
    if (settings.fullscreen != fullscreen) gx::setFullscreen(fullscreen);
    if (settings.aspect != aspect) gx::setAspect(aspect);
    settings.fullscreen = fullscreen;
    settings.aspect = aspect;
}

void Options::reset() {
    const Settings defaults;
    switch (page) {
    case Page::Display:
        applyDisplay(defaults.fullscreen, defaults.aspect);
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
        if (action == Command::Back) {
            saved = settings;
            horizontal = vertical = 0;
            page = Page::Home;
            row = 0;
        }
        return;
    }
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
            if (!row) {
                applyDisplay(!settings.fullscreen, settings.aspect);
            } else {
                constexpr std::array shapes{gx::Aspect::Original, gx::Aspect::Wide,
                                            gx::Aspect::Wide16x10, gx::Aspect::UltraWide};
                const int index = std::find(shapes.begin(), shapes.end(), settings.aspect) - shapes.begin();
                applyDisplay(settings.fullscreen, shapes[(index + direction + shapes.size()) % shapes.size()]);
            }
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
    }
}

void Options::button(const SDL_GamepadButtonEvent& press) {
    const bool down = press.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
    if (press.button == SDL_GAMEPAD_BUTTON_BACK) back = down ? press.which : 0;
    if (press.button == SDL_GAMEPAD_BUTTON_START) start = down ? press.which : 0;
    if (!down || press.button >= SDL_GAMEPAD_BUTTON_COUNT) return;
    usingPad = true;
    const auto button = static_cast<SDL_GamepadButton>(press.button);
    if (button == SDL_GAMEPAD_BUTTON_GUIDE ||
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
