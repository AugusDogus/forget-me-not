#include "sdk/particles.h"
#include "sdk/particles_hal.h"
#include "bytes.h"

#include <array>
#include <cstring>
#include <memory>
#include <vector>

extern "C" s32 psTexGroupCounts[64];

namespace {
using awl::Bytes;
using awl::be16;
using awl::be32;
using awl::slice;

// The two GYWEE9 banks use HAL version 0x43. Widen the command and texture
// tables while keeping inline opcodes and tiled texture data in disc order.
struct Bank {
    std::vector<u8> code;
    std::vector<HSD_psCmdList*> commands;
    std::vector<s32> references;
    std::vector<std::unique_ptr<u8[]>> groups;
    std::vector<HSD_psTexGroup*> textures;

    void textureGroups(Bytes data) {
        const auto count = be32(data, 0);
        if (!count || count > 256) throw std::runtime_error("Invalid TXG texture group count");
        const auto offsets = slice(data, 4, count * 4);
        for (u32 i = 0; i < count; ++i) {
            const auto at = be32(offsets, i * 4);
            const auto source = slice(data, at, 24);
            const auto frames = be32(source, 0);
            const auto format = be32(source, 4);
            const auto width = be32(source, 12);
            const auto height = be32(source, 16);
            if (!frames || frames > 256 || (format != GX_TF_IA4 && format != GX_TF_RGB5A3) ||
                !width || !height || width > 1024 || height > 1024 || be32(source, 20)) {
                throw std::runtime_error("Invalid TXG texture group " + std::to_string(i));
            }
            const auto table = slice(data, std::size_t(at) + 24, frames * 4);
            const auto tile = format == GX_TF_IA4 ? 8u : 4u;
            const auto bytes = ((width + tile - 1) / tile) * ((height + 3) / 4) * 32;
            const auto size = offsetof(HSD_psTexGroup, texTable) + frames * sizeof(void*);
            auto& buffer = groups.emplace_back(std::make_unique<u8[]>(size));
            auto* group = new (buffer.get()) HSD_psTexGroup{};
            group->num = frames;
            group->fmt = format;
            group->tlutfmt = be32(source, 8);
            group->width = width;
            group->height = height;
            for (u32 frame = 0; frame < frames; ++frame) {
                const auto image = slice(data, be32(table, 4 * frame), bytes);
                group->texTable[frame] = const_cast<u8*>(image.data());
            }
            textures.push_back(group);
        }
    }

    void commandLists(Bytes data, Bytes refs) {
        static_assert(offsetof(HSD_psCmdList, cmdList) == 0x3c);
        const auto count = be32(data, 8);
        if (!count || count > 65535) throw std::runtime_error("Invalid PTL command count");
        const auto offsets = slice(data, 12, count * 4);
        slice(refs, 0, count * 4);
        code.assign(data.begin(), data.end());
        std::size_t end = 12 + offsets.size();
        for (u32 i = 0; i < count; ++i) {
            const auto ref = be32(refs, i * 4);
            const auto at = be32(offsets, i * 4);
            const auto record = slice(data, at, sizeof(HSD_psCmdList));
            if (at < end || at % alignof(HSD_psCmdList) || ref >= count || be16(record, 2) >= textures.size()) {
                throw std::runtime_error("Invalid PTL command or texture reference at " + std::to_string(i));
            }
            end = at + record.size();
            auto* cmd = new (code.data() + at) HSD_psCmdList;
            cmd->type = be16(record, 0);
            cmd->texGroup = be16(record, 2);
            cmd->genLife = be16(record, 4);
            cmd->life = be16(record, 6);
            cmd->kind = (be32(record, 8) & 0xf1ffffff) | 0x08000000;
            for (std::size_t pos = 0xc; pos < offsetof(HSD_psCmdList, cmdList); pos += 4) {
                const auto value = awl::bef32(record, pos);
                std::memcpy(code.data() + at + pos, &value, sizeof(value));
            }
            commands.push_back(cmd);
            references.push_back(ref);
        }
    }
};

std::array<Bank, 64> banks;
} // namespace

s32 AwlLoadParticleBank(const void* commands, const void* textures, const void* references,
                        const u32 sizes[3]) {
    if (!commands || !textures || !references) throw std::runtime_error("Incomplete PTL, TXG, REF bank");
    const Bytes data(static_cast<const u8*>(commands), sizes[0]);
    const auto bank = be16(data, 2);
    if (be16(data, 0) != 0x43 || bank >= banks.size() || be32(data, 4)) {
        throw std::runtime_error("Invalid PTL bank number, version or command range");
    }
    Bank prepared;
    prepared.textureGroups(Bytes(static_cast<const u8*>(textures), sizes[1]));
    prepared.commandLists(data, Bytes(static_cast<const u8*>(references), sizes[2]));
    auto& dest = banks[bank];
    dest = std::move(prepared);
    psCmdBanks[bank] = dest.commands.data();
    psCmdCounts[bank] = static_cast<s32>(dest.commands.size());
    psRefBanks[bank] = dest.references.data();
    psTexBanks[bank] = dest.textures.data();
    psTexGroupCounts[bank] = static_cast<s32>(dest.textures.size());
    return bank;
}

void AwlUnloadParticleBank(s32 index) {
    // Texture frames borrow the game's TXG allocation until the bank is cleared.
    if (index < 0 || std::size_t(index) >= banks.size()) return;
    psCmdCounts[index] = psTexGroupCounts[index] = 0;
    psCmdBanks[index] = nullptr;
    psRefBanks[index] = nullptr;
    psTexBanks[index] = nullptr;
    banks[index] = {};
}
