#include "settings.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
using namespace awl;
namespace fs = std::filesystem;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct Directory {
    fs::path path = fs::temp_directory_path() /
        ("awl-settings-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Directory() {
        check(fs::create_directory(path), "Could not create a private settings directory");
    }
    ~Directory() {
        std::error_code error;
        fs::remove_all(path, error);
    }
};

std::string contents(const fs::path& file) {
    std::ifstream stream(file, std::ios::binary);
    check(stream.good(), "Cannot reopen the saved settings");
    return {std::istreambuf_iterator<char>(stream), {}};
}

void bindings() {
    Controls controls;
    check(!controls.bindKey(ControlA, SDL_SCANCODE_ESCAPE) &&
          !controls.bindKey(ControlA, SDL_SCANCODE_F11) &&
          !controls.bindKey(ControlA, SDL_SCANCODE_UNKNOWN) &&
          !controls.bindKey(ControlCount, SDL_SCANCODE_V) &&
          !controls.bindButton(ControlStickLeft, SDL_GAMEPAD_BUTTON_WEST) &&
          !controls.bindButton(ControlB, SDL_GAMEPAD_BUTTON_INVALID) &&
          !controls.bindButton(ControlB, SDL_GAMEPAD_BUTTON_GUIDE) && controls == Controls{},
          "An invalid or reserved binding displaced a valid control");
    check(controls.bindKey(ControlA, SDL_SCANCODE_D) &&
          controls.keys[ControlStickRight] == SDL_SCANCODE_SPACE && controls.keys[ControlA] == SDL_SCANCODE_D,
          "Rebinding an occupied key left a keyboard action unreachable");
    check(controls.bindButton(ControlR, SDL_GAMEPAD_BUTTON_START) &&
          controls.buttons[ControlStart] == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER &&
          controls.buttons[ControlR] == SDL_GAMEPAD_BUTTON_START,
          "Rebinding an occupied button left a gamepad action unreachable");
    for (std::size_t i = 0; i < controls.keys.size(); ++i) {
        check(*controlName(i), "Missing menu label for a control");
    }
}

void resolutions() {
    constexpr std::string_view values[]{"auto", "1", "2", "3", "4"};
    for (unsigned scale = 0; scale < std::size(values); ++scale) {
        check(parseResolution(values[scale]) == scale && formatResolution(scale) == values[scale],
              "Resolution parsing and formatting disagree");
    }
    for (const auto invalid : {"", "0", "5", "01", "3x", "-1", "AUTO"}) {
        check(!parseResolution(invalid), "Invalid render scale accepted");
    }
    check(formatResolution(5).empty(), "Invalid render scale formatted as a valid setting");
}

void roundTrip(const fs::path& file) {
    Settings settings;
    check(loadSettings(file) == settings && !fs::exists(file.parent_path()),
          "Reading absent settings should use defaults without creating a directory");
    check(settings.resolution == 0 && !settings.interpolate && !settings.filtering && !settings.pixelLighting,
          "Default display settings must use automatic resolution and original motion, filtering and lighting");
    settings.fullscreen = true;
    settings.resolution = 4;
    settings.interpolate = true;
    settings.filtering = true;
    settings.pixelLighting = true;
    settings.master = 0;
    settings.music = 18;
    settings.effects = 93;
    settings.controls.rumble = 47;
    check(settings.controls.bindKey(ControlZ, SDL_SCANCODE_EQUALS) &&
          settings.controls.bindKey(ControlL, SDL_SCANCODE_KP_HASH) &&
          settings.controls.bindKey(ControlR, SDL_SCANCODE_NONUSHASH) &&
          settings.controls.bindKey(ControlStart, SDL_SCANCODE_RETURN2) &&
          settings.controls.bindKey(ControlStickUp, SDL_SCANCODE_RSHIFT) &&
          settings.controls.bindKey(ControlA, SDL_SCANCODE_I) &&
          settings.controls.bindKey(ControlCUp, SDL_SCANCODE_X) &&
          settings.controls.bindButton(ControlY, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) &&
          settings.controls.bindButton(ControlStart, SDL_GAMEPAD_BUTTON_RIGHT_STICK),
          "Could not configure the test controls");
    check(saveSettings({}, settings) && loadSettings({}) == Settings{}, "In-memory sessions shared settings");
    for (auto shape : {gx::Aspect::Wide16x10, gx::Aspect::Wide, gx::Aspect::UltraWide, gx::Aspect::Original}) {
        settings.aspect = shape;
        check(saveSettings(file, settings) && loadSettings(file) == settings,
              "A display, sound or control setting failed to round-trip");
    }
    const auto saved = contents(file);
    check(saved.find("resolution = 4\n") != saved.npos && saved.find("interpolate = on\n") != saved.npos &&
          saved.find("filtering = on\n") != saved.npos && saved.find("pixel_lighting = on\n") != saved.npos,
          "Missing saved display settings");
    auto invalid = settings;
    invalid.resolution = 5;
    check(!saveSettings(file, invalid) && contents(file) == saved, "An invalid resolution overwrote settings");
    invalid = settings;
    invalid.music = -1;
    check(!saveSettings(file, invalid), "An invalid volume was saved");
    invalid = settings;
    invalid.controls.keys[ControlB] = invalid.controls.keys[ControlA];
    check(!saveSettings(file, invalid) && contents(file) == saved, "Invalid input overwrote valid settings");
    check(saveSettings(file, {}) && loadSettings(file) == Settings{}, "Reset did not restore every default");
    const auto reset = contents(file);
    check(reset.find("resolution = auto\n") != reset.npos && reset.find("interpolate = off\n") != reset.npos &&
          reset.find("filtering = off\n") != reset.npos && reset.find("pixel_lighting = off\n") != reset.npos,
          "Missing display defaults after reset");
}

