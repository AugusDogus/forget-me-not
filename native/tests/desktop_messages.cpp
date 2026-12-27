#include "data/desktop_messages.h"
#include "disc.h"
#include "game/Message.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
void check(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

// Ignore spelling but retain every line boundary, argument, wait and choice.
std::vector<u8> layout(const u8* text, std::size_t limit) {
    Message reader;
    std::vector<u8> commands;
    unsigned columns = 0;
    for (std::size_t i = 0; i < limit;) {
        const u8* token = text + i;
        const auto length = reader.Length(token);
        check(length <= limit - i, "Truncated save prompt token");
        if (*token == 0) return commands;
        if (*token == 1) columns = 0;
        if (*token == 2 || *token == 0x29 || (*token & 0xf0) == 0x80) {
            check(++columns <= 21, "Save prompt exceeds the dialogue width");
        }
        if (*token != 2 && (*token & 0xf0) != 0x80) {
            commands.insert(commands.end(), token, token + length);
        }
        i += length;
    }
    throw std::runtime_error("Save prompt exceeds the original entry");
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a GYWEE9 ISO");
    const awl::Disc disc(argv[1]);
    const auto bank = disc.file("console.mes");
    const auto count = awl::be32(bank, 4);
    constexpr std::array<u32, 10> changed{142, 143, 146, 147, 151, 158, 161, 167, 174, 175};
    check(count > changed.back(), "Missing save prompts in console.mes");
    check(awl::desktopMessage(41, changed.front(), bank.data()) == bank.data(),
          "Desktop text must default to off");
    for (u32 i = 0; i < count; ++i) {
        const auto offset = awl::be32(bank, 8 + 4 * i);
        const auto end = i + 1 == count ? bank.size() : awl::be32(bank, 12 + 4 * i);
        const auto entry = awl::slice(bank, offset, end - offset);
        const u8* original = entry.data();
        check(awl::desktopMessage(41, i, original) == original, "Desktop text leaked into replay mode");
        awl::setDesktopMessages(true);
        check(awl::desktopMessage(51, i, original) == original, "Changed a different message bank");
        const u8* text = awl::desktopMessage(41, i, original);
        const bool replaced = std::ranges::find(changed, i) != changed.end();
        check((text != original) == replaced, "Unexpected desktop save prompt selection");
        if (replaced) {
            check(layout(original, entry.size()) == layout(text, entry.size()),
                  "Desktop prompt changed line breaks, arguments or input handling");
        }
        awl::setDesktopMessages(false);
    }
} catch (const std::exception& error) {
    std::cerr << "Desktop message test failed. " << error.what() << '\n';
    return 1;
}
