#include "game/Clz.h"

static u8* DecodeBlock(u8* dest, const u8* input, u32 count);

u32 ClzSize(const void* data) {
    const ClzHeader* header = static_cast<const ClzHeader*>(data);
    if (IsClz(header, 0)) {
        return header->size;
    }
    return 0;
}

int IsClz(const ClzHeader* header, u8 version) {
    if (header->magic[0] != 0x43 || header->magic[1] != 0x4C ||
        header->magic[2] != 0x5A || header->version != version) {
        return 0;
    }
    return 1;
}

struct BlockHeader {
    u32 size;
};

u32 DecodeClz(void* dest, const void* data) {
    ClzHeader header = *static_cast<const ClzHeader*>(data);
    if (!IsClz(&header, 0)) {
        return 0;
    }
    const u8* block = static_cast<const u8*>(data) + sizeof(header);
    u32 remaining = header.size;
    // Only the first block shares its stride with the file header.
    s32 step = (s32)header.stride - (s32)sizeof(header);
    u8* out = static_cast<u8*>(dest);
    while (remaining) {
        BlockHeader chunk = *reinterpret_cast<const BlockHeader*>(block);
        out = DecodeBlock(out, block + 4, chunk.size);
        remaining -= chunk.size;
        block += step;
        step = header.stride;
    }
    return header.size;
}

static u8* DecodeBlock(u8* dest, const u8* input, u32 count) {
    u32 flags = 0;
    while (count) {
        flags >>= 1;
        if (!(flags & 0xFF00)) {
            flags = *input++ | 0xFF00;
        }
        if (flags & 1) {
            s32 offset = input[0];
            s32 length = input[1];
            offset |= (length & 0xF0) << 4;
            length = (length & ~0xF0) + 3;
            input += 2;
            count -= length;
            // A copy may read bytes just written by this same match.
            s32 delta = offset - 4096;
            for (s32 i = 0; i < length; ++i) {
                dest[i] = dest[delta + i];
            }
            dest += length;
        } else {
            *dest++ = *input++;
            --count;
        }
    }
    return dest;
}
