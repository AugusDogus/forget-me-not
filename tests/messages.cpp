#include <cassert>
#include "game/Message.h"

class Recorder : public Message {
public:
    Recorder() : Message(0, NULL), calls(0), last(0) {}

    int calls;
    const u8* last;

    bool Unhandled(const u8* token) override {
        ++calls;
        last = token;
        return false;
    }

    bool On2A(const u8* token) override {
        assert(*token == 0x2A);
        Unhandled(token);
        return true;
    }

    bool OnWide(const u8* token) override {
        assert((*token & 0xF0) == 0x80);
        return Unhandled(token);
    }
};

static u32 expectedLength(u8 tag) {
    switch (tag) {
    case 0x16: case 0x37: case 0x52:
        return 5;
    case 0x50: case 0x51:
        return 4;
    case 0x25: case 0x26: case 0x27: case 0x28: case 0x2A:
    case 0x2C: case 0x32: case 0x33: case 0x34: case 0x41:
        return 3;
    case 0x18: case 0x20: case 0x21: case 0x29: case 0x2B:
    case 0x35: case 0x36: case 0x38: case 0x40:
        return 2;
    default:
        return (tag & 0xF0) == 0x80 ? 2 : 1;
    }
}

static void tokens() {
    Recorder message;
    for (int tag = 0; tag < 256; ++tag) {
        const u8 token[] = {static_cast<u8>(tag), 0, 0, 0, 0, 0};
        const u32 length = expectedLength(token[0]);
        assert(message.Length(token) == length);
        assert(message.Next(token) == token + length);
        const u8* next = message.Step(token);
        assert(message.calls == tag + 1 && message.last == token);
        assert(next == (tag == 0 || tag == 0x2A ? NULL : token + length));
    }
    const u8 stream[] = {0x16, 0, 0, 0, 0, 0x8C, 0, 0x41, 0, 1, 0, 0xFF};
    int calls = message.calls;
    for (const u8* p = stream; p; p = message.Step(p)) {}
    assert(message.calls == calls + 4 && message.last == stream + 10);
}

static void operands() {
    const u32 values[] = {0xABCDEF, 91};
    Message message(2, values);
    const u8 bytePair[] = {0x2A, 0x80, 0x7F};
    assert(message.Argument(bytePair, 0) == values[0]);
    assert(message.Argument(bytePair, 1) == 0x7F);
    assert(message.Argument(bytePair, 2) == 0);
    const u8 shortPair[] = {0x51, 0x03, 0x80, 0x01};
    assert(message.Argument(shortPair, 0) == 3);
    assert(message.Argument(shortPair, 1) == 91);
    const u8 shortValue[] = {0x27, 0x12, 0x34};
    assert(message.Argument(shortValue, 0) == 0x1234);
    assert(message.Argument(shortValue, 1) == 0);
    const u8 invalid[] = {0x28, 0x80, 0x02};
    assert(message.Argument(invalid, 0) == 0);
    const u8 literal[] = {0x16, 0x80, 0, 0, 1};
    const u8 reference[] = {0x37, 0x80, 0, 0, 1};
    assert(message.Argument(literal, 0) == 0x80000001);
    assert(message.Argument(reference, 0) == 91);
    Message empty;
    assert(empty.Argument(reference, 0) == 0);
    const u8 word[] = {0x52, 0x7F, 0x00, 0x80, 0xFF};
    assert(message.Argument(word, 0) == 0x7F0080FF);
    assert(message.Argument(word, -1) == 0);
}

int main() {
    tokens();
    operands();
}
