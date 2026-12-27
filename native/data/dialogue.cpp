#include "data/dialogue.h"
#include "bytes.h"
#include "game/Clz.h"

namespace awl::data {

void decodeDialogue(DialogueTopic (&topics)[kDialogueTopicCount], const void* packed) {
    static_assert(sizeof(DialogueTopic) == 78);
    const auto size = packed ? ClzSize(packed) : 0;
    if (!size || size > sizeof(topics) || size % sizeof(DialogueTopic)) {
        throw std::runtime_error("Invalid resident dialogue topic table size " + std::to_string(size));
    }
    if (DecodeClz(topics, packed) != size) {
        throw std::runtime_error("Cannot decode the resident dialogue CLZ member");
    }
    // The script references 16-bit bank and message IDs. Actions are single bytes.
    auto convertLine = [](DialogueLine& line) {
        Bytes bytes(reinterpret_cast<const u8*>(&line), sizeof(line));
        line = {be16(bytes, 0), be16(bytes, 2)};
    };
    for (auto& topic : std::span(topics).first(size / sizeof(DialogueTopic))) {
        for (auto& entry : topic.initial) {
            for (auto& line : entry.line) convertLine(line);
        }
        for (auto& repeat : topic.repeat) convertLine(repeat.line);
    }
}
} // namespace awl::data
