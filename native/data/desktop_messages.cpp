#include "data/desktop_messages.h"

#include "game/Message.h"
#include "hints.h"

#include <algorithm>
#include <array>
#include <initializer_list>
#include <iterator>
#include <set>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace awl {
namespace {
bool enabled;

// console.mes uses two-byte glyphs from the US font and single-byte spaces.
// Control operands can contain zeros, so copy those tokens by extent.
constexpr u8 slot[] = {0x29, 0};
constexpr u8 wait[] = {0x30};
constexpr u8 nextPage[] = {0x30, 0x31};
constexpr u8 askNo[] = {0x40, 1};

constexpr bool put(auto& out, char c) {
    if (c == '\n' || c == ' ') {
        *out++ = c == '\n' ? 1 : 2;
        return true;
    }
    u8 glyph;
    if (c >= 'A' && c <= 'Z') glyph = c - 'A' + 11;
    else if (c >= 'a' && c <= 'z') glyph = c - 'a' + 216;
    else if (c >= '0' && c <= '9') glyph = c - '0';
    else if (c == '-') glyph = 10;
    else if (c == '+') glyph = 198;
    else if (c == '.') glyph = 200;
    else if (c == '?') glyph = 202;
    else if (c == '/') glyph = 210;
    else if (c == '\'') glyph = 242;
    else return false;
    *out++ = 0x80;
    *out++ = glyph;
    return true;
}

consteval auto encode(const auto&... parts) {
    std::array<u8, 2 * (sizeof(parts) + ...)> bytes{};
    auto out = bytes.begin();
    auto append = [&](const auto& part) {
        for (auto c : part) {
            if constexpr (std::is_same_v<decltype(c), u8>) {
                *out++ = c;
            } else if (c && !put(out, c)) {
                throw "Unsupported desktop save message glyph";
            }
        }
    };
    (append(parts), ...);
    return bytes;
}

constexpr auto saving = encode("Keep the game open\nuntil your diary\nis saved.");
constexpr auto creating = encode("Keep the game open\nwhile the save file\nis being created.");
constexpr auto start = encode("Your progress will\nnot be saved now.\nStart anyway? ", askNo);
constexpr auto createFailed = encode("Cannot write to\nSlot ", slot, ". Check\nfolder access.", nextPage,
                                     "\nYour game was\nnot saved.\nContinue anyway?", askNo);
constexpr auto skip = encode("You chose to skip\nsaving to the card\nin Slot ", slot, ".", nextPage,
                             "\nContinue anyway?", askNo);
constexpr auto create = encode("Use the diary\nbeside your bed\nto save progress.", wait,
                               "\nSlot ", slot, " has no save.\nCreate a save file?", askNo);
constexpr auto replace = encode("Cannot read the\nsave file on the\ncard in Slot ", slot, ".", nextPage,
                                "\nReplacing it erases\nboth diaries.\nStart a new file?", askNo);
constexpr auto writeFailed = encode("Cannot write to\nthe card in Slot ", slot, ".\nCheck folder access.", wait);
constexpr auto empty = encode("No diary entries\non the Memory Card\nin Slot ", slot, ".", wait);
constexpr auto missing = encode("No save file found.\nUse the diary by\nyour bed to save", wait,
                                "\nin Slot ", slot, ".", wait);

// Keep left and right modifiers distinct. The disc font lacks a number of
// punctuation marks, including the symbols on several common keys.
std::string compact(std::string_view name) {
    constexpr std::pair<std::string_view, const char*> aliases[] = {
        {"Return", "Enter"}, {"Backspace", "Bksp"}, {"PageDown", "PgDn"}, {"PageUp", "PgUp"},
        {"CapsLock", "Caps"}, {"PrintScreen", "PrtSc"}, {"ScrollLock", "ScrLk"}, {"Application", "Menu"},
        {"=", "Equals"}, {"[", "L Brkt"}, {"]", "R Brkt"}, {"\\", "Backsl"}, {";", "Semi"},
        {",", "Comma"}, {"`", "Grave"}, {"#", "Hash"}, {"'", "Quote"}, {".", "Period"},
        {"Keypad *", "KP Mult"}, {"Keypad =", "KP Equal"}, {"Keypad ,", "KP Comma"}, {"Keypad #", "KP Hash"}
    };
    for (auto [key, label] : aliases) if (name == key) return label;
    if (name.starts_with("Left ")) return "L " + std::string(name.substr(5));
    if (name.starts_with("Right ")) return "R " + std::string(name.substr(6));
    if (name.starts_with("Keypad ")) return "KP " + std::string(name.substr(7));
    if (name.starts_with("D-pad ")) return "D-" + std::string(name.substr(6));
    return std::string(name);
}

// A literal spans at most one line of glyphs. Include explicit highlights
// (0x13) and line breaks to drop articles even when split across two lines.
struct Literal {
    u8 bytes[2 * 21]{};
    std::size_t size{};

