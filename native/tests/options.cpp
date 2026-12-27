#include "menu_scene.h"
#include "options.h"
#include "sdk/gx_display.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_version.h>

namespace {
using namespace menu_test;
using namespace awl;

void key(Options& menu, SDL_Scancode code, bool repeat = false) {
    SDL_Event event{};
    event.key.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = code;
    event.key.repeat = repeat;
    menu.event(event);
}

void button(Options& menu, SDL_GamepadButton button, SDL_JoystickID pad = 1, bool down = true) {
    SDL_Event event{};
    event.gbutton.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
    event.gbutton.which = pad;
    event.gbutton.button = button;
    menu.event(event);
}

void draw(Options& menu) {
    const auto before = gx::stats();
    const auto frame = GetFrameCount();
    menu.draw();
    const auto after = gx::stats();
    check(after.textures > before.textures && after.draws > before.draws &&
              after.unsupported == before.unsupported && frame == GetFrameCount(),
          "Options must use the game's textures and leave the game clock paused");
}

void displayAndSound() {
    Settings settings;
    settings.master = 80;
    const auto initial = settings;
    Options menu(settings, {});
    key(menu, SDL_SCANCODE_ESCAPE, true);
    check(!menu.active(), "Key repeat reopened options");
    key(menu, SDL_SCANCODE_ESCAPE);
    check(menu.active(), "Escape did not open options");
    draw(menu);
    key(menu, SDL_SCANCODE_RETURN);
    key(menu, SDL_SCANCODE_RIGHT);
    check(settings.fullscreen, "Fullscreen did not toggle");
    key(menu, SDL_SCANCODE_DOWN);
    key(menu, SDL_SCANCODE_RIGHT);
    key(menu, SDL_SCANCODE_ESCAPE);
    key(menu, SDL_SCANCODE_ESCAPE);
    check(!menu.active() && settings.aspect == gx::Aspect::Wide && gx::display().width == 796,
          "Closing immediately after a display change lost the new aspect ratio");

    key(menu, SDL_SCANCODE_ESCAPE);
    key(menu, SDL_SCANCODE_RETURN);
    draw(menu);
    key(menu, SDL_SCANCODE_DOWN);
    key(menu, SDL_SCANCODE_DOWN);
    key(menu, SDL_SCANCODE_LEFT);
    check(settings.resolution == 4, "Resolution did not wrap from Auto to 4x");
    button(menu, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    check(settings.resolution == 0, "Resolution did not wrap from 4x to Auto");
    key(menu, SDL_SCANCODE_RETURN);
    check(settings.resolution == 1, "Confirm did not select the next render scale");
    key(menu, SDL_SCANCODE_DOWN);
    key(menu, SDL_SCANCODE_RIGHT);
    check(settings.interpolate && !settings.filtering, "Motion changed the wrong display setting");
    button(menu, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    button(menu, SDL_GAMEPAD_BUTTON_SOUTH);
    check(settings.interpolate && settings.filtering && !settings.pixelLighting,
          "Gamepad confirm changed the wrong display setting");
    key(menu, SDL_SCANCODE_DOWN);
    key(menu, SDL_SCANCODE_LEFT);
    check(settings.pixelLighting, "Lighting did not switch to per-pixel");
    draw(menu);
    key(menu, SDL_SCANCODE_DOWN);
    key(menu, SDL_SCANCODE_RETURN);
    key(menu, SDL_SCANCODE_ESCAPE);
    check(settings.fullscreen && settings.aspect == gx::Aspect::Wide && settings.resolution == 1 &&
              settings.interpolate && settings.filtering && settings.pixelLighting,
          "Canceling Defaults changed the display settings");
    key(menu, SDL_SCANCODE_RETURN);
    key(menu, SDL_SCANCODE_RETURN);
    check(settings == initial && gx::display().width == 640,
          "Display reset failed to restore defaults or changed another page");

    key(menu, SDL_SCANCODE_ESCAPE);
    key(menu, SDL_SCANCODE_DOWN);
    key(menu, SDL_SCANCODE_RETURN);
    for (int i = 0; i < 23; ++i) key(menu, SDL_SCANCODE_LEFT, true);
    for (int i = 0; i < 3; ++i) {
        key(menu, SDL_SCANCODE_DOWN);
        key(menu, SDL_SCANCODE_LEFT);
    }
    draw(menu);
    check(!settings.master && settings.music == 95 && settings.effects == 95 && settings.controls.rumble == 95,
          "Volume controls changed a neighboring value or wrapped below zero");
    key(menu, SDL_SCANCODE_ESCAPE);
    key(menu, SDL_SCANCODE_ESCAPE);
    check(!menu.active(), "Back did not resume play");
}

void comparison() {
    Settings settings;
    settings.interpolate = true;
    Options menu(settings, {});
    for (unsigned scale : {0u, 1u, 3u}) {
        settings.resolution = scale;
        settings.filtering = scale == 3;
        const auto original = settings;
        key(menu, SDL_SCANCODE_F9);
        check(!menu.active() && settings == original, "F9 paused the game or edited display preferences");
        key(menu, SDL_SCANCODE_F9, true);
        key(menu, SDL_SCANCODE_F9);
        check(!menu.active() && settings == original, "Leaving comparison changed preferences");
        key(menu, SDL_SCANCODE_F9);
        button(menu, SDL_GAMEPAD_BUTTON_GUIDE);
        check(menu.active() && settings == original, "Guide opened options with the comparison settings");
        key(menu, SDL_SCANCODE_ESCAPE);
    }
}

void saveFailure() {
    Settings settings;
    // Saving to an existing directory must fail without writing any files.
    Options menu(settings, std::filesystem::temp_directory_path());
    key(menu, SDL_SCANCODE_ESCAPE);
    key(menu, SDL_SCANCODE_RETURN);
    key(menu, SDL_SCANCODE_RIGHT);
    key(menu, SDL_SCANCODE_ESCAPE);
    key(menu, SDL_SCANCODE_ESCAPE);
    check(menu.active(), "Resume silently discarded a settings save failure");
    draw(menu);
    key(menu, SDL_SCANCODE_RETURN);
    check(menu.active(), "A failed retry closed options");
    key(menu, SDL_SCANCODE_DOWN);
    key(menu, SDL_SCANCODE_RETURN);
    check(!menu.active() && settings.fullscreen, "Session-only settings did not survive resume");
    // A quick reopen can arrive before the next run() in the same event batch.
    key(menu, SDL_SCANCODE_ESCAPE);
    key(menu, SDL_SCANCODE_ESCAPE);
    check(!menu.active(), "Reopening options retried a session-only setting without any edits");
}

void remap() {
    Settings settings;
    Options menu(settings, {});
    button(menu, SDL_GAMEPAD_BUTTON_BACK);
    button(menu, SDL_GAMEPAD_BUTTON_START, 2);
    check(!menu.active(), "Buttons from different gamepads opened options");
    button(menu, SDL_GAMEPAD_BUTTON_START);
    button(menu, SDL_GAMEPAD_BUTTON_START, 1, false);
    button(menu, SDL_GAMEPAD_BUTTON_BACK, 1, false);
    check(menu.active(), "Back and Start did not open options");
    button(menu, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    button(menu, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    button(menu, SDL_GAMEPAD_BUTTON_SOUTH);
    button(menu, SDL_GAMEPAD_BUTTON_SOUTH);
    draw(menu);
    key(menu, SDL_SCANCODE_F11);
    key(menu, SDL_SCANCODE_X);
    check(settings.controls.keys[ControlA] == SDL_SCANCODE_X &&
              settings.controls.keys[ControlX] == SDL_SCANCODE_SPACE,
          "A reserved key interrupted capture or a used key did not swap");
    key(menu, SDL_SCANCODE_UP);
    key(menu, SDL_SCANCODE_UP);
    draw(menu);
    key(menu, SDL_SCANCODE_RETURN);
    key(menu, SDL_SCANCODE_RETURN);
    check(settings.controls == Controls{}, "Keyboard defaults did not restore both swapped keys");

    button(menu, SDL_GAMEPAD_BUTTON_EAST);
    button(menu, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    button(menu, SDL_GAMEPAD_BUTTON_SOUTH);
    button(menu, SDL_GAMEPAD_BUTTON_SOUTH);
    button(menu, SDL_GAMEPAD_BUTTON_EAST);
    check(settings.controls.buttons[ControlA] == SDL_GAMEPAD_BUTTON_EAST &&
              settings.controls.buttons[ControlB] == SDL_GAMEPAD_BUTTON_SOUTH,
          "A physical menu button could not be bound to another game action");
    button(menu, SDL_GAMEPAD_BUTTON_SOUTH);
    SDL_Event focus{};
    focus.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    menu.event(focus);
    button(menu, SDL_GAMEPAD_BUTTON_NORTH);
    focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
    menu.event(focus);
    button(menu, SDL_GAMEPAD_BUTTON_NORTH);
    check(settings.controls.buttons[ControlA] == SDL_GAMEPAD_BUTTON_EAST,
          "A focus change left a gamepad capture active");
    button(menu, SDL_GAMEPAD_BUTTON_EAST);
    button(menu, SDL_GAMEPAD_BUTTON_EAST);
    check(!menu.active(), "Rebinding East made it impossible to exit options");
}

#if SDL_VERSION_ATLEAST(3, 4, 0)
void gameCubeAdapter() {
    check(SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT, "0xface/0xcafe",
                                  SDL_HINT_OVERRIDE) && SDL_Init(SDL_INIT_GAMEPAD), "Cannot isolate the test gamepad");
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "AWL options";
    desc.vendor_id = 0xface;
    desc.product_id = 0xcafe;
    desc.nbuttons = 12;
    auto id = SDL_AttachVirtualJoystick(&desc);
    check(id && SDL_IsJoystickVirtual(id) &&
              SDL_SetGamepadMapping(id, "*,AWL options,type:gamecube,a:b0,b:b2,x:b1,y:b3,"
                                        "start:b8,rightshoulder:b9,misc3:b11,misc4:b10,"),
          "Cannot set up the virtual GameCube adapter");
    auto* pad = SDL_OpenGamepad(id);
    check(pad && SDL_GetGamepadType(pad) == SDL_GAMEPAD_TYPE_GAMECUBE, "Cannot open the virtual adapter");
    Settings settings;
    Options menu(settings, {});
    auto tap = [&](SDL_GamepadButton key) {
        button(menu, key, id);
        button(menu, key, id, false);
    };
    button(menu, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, id);
    tap(SDL_GAMEPAD_BUTTON_START);
    button(menu, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, id, false);
    check(menu.active(), "GameCube Z and Start did not open options");
    for (int i = 0; i < 3; ++i) tap(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    tap(SDL_GAMEPAD_BUTTON_SOUTH);
    draw(menu);
    tap(SDL_GAMEPAD_BUTTON_SOUTH);
    tap(SDL_GAMEPAD_BUTTON_WEST); // The physical B button.
    check(settings.controls.buttons[ControlA] == SDL_GAMEPAD_BUTTON_EAST &&
              settings.controls.buttons[ControlB] == SDL_GAMEPAD_BUTTON_SOUTH,
          "GameCube binding did not swap the corresponding portable gamepad positions");
    tap(SDL_GAMEPAD_BUTTON_WEST);
    tap(SDL_GAMEPAD_BUTTON_WEST);
    check(!menu.active(), "GameCube B no longer closes options after binding it to A");
    SDL_CloseGamepad(pad);
    check(SDL_DetachVirtualJoystick(id), "Cannot detach the virtual GameCube adapter");
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}
#endif

void options(SceneController&, SaveGame&) {
    displayAndSound();
    comparison();
    saveFailure();
    remap();
#if SDL_VERSION_ATLEAST(3, 4, 0)
    gameCubeAdapter();
#endif
}
} // namespace

int main(int argc, char** argv) {
    return menu_test::boot(argc, argv, "options", options);
}
