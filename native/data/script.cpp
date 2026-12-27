#include "data/formats.h"
#include "data/layout.h"
#include "game/ScriptState.h"

#include <cstring>

namespace awl::data {
namespace {
struct Chunk {
    Bytes source;
    std::span<u8> image;
};

void instructions(Chunk code) {
    static_assert(sizeof(ScriptInstruction) == 8);
    const auto count = be32(code.source, 0);
    if (!count || code.source.size() != 4 + count * sizeof(ScriptInstruction)) {
        throw std::runtime_error("Invalid SCR instruction count");
    }
    write(code.image, 0, count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto at = 4 + i * sizeof(ScriptInstruction);
        const auto opcode = code.source[at];
        const auto flags = code.source[at + 1];
        const auto operand = be32(code.source, at + 4);
        const bool branch = opcode >= ScriptInstruction::Jump && opcode <= ScriptInstruction::Call;
        const bool variable = opcode == ScriptInstruction::Load || opcode == ScriptInstruction::Store;
        if (opcode > ScriptInstruction::Execute || flags > 1 || (branch && operand >= count) ||
            (variable && operand >= std::extent_v<decltype(ScriptState::vars)>)) {
            throw std::runtime_error("Invalid SCR instruction at index " + std::to_string(i));
        }
        write(code.image, at + 2, be16(code.source, at + 2));
        write(code.image, at + 4, operand);
    }
}

void strings(Chunk text) {
    const auto count = be32(text.source, 0);
    const auto offsets = slice(text.source, 4, std::size_t(count) * 4);
    const auto bytes = text.source.subspan(4 + offsets.size());
    write(text.image, 0, count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto start = be32(offsets, i * 4);
        if (start >= bytes.size() || !std::memchr(bytes.data() + start, 0, bytes.size() - start)) {
            throw std::runtime_error("Missing SCR string terminator at index " + std::to_string(i));
        }
        write(text.image, 4 + i * 4, start);
    }
}
} // namespace

Buffer convertScript(Bytes data) {
    // Retail SCR counts the complete file. Tags and string bytes are literal,
    // and OPT can start immediately after an odd number of string bytes.
    if (be32(data, 0) != 0x52494646 || be32(data, 8) != 0x53435220 || be32(data, 4) != data.size()) {
        throw std::runtime_error("Invalid RIFF SCR header or size");
    }
    Buffer image(data.begin(), data.end());
    write(image, 4, be32(data, 4));
    std::size_t cursor = 12;
    auto chunk = [&](const char (&name)[5]) -> Chunk {
        const auto header = slice(data, cursor, 8);
        if (std::memcmp(header.data(), name, 4)) {
            throw std::runtime_error("Expected SCR chunk " + std::string(name) +
                                     " at byte " + std::to_string(cursor));
        }
        const auto length = be32(header, 4);
        write(image, cursor + 4, length);
        const auto at = cursor + 8;
        const auto source = slice(data, at, length);
        cursor = at + length;
        return {source, std::span(image).subspan(at, length)};
    };
    instructions(chunk("CODE"));
    if (be32(data, cursor) == 0x53545220) strings(chunk("STR "));
    const auto options = chunk("OPT ");
    if (cursor != data.size() || options.source.size() != 4 || be32(options.source, 0) >= 31) {
        throw std::runtime_error("Invalid SCR options or fixed-point shift");
    }
    write(options.image, 0, be32(options.source, 0));
    return image;
}
} // namespace awl::data
