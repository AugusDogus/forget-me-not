#include "data/desktop_messages.h"

#include <array>
#include <type_traits>

namespace awl {
namespace {
bool enabled;

// console.mes uses two-byte glyphs from the US font and single-byte spaces.
// Control operands can contain zeros, so copy those tokens by extent.
constexpr u8 slot[] = {0x29, 0};
constexpr u8 wait[] = {0x30};
constexpr u8 nextPage[] = {0x30, 0x31};
constexpr u8 askNo[] = {0x40, 1};

consteval auto encode(const auto&... parts) {
    std::array<u8, 2 * (sizeof(parts) + ...)> bytes{};
    auto out = bytes.begin();
    auto append = [&](const auto& part) {
        for (auto c : part) {
            if constexpr (std::is_same_v<decltype(c), u8>) {
                *out++ = c;
            } else if (c == '\n' || c == ' ') {
                *out++ = c == '\n' ? 1 : 2;
            } else if (c) {
                *out++ = 0x80;
                if (c >= 'A' && c <= 'Z') *out++ = c - 'A' + 11;
                else if (c >= 'a' && c <= 'z') *out++ = c - 'a' + 216;
                else if (c == '.') *out++ = 200;
                else if (c == '?') *out++ = 202;
                else throw "Unsupported desktop save message glyph";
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
} // namespace

void setDesktopMessages(bool value) {
    enabled = value;
}

const u8* desktopMessage(u8 bank, u32 index, const u8* original) {
    if (!enabled || bank != 41) return original;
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
    default: return original;
    }
}
} // namespace awl
