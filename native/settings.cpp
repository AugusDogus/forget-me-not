#include "settings.h"

#include "paths.h"
#include "sdk/atomic_file.h"

#include <SDL3/SDL_keyboard.h>

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace awl {
namespace {
namespace fs = std::filesystem;

struct Action { const char* id; const char* label; };
constexpr Action actions[] = {
    {"a", "A"}, {"b", "B"}, {"x", "X"}, {"y", "Y"}, {"z", "Z"},
    {"l", "L"}, {"r", "R"}, {"start", "Start"},
    {"left", "D-pad left"}, {"right", "D-pad right"}, {"up", "D-pad up"}, {"down", "D-pad down"},
    {"stick_left", "Stick left"}, {"stick_right", "Stick right"},
    {"stick_up", "Stick up"}, {"stick_down", "Stick down"},
    {"c_left", "C-stick left"}, {"c_right", "C-stick right"},
    {"c_up", "C-stick up"}, {"c_down", "C-stick down"},
};
static_assert(std::size(actions) == ControlCount);

struct Shape { gx::Aspect aspect; const char* ratio; };
constexpr Shape shapes[] = {
    {gx::Aspect::Original, "4:3"}, {gx::Aspect::Wide, "16:9"},
    {gx::Aspect::Wide16x10, "16:10"}, {gx::Aspect::UltraWide, "21:9"}
};
constexpr std::string_view resolutions[]{"auto", "1", "2", "3", "4"};

// SDL names containing the comment marker, the second "Return", and the
// platform-dependent GUI key names need stable spellings in a portable file.
struct KeyName { SDL_Scancode code; const char* name; };
constexpr KeyName specialKeys[] = {
    {SDL_SCANCODE_NONUSHASH, "Non-US Hash"}, {SDL_SCANCODE_KP_HASH, "Keypad Hash"},
    {SDL_SCANCODE_RETURN2, "Return2"}, {SDL_SCANCODE_LGUI, "Left GUI"}, {SDL_SCANCODE_RGUI, "Right GUI"}
};

const char* keyName(SDL_Scancode code) {
    for (const auto& key : specialKeys) if (key.code == code) return key.name;
    return SDL_GetScancodeName(code);
}

SDL_Scancode parseKey(std::string_view name) {
    for (const auto& key : specialKeys) if (key.name == name) return key.code;
    return SDL_GetScancodeFromName(std::string(name).c_str());
}

// Use positions for face buttons. SDL's mapping names ("a", "b", "x", "y")
// assume one particular controller layout.
constexpr const char* faces[] = {"south", "east", "west", "north"};

const char* buttonName(SDL_GamepadButton button) {
    return button <= SDL_GAMEPAD_BUTTON_NORTH ? faces[button] : SDL_GetGamepadStringForButton(button);
}

SDL_GamepadButton parseButton(std::string_view name) {
    for (std::size_t i = 0; i < std::size(faces); ++i) {
        if (faces[i] == name) return static_cast<SDL_GamepadButton>(i);
    }
    return SDL_GetGamepadButtonFromString(std::string(name).c_str());
}

bool allowed(SDL_Scancode key) {
    if (key <= SDL_SCANCODE_UNKNOWN || key >= SDL_SCANCODE_COUNT ||
        key == SDL_SCANCODE_ESCAPE || key == SDL_SCANCODE_F11) return false;
    const auto* name = keyName(key);
    return *name && parseKey(name) == key;
}

bool allowed(SDL_GamepadButton button) {
    return button >= 0 && button < SDL_GAMEPAD_BUTTON_COUNT && button != SDL_GAMEPAD_BUTTON_GUIDE;
}

template<class T, std::size_t N>
bool rebind(std::array<T, N>& bindings, std::size_t index, T value) {
    if (index >= N || !allowed(value)) return false;
    const auto other = std::find(bindings.begin(), bindings.end(), value);
    if (other != bindings.end()) std::swap(*other, bindings[index]);
    else bindings[index] = value;
    return true;
}

bool percentage(std::string_view text, int& field) {
    unsigned value{};
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end || value > 100) return false;
    field = value;
    return true;
}

bool onOff(std::string_view value, bool& field) {
    if (value != "on" && value != "off") return false;
    field = value == "on";
    return true;
}

bool assign(Settings& settings, std::string_view key, std::string_view value) {
    if (key == "fullscreen") return onOff(value, settings.fullscreen);
    if (key == "aspect") {
        const auto aspect = parseAspect(value);
        if (!aspect) return false;
        settings.aspect = *aspect;
        return true;
    }
    if (key == "resolution") {
        const auto scale = parseResolution(value);
        if (!scale) return false;
        settings.resolution = *scale;
        return true;
    }
    if (key == "interpolate") return onOff(value, settings.interpolate);
    if (key == "filtering") return onOff(value, settings.filtering);
    if (key == "pixel_lighting") return onOff(value, settings.pixelLighting);
    if (key == "master") return percentage(value, settings.master);
    if (key == "music") return percentage(value, settings.music);
    if (key == "effects") return percentage(value, settings.effects);
    if (key == "rumble") return percentage(value, settings.controls.rumble);

    const bool keyboard = key.starts_with("key_");
    if (!keyboard && !key.starts_with("button_")) return false;
    const auto id = key.substr(keyboard ? 4 : 7);
    for (std::size_t i = 0; i < std::size(actions); ++i) {
        if (id != actions[i].id) continue;
        if (keyboard) return settings.controls.bindKey(i, parseKey(value));
        return settings.controls.bindButton(i, parseButton(value));
    }
    return false;
}

struct Field { std::string key, value; bool written{}; };

std::vector<Field> encode(const Settings& settings) {
    const auto& controls = settings.controls;
    const auto shape = formatAspect(settings.aspect);
    const auto resolution = formatResolution(settings.resolution);
    if (shape.empty() || resolution.empty()) return {};
    for (int value : {settings.master, settings.music, settings.effects, controls.rumble}) {
        if (value < 0 || value > 100) return {};
    }

    std::vector<Field> fields{
        {"fullscreen", settings.fullscreen ? "on" : "off"}, {"aspect", std::string(shape)},
        {"resolution", std::string(resolution)}, {"interpolate", settings.interpolate ? "on" : "off"},
        {"filtering", settings.filtering ? "on" : "off"}, {"pixel_lighting", settings.pixelLighting ? "on" : "off"},
        {"master", std::to_string(settings.master)}, {"music", std::to_string(settings.music)},
        {"effects", std::to_string(settings.effects)}, {"rumble", std::to_string(controls.rumble)}
    };
    auto bindings = [&](const auto& values, const char* prefix, auto name) {
        for (std::size_t i = 0; i < values.size(); ++i) {
            const auto value = values[i];
            if (!allowed(value) || std::ranges::count(values, value) != 1) return false;
            fields.push_back({std::string(prefix) + actions[i].id, name(value)});
        }
        return true;
    };
    if (!bindings(controls.keys, "key_", keyName) ||
        !bindings(controls.buttons, "button_", buttonName)) return {};
    return fields;
}

constexpr std::size_t maxBytes = 64 * 1024;
struct Document {
    std::optional<FileStamp> stamp;
    std::string text;
};

std::optional<Document> read(const fs::path& file) {
    Document doc;
    doc.text.resize(maxBytes);
    FileStamp stamp{};
    switch (readGameFile(file, std::as_writable_bytes(std::span(doc.text)), stamp)) {
    case FileRead::Missing: return Document{};
    case FileRead::Error: return std::nullopt;
    case FileRead::Loaded: break;
    }
    doc.stamp = stamp;
    doc.text.resize(stamp.size);
    if (doc.text.find('\0') != std::string::npos) return std::nullopt;
    if (doc.text.starts_with("\xef\xbb\xbf")) doc.text.erase(0, 3);
    return doc;
}

std::string_view trim(std::string_view text) {
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t')) text.remove_prefix(1);
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r')) {
        text.remove_suffix(1);
    }
    return text;
}

