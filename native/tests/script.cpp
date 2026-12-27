#include "data/dialogue.h"
#include "data/files.h"
#include "data/formats.h"
#include "disc.h"
#include "dolphin/arc.h"
#include "game/Clz.h"
#include "game/ScriptState.h"

#include <cstring>
#include <iostream>
#include <string>

extern "C" bool LoadRiffScript(ScriptState*, const u8*);

namespace {
using awl::be32;
using awl::Bytes;
using awl::data::Buffer;
using awl::data::convert;

void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

struct Interpreter : ScriptState {
    s32 Execute(s32) override { throw std::runtime_error("Loading a script executed an event"); }
};

void verify(Interpreter& vm, Bytes raw, Bytes image) {
    check(raw.size() == image.size() && LoadRiffScript(&vm, image.data()), "Cannot load SCR");
    check(vm.running && !vm.pc && !vm.depth && vm.shift == 7 && vm.codeCount == be32(raw, 20),
          "Script header or fixed-point shift changed");
    for (u32 i = 0; i < vm.codeCount; ++i) {
        const auto& op = vm.code[i];
        const auto at = 24 + 8 * i;
        check(op.opcode == raw[at] && op.flags == raw[at + 1] &&
                  op.reserved == awl::be16(raw, at + 2) && u32(op.operand) == be32(raw, at + 4),
              "Script opcode, flags or operand changed");
    }
    const auto next = 24 + 8 * vm.codeCount;
    if (be32(raw, next) != 0x53545220) {
        check(!vm.stringCount && !vm.stringOffsets && !vm.stringData, "Stale script strings");
        return;
    }
    check(vm.stringCount == be32(raw, next + 8), "Script string count changed");
    const auto strings = next + 12 + 4 * vm.stringCount;
    for (u32 i = 0; i < vm.stringCount; ++i) {
        check(vm.stringOffsets[i] == be32(raw, next + 12 + 4 * i), "Script string offset changed");
    }
    check(!std::memcmp(vm.stringData, raw.data() + strings, raw.size() - strings - 12),
          "Script text bytes changed");
}

void archives(const awl::Disc& disc, Interpreter& vm) {
    unsigned files = 0;
    for (const char* name : {"Common.arc", "Chapter1.arc", "Chapter2.arc", "Chapter3.arc",
                             "Chapter4.arc", "Chapter5.arc", "Chapter6.arc", "test/Script/test.arc"}) {
        auto archive = convert(disc.file(name), name).value();
        ARCHandle handle{};
        check(ARCInitHandle(archive.data(), &handle), "Cannot open event archive");
        for (u32 i = 1; i < handle.entryNum; ++i) {
            ARCFileInfo file{};
            check(ARCFastOpen(&handle, i, &file), "Cannot open event script");
            auto* source = ARCGetStartAddrInMem(&file);
            Buffer raw(ClzSize(source));
            check(!raw.empty() && DecodeClz(raw.data(), source) == raw.size(), "Event CLZ failed");
            auto image = raw;
            awl::data::convertInPlace(image.data(), image.size(), "event.sb");
            verify(vm, raw, image);
            ++files;
            ARCClose(&file);
        }
    }
    check(files == 209, "Missing compressed event scripts");
}

void chapters(const awl::Disc& disc) {
    DialogueTopic topics[kDialogueTopicCount]{};
    for (int chapter = 0; chapter < 6; ++chapter) {
        const auto conditions = "EventCondition_C0" + std::to_string(chapter) + ".arc";
        const auto source = disc.file(conditions);
        Buffer image(source.begin(), source.end());
        awl::data::convertInPlace(image.data(), image.size(), conditions.c_str());
        ARCHandle archive{};
        check(ARCInitHandle(image.data(), &archive) && archive.entryNum == 11, "Invalid event groups");
        for (u32 i = 1; i < archive.entryNum; ++i) {
            ARCFileInfo file{};
            const auto raw = disc.entry(conditions, i);
            check(ARCFastOpen(&archive, i, &file) && file.length == raw.size() &&
                      !std::memcmp(ARCGetStartAddrInMem(&file), raw.data(), raw.size()),
                  "Packed event conditions were swapped");
            ARCClose(&file);
        }
        const auto path = "NPC_NormalTalk_" + std::to_string(chapter + 1) + ".arc";
        image = convert(disc.file(path), path).value();
        check(ARCInitHandle(image.data(), &archive) && archive.entryNum == 37, "Missing dialogue");
        for (u32 i = 1; i < archive.entryNum; ++i) {
            ARCFileInfo file{};
            check(ARCFastOpen(&archive, i, &file), "Cannot open resident dialogue");
            const auto* packed = ARCGetStartAddrInMem(&file);
            Buffer raw(ClzSize(packed));
            check(DecodeClz(raw.data(), packed) == raw.size(), "Cannot decode resident dialogue");
            awl::data::decodeDialogue(topics, packed);
            for (std::size_t j = 0; j < raw.size() / sizeof(DialogueTopic); ++j) {
                const auto at = j * sizeof(DialogueTopic);
                const auto& topic = topics[j];
                check(topic.initial[0].line[0].bank == awl::be16(raw, at) &&
                          topic.initial[2].line[3].id == awl::be16(raw, at + 54) &&
                          !std::memcmp(topic.initial[2].action, raw.data() + at + 56, 4) &&
                          topic.repeat[2].line.id == awl::be16(raw, at + 74) &&
                          topic.repeat[2].action == raw[at + 76], "Dialogue IDs or actions changed");
            }
            ARCClose(&file);
        }
    }
}

void malformed(Bytes raw) {
    for (const auto at : {4u, 16u, 20u, 24u, 24u + 12 * 8 + 4, u32(raw.size() - 4)}) {
        Buffer bad(raw.begin(), raw.end());
        bad.at(at) = 0xff;
        try {
            convert(bad, "Dummy.sb");
        } catch (const std::runtime_error&) {
            continue;
        }
        throw std::runtime_error("An invalid SCR header, opcode, jump or shift reached the VM");
    }
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    Interpreter vm;
    for (auto* name : {"test/Script/test_timeschedule.sb", "test/Script/Dummy.sb"}) {
        const auto raw = disc.file(name);
        verify(vm, raw, convert(raw, name).value());
    }
    malformed(disc.file("test/Script/Dummy.sb"));
    archives(disc, vm);
    chapters(disc);
} catch (const std::exception& error) {
    std::cerr << "Script test failed. " << error.what() << '\n';
    return 1;
}