void editedFile(const fs::path& file) {
    std::ofstream(file, std::ios::binary) <<
        "\xef\xbb\xbf# personal setup\r\nfullscreen = on\r\n aspect=21:9 # display\r\n"
        "resolution = 2\ninterpolate=on\nfiltering=off\nresolution=0\ninterpolate=1\nfiltering=yes\n"
        "pixel_lighting=on\npixel_lighting=no\n"
        "master = 101\nmusic=45\neffects=16x\nrumble=-1\nkey_a=Escape\n"
        "key_b = Backspace\nbutton_start=guide\nbutton_x = south\nfuture_option = saved\n";
    auto settings = loadSettings(file);
    check(settings.fullscreen && settings.aspect == gx::Aspect::UltraWide &&
          settings.resolution == 2 && settings.interpolate && !settings.filtering && settings.pixelLighting &&
          settings.master == 100 && settings.music == 45 && settings.effects == 100 &&
          settings.controls.rumble == 100 && settings.controls.keys[ControlA] == SDL_SCANCODE_SPACE &&
          settings.controls.keys[ControlB] == SDL_SCANCODE_BACKSPACE &&
          settings.controls.buttons[ControlStart] == SDL_GAMEPAD_BUTTON_START &&
          settings.controls.buttons[ControlX] == SDL_GAMEPAD_BUTTON_SOUTH &&
          settings.controls.buttons[ControlA] == SDL_GAMEPAD_BUTTON_WEST,
          "A malformed line spoiled another setting or bypassed input validation");
    settings.aspect = gx::Aspect::Wide;
    check(saveSettings(file, settings) && loadSettings(file) == settings,
          "Could not save changes to a hand-edited settings file");
    const auto text = contents(file);
    check(text.find("# personal setup") != text.npos && text.find("16:9 # display") != text.npos &&
          text.find("future_option = saved") != text.npos, "Saving discarded a comment or unknown option");
}

void preserveOtherFiles(const fs::path& file) {
    for (const std::string& text : {std::string("unrelated file"), std::string("music=45\0", 9),
                                    std::string("music=75\n") + std::string(65536, ' ')}) {
        std::ofstream(file, std::ios::binary) << text;
        check(loadSettings(file) == Settings{} && !saveSettings(file, {}) && contents(file) == text,
              "Invalid or unrelated file was loaded or replaced");
    }
    fs::remove(file);
    check(!saveSettings(file.parent_path(), {}) && fs::is_directory(file.parent_path()),
          "A directory was replaced by settings");
    const auto other = file.parent_path() / "another.ini";
    std::ofstream(other, std::ios::binary) << "music = 5\n";
    std::error_code error;
    fs::create_symlink(other, file, error);
    // Creating a symbolic link may require additional privileges on Windows.
    if (!error) {
        check(loadSettings(file) == Settings{} && !saveSettings(file, {}) && fs::is_symlink(file) &&
              contents(other) == "music = 5\n", "Settings followed or replaced a symbolic link");
    }
}
} // namespace

int main() try {
    bindings();
    resolutions();
    Directory directory;
    const auto file = directory.path / u8"Ferme d'été" / settingsFilename;
    roundTrip(file);
    editedFile(file);
    preserveOtherFiles(file);
    return 0;
} catch (const std::exception& error) {
    std::cerr << "Settings test failed. " << error.what() << '\n';
    return 1;
}
