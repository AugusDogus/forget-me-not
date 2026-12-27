#include <cassert>
#include <cstdio>
#include <cstring>

#include "game/EventArguments.inl"

static void boundaries() {
    CommandStack stack = {};
    stack.shift = 4;
    stack.depth = 3;
    stack.words[1] = -17;
    stack.words[2] = 15;
    stack.words[3] = -36;
    EventArgs args = {};
    ReadEventArgs(&stack, 65, &args);
    assert(stack.depth == 0);
    assert(args.values[0].integer == -2);
    assert(args.values[1].integer == 0);
    assert(args.values[2].number == -2.25f);

    // The bottom word can be read repeatedly without wrapping the stack index.
    stack.words[0] = 96;
    ReadEventArgs(&stack, 1, &args);
    assert(args.values[0].integer == 6 && args.values[1].integer == 6);
    assert(stack.depth == 0);

    u32 offsets[] = {0, 6};
    stack.offsets = offsets;
    stack.text = "first\0last";
    stack.lastString = 1;
    stack.words[0] = 16;
    ReadEventArgs(&stack, 224, &args);
    assert(std::strcmp(args.values[0].string, "last") == 0);
    stack.words[0] = 32;
    ReadEventArgs(&stack, 224, &args);
    assert(std::strcmp(args.values[0].string, "Error") == 0);

    stack.depth = 8;
    for (auto& arg : args.values) arg.integer = -1;
    ReadEventArgs(&stack, 225, &args);
    for (const auto& arg : args.values) assert(arg.integer == 0);
    assert(stack.depth == 8);
}

static void checkSignatures() {
    const u32 offsets[] = {0, 6};
    for (s32 command = 0; command < 225; ++command) {
        u8 signature[36];
        assert(std::fread(signature, 1, sizeof(signature), stdin) == sizeof(signature));
        const u8 count = signature[0];
        assert(count <= 8);
        CommandStack stack = {};
        stack.shift = 4;
        stack.lastString = 1;
        stack.offsets = offsets;
        stack.text = "first\0last";
        stack.depth = 10 + count;
        for (int i = 0; i < count; ++i) stack.words[11 + i] = (i + 1) * 16 + 6;
        EventArgs args = {};
        for (auto& arg : args.values) arg.integer = -1;
        ReadEventArgs(&stack, command, &args);
        assert(stack.depth == 10);
        for (int i = 0; i < 8; ++i) {
            const u8 kind = signature[7 + i * 4];
            assert((kind != 0) == (i < count));
            const EventArgs::Argument& arg = args.values[i];
            switch (kind) {
            case 0: assert(arg.integer == 0); break;
            case 1: assert(arg.integer == i + 1); break;
            case 2: assert(arg.number == i + 1.375f); break;
            case 3: assert(arg.string == stack.text + 6); break;
            default: assert(false);
            }
        }
    }
    assert(std::fgetc(stdin) == EOF);
}

int main(int argc, char** argv) {
    boundaries();
    if (argc == 2 && std::strcmp(argv[1], "--disc") == 0) checkSignatures();
}
