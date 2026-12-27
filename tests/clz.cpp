#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

#include "game/Clz.h"

static void blocks() {
    // Two 32-byte blocks. The second token copies from the first block,
    // then continues from the output of the copy itself.
    struct Sample {
        ClzHeader header;
        u32 first;
        u8 literals[16];
        u32 second;
        u8 match[28];
    } source = {{{'C', 'L', 'Z'}, 0, 15, 32}, 3, {0, 'a', 'b', 'c'}, 12, {1, 0xFD, 0xF9}};
    static_assert(sizeof(ClzHeader) == 12 && sizeof(Sample) == 64, "CLZ layout");
    u8 dest[16] = {};
    assert(ClzSize(&source) == 15);
    assert(DecodeClz(dest, &source) == 15);
    assert(std::memcmp(dest, "abcabcabcabcabc", sizeof(dest)) == 0);
    source.header.version = 1;
    assert(IsClz(&source.header, 1) && !ClzSize(&source));
    assert(!DecodeClz(dest, &source));
    source.header.magic[1] = 'X';
    assert(!IsClz(&source.header, 1));
}

int main(int argc, char** argv) {
    blocks();
    if (argc == 1) {
        return 0;
    }
    assert(argc == 2 && std::strcmp(argv[1], "--disc") == 0);
    // tests/clz.py only passes verified GYWEE9 files in host byte order.
    u32 length;
    while (std::fread(&length, sizeof(length), 1, stdin) == 1) {
        std::vector<u8> data(length);
        assert(std::fread(data.data(), 1, length, stdin) == length);
        std::vector<u8> out(ClzSize(data.data()));
        assert(DecodeClz(out.data(), data.data()) == out.size());
        assert(std::fwrite(out.data(), 1, out.size(), stdout) == out.size());
    }
    assert(std::feof(stdin));
}