void lines(std::string_view text, auto visit) {
    for (int number = 1; !text.empty(); ++number) {
        const auto line = text.substr(0, text.find('\n'));
        const auto content = trim(line.substr(0, line.find('#')));
        const auto equals = content.find('=');
        const auto key = trim(content.substr(0, equals));
        const auto value = equals == content.npos ? std::string_view{} : trim(content.substr(equals + 1));
        visit(line, number, key, value);
        text.remove_prefix(std::min(line.size() + 1, text.size()));
    }
}

bool store(const fs::path& file, const Settings& settings) {
    auto fields = encode(settings);
    if (fields.empty()) return false;
    auto doc = read(file);
    if (!doc) return false;

    // Change only known assignments. Keep comments and newer settings intact.
    std::string text;
    if (!doc->stamp) text = "# Forget-Me-Not settings. Remove this file to restore defaults.\n";
    bool recognized = false;
    lines(doc->text, [&](std::string_view line, int, std::string_view key, std::string_view value) {
        const auto field = std::ranges::find(fields, key, &Field::key);
        if (value.data() && field != fields.end()) {
            recognized = field->written = true;
            const auto offset = value.data() - line.data();
            text += line.substr(0, offset);
            text += field->value;
            text += line.substr(offset + value.size());
        } else {
            text += line;
        }
        text += '\n';
    });
    // Never replace a file we cannot identify as settings.
    if (doc->stamp && !recognized) return false;
    for (const auto& field : fields) {
        if (!field.written) text += field.key + " = " + field.value + "\n";
    }
    if (text.size() > maxBytes) return false;
    if (doc->text == text) return true;
    std::error_code error;
    if (file.has_parent_path()) fs::create_directories(file.parent_path(), error);
    return !error && commitGameFile(file, std::as_bytes(std::span(text)), doc->stamp);
}
} // namespace