    consteval Literal(const char* text = "") {
        auto out = bytes;
        for (; *text; ++text) {
            if (*text == 0x13) *out++ = 0x13;
            else if (!put(out, *text)) throw "Unsupported desktop button phrase";
        }
        size = out - bytes;
    }
    const u8* begin() const { return bytes; }
    const u8* end() const { return bytes + size; }
};

struct Edit {
    Literal phrase;
    std::string_view key;
    Literal before{}, after{};
};

const u8* keep(std::vector<u8> result) {
    // Callers borrow this pointer. A different controller can become active
    // while a menu still references an earlier version of the same prompt.
    static std::set<std::vector<u8>> messages;
    return messages.insert(std::move(result)).first->data();
}

const u8* substitute(const u8* original, std::initializer_list<Edit> edits) {
    Message reader;
    auto end = original;
    while (*end) end = reader.Next(end);
    std::vector<u8> result;
    auto start = original;
    for (const auto& [phrase, key, before, after] : edits) {
        const auto label = compact(key);
        if (label.empty() || label.size() > 8) return original;
        auto pos = start;
        while (std::size_t(end - pos) >= phrase.size && !std::equal(phrase.begin(), phrase.end(), pos)) {
            pos = reader.Next(pos);
        }
        if (std::size_t(end - pos) < phrase.size) return original;
        result.insert(result.end(), start, pos);
        result.insert(result.end(), before.begin(), before.end());
        auto out = std::back_inserter(result);
        for (char c : label) if (!put(out, c)) return original;
        result.insert(result.end(), after.begin(), after.end());
        start = pos + phrase.size;
    }
    result.insert(result.end(), start, end + 1);
    return keep(std::move(result));
}

// The two link prompts and the board tutorial each contain six runs of
// plain text. Copy the original waits, scrolling and flags between them.
const u8* instructions(const u8* original, const std::array<std::string_view, 6>& lines) {
    Message reader;
    std::vector<u8> result;
    auto out = std::back_inserter(result);
    auto line = lines.begin();
    auto token = original;
    auto printable = [](u8 tag) { return tag == 2 || (tag & 0xf0) == 0x80; };
    while (*token) {
        if (printable(*token)) {
            if (line == lines.end() || line->empty() || line->size() > 21) return original;
            for (char c : *line) if (c == '\n' || !put(out, c)) return original;
            ++line;
            do token = reader.Next(token); while (printable(*token));
        } else {
            const auto next = reader.Next(token);
            result.insert(result.end(), token, next);
            token = next;
        }
    }
    if (line != lines.end() || result.size() > std::size_t(token - original)) return original;
    result.push_back(0);
    return keep(std::move(result));
}

std::string movementKeys() {
    std::string keys;
    for (auto control : {ControlStickUp, ControlStickLeft, ControlStickDown, ControlStickRight}) {
        const auto key = compact(hints::label(control));
        if (key.size() != 1) return "movement keys";
        if (!keys.empty()) keys += ' ';
        keys += key;
    }
    return keys;
}

const u8* boardTutorial(const u8* original) {
    const auto select = compact(hints::label(ControlA));
    const auto speed = compact(hints::label(ControlB));
    if (select.empty() || speed.empty() || select.size() > 8 || speed.size() > 8) return original;
    const std::array directions{hints::label(ControlUp), hints::label(ControlLeft),
                                hints::label(ControlDown), hints::label(ControlRight)};
    std::string movement = "with the left stick";
    std::string_view alternative = "or the D-pad.";
    if (hints::usingKeyboard()) {
        movement = "with " + movementKeys();
        constexpr std::array<std::string_view, 4> arrows{"Up", "Left", "Down", "Right"};
        alternative = directions == arrows ? "or the arrow keys." : "or the D-pad keys.";
    } else {
        constexpr std::array<std::string_view, 4> pad{"D-pad up", "D-pad left", "D-pad down", "D-pad right"};
        if (directions != pad) {
            movement = "around the board";
            alternative = "with the left stick.";
        }
    }
    return instructions(original, {"Move the cursor", movement, alternative,
                                   "Hold " + speed + " to", "move it faster.", select + " to decide."});
}

const u8* buttonPrompt(u8 bank, u32 index, const u8* original) {
    const auto a = hints::label(ControlA);
    const Edit pressA{"the A Button", a};
    const Edit highlightA{"the \x13" "A Button", a, "\x13"};
    const Edit nextA{" the\n\x13" "A Button", a, "\n\x13"};
    switch (bank) {
    case 3:
        if (index == 2) return substitute(original, {{"The A button let's", a, {}, " lets"}});
        if (index == 167) return substitute(original, {{"The A Button", a}});
        break;
    case 6:
        if (index == 70 || index == 71) {
            const auto cancel = compact(hints::label(ControlB));
            if (cancel.empty() || cancel.size() > 8) return original;
            return instructions(original, {"GBA links do not", "work on desktop.", cancel + " cancels.",
                                           "No data was sent.", "Press " + cancel, "to return."});
        }
        break;
    case 8:
        if (index == 4) return substitute(original, {{"The A button", a}});
        break;
    case 35:
        if (index == 9) return substitute(original, {highlightA});
        break;
    case 41:
        if (index == 213 || index == 214) return substitute(original, {pressA});
        if (index == 240) return substitute(original, {{"R Button", hints::rightTriggerLabel()}, {"A Button", a}});
        if (index == 243) return substitute(original, {{"START", hints::label(ControlStart)}});
        break;
    case 51:
        if ((index >= 196 && index <= 199) || index == 215 || index == 218 || index == 220 ||
            index == 222 || index == 420) return substitute(original, {highlightA});
        if (index == 437) return substitute(original, {nextA});
        break;
    case 52:
        if (index == 0) return substitute(original, {highlightA});
        if (index == 11) return substitute(original, {nextA});
        if (index == 27) return boardTutorial(original);
        break;
    case 62:
        if (index >= 265 && index <= 273 && index != 270) return substitute(original, {pressA});
        break;
    }
    return original;
}
} // namespace

void setDesktopMessages(bool value) {
    enabled = value;
}

const u8* desktopMessage(u8 bank, u32 index, const u8* original) {
    if (!enabled) return original;
    if (bank != 41) return buttonPrompt(bank, index, original);
    switch (index) {
    case 142: return saving.data();
    case 143: return creating.data();
    case 146: return start.data();
    case 147: return createFailed.data();
    case 151: return skip.data();
    case 158: return create.data();
    case 161: return replace.data();
    case 167: return writeFailed.data();
    case 174: return empty.data();
    case 175: return missing.data();
    default: return buttonPrompt(bank, index, original);
    }
}
} // namespace awl