std::optional<gx::Aspect> parseAspect(std::string_view value) {
    for (const auto& shape : shapes) {
        if (value == shape.ratio) return shape.aspect;
    }
    return std::nullopt;
}

std::string_view formatAspect(gx::Aspect aspect) {
    for (const auto& shape : shapes) {
        if (aspect == shape.aspect) return shape.ratio;
    }
    return {};
}

std::optional<unsigned> parseResolution(std::string_view value) {
    for (unsigned scale = 0; scale < std::size(resolutions); ++scale) {
        if (value == resolutions[scale]) return scale;
    }
    return std::nullopt;
}

std::string_view formatResolution(unsigned scale) {
    return scale < std::size(resolutions) ? resolutions[scale] : std::string_view{};
}

const char* controlName(std::size_t index) {
    return index < std::size(actions) ? actions[index].label : "";
}

bool Controls::bindKey(std::size_t index, SDL_Scancode key) {
    return rebind(keys, index, key);
}

bool Controls::bindButton(std::size_t index, SDL_GamepadButton button) {
    return rebind(buttons, index, button);
}

Settings loadSettings(const fs::path& file) {
    Settings settings;
    if (file.empty()) return settings;
    const auto doc = read(file);
    if (!doc) {
        std::fprintf(stderr, "Cannot read settings from %s. Using defaults. Check the file and its permissions.\n",
                     utf8(file).c_str());
        return settings;
    }
    lines(doc->text, [&](std::string_view, int number, std::string_view key, std::string_view value) {
        if (!value.data() && key.empty()) return;
        if (!value.data() || !assign(settings, key, value)) {
            std::fprintf(stderr, "Ignoring invalid or unknown setting in %s on line %d.\n",
                         utf8(file).c_str(), number);
        }
    });
    return settings;
}

bool saveSettings(const fs::path& file, const Settings& settings) {
    if (file.empty() || store(file, settings)) return true;
    std::fprintf(stderr, "Cannot save settings to %s. The file was preserved. "
                         "Check its contents and directory permissions. Changes apply only to this session.\n",
                 utf8(file).c_str());
    return false;
}

} // namespace awl
