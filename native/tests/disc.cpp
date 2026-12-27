#include "disc.h"

#include <sys/mman.h>
#include <unistd.h>

#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using awl::Disc;

void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void rejects(auto operation, const char* message) {
    try {
        operation();
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error(message);
}

void checkRetail(const Disc& disc) {
    disc.verify();
    constexpr auto end = awl::DiscImage::size;
    const auto cross = disc.bytes(128 * 1024 - 8, 16);
    const auto tail = disc.bytes(end - 1, 1);
    check(tail.size() == 1 && disc.bytes(end, 0).empty(), "Wrong end of disc");
    check(cross.data() + 4 == disc.bytes(128 * 1024 - 4, 9).data(),
          "Overlapping reads did not preserve the borrowed disc range");
    rejects([&] { disc.bytes(end, 1); }, "Read beyond the disc");
    rejects([&] { disc.bytes(16, SIZE_MAX); }, "Overflowed the disc length");
    const auto model = disc.file("boy_0.arc!boy_0.gpl");
    check(model.size() == 54395 && awl::be32(model, 0) == 0x005bbc61, "Wrong player model");
    check(model.data() == disc.entry("/BOY_0.arc", 2).data(),
          "Name and index returned different views");
    check(disc.file("test/MotionList/boy_0_MotionList.bin").size() == 10164, "Wrong DVD subdirectory");
    const auto nested = disc.file("arowana.arc!arowana.anm.arc!@");
    check(nested.size() == 1020 && nested.data() == disc.entry("arowana.arc!arowana.anm.arc", 1).data(),
          "Nested ARC offsets are relative to the wrong container");

    const auto first = disc.entry("boy_0.anm.arc", 1);
    check(first.size() == 3820 && first.data() == disc.file("boy_0.anm.arc!@").data(),
          "The first duplicate name must win");
    check(disc.entry("boy_0.anm.arc", 2).size() == 7944 &&
              disc.entry("boy_0.anm.arc", 126).size() == 3856,
          "Duplicate names lost their local FST indexes");
    check(awl::be32(disc.entry("Chapter1.arc", 1), 0) == 0x434c5a00, "CLZ should stay compressed");

    rejects([&] { disc.file("missing.arc"); }, "Missing file opened");
    rejects([&] { disc.file("test/MotionList"); }, "Directory opened as a file");
    rejects([&] { disc.file("boy_0.arc!boy_0.gpl!@"); }, "Non-ARC opened as an archive");
    rejects([&] { disc.file("boy_0.arc!"); }, "Empty archive member opened");
    rejects([&] { disc.file(std::string_view("boy_0.arc\0!", 11)); },
            "Embedded null truncated the path");
    rejects([&] { disc.entry("boy_0.anm.arc", 0); }, "Archive root opened as a file");
    rejects([&] { disc.entry("boy_0.anm.arc", 127); }, "Out-of-range entry opened");
    rejects([&] { disc.entry("boy_0.anm.arc", UINT32_MAX); }, "Large entry index wrapped");
}

// A sparse, anonymous ISO exercises invalid metadata without touching the user's dump.
void checkMalformed() {
    const int fd = memfd_create("disc-test", MFD_CLOEXEC);
    check(fd >= 0, "Cannot create sparse test image");
    const std::string path = "/proc/self/fd/" + std::to_string(fd);
    rejects([&] { Disc image(path); }, "Short image opened");
    check(ftruncate(fd, 1'459'978'240) == 0, "Cannot size sparse test image");
    std::array<std::uint8_t, 0x500> header{};
    auto word = [&](std::size_t pos, std::uint32_t value) {
        for (int shift = 24; shift >= 0; shift -= 8) {
            header.at(pos++) = static_cast<std::uint8_t>(value >> shift);
        }
    };
    auto writeHeader = [&] {
        check(pwrite(fd, header.data(), header.size(), 0) == static_cast<ssize_t>(header.size()),
              "Cannot write sparse test header");
    };
    std::memcpy(header.data(), "GYWEE9", 6);
    word(0x1c, 0xc2339f3d);
    word(0x424, 0x440);
    word(0x428, 26);
    word(0x440, 0x01000000);
    word(0x448, 2);
    word(0x450, 0x480);
    word(0x454, 0x80);
    header[0x458] = 'a';
    word(0x480, 0x55aa382d);
    word(0x484, 0x20);
    word(0x488, 26);
    word(0x48c, 0x40);
    word(0x4a0, 0x01000000);
    word(0x4a8, 2);
    word(0x4b0, 0x40);
    word(0x4b4, 0x40);
    header[0x4b8] = 'b';
    writeHeader();
    check(Disc(path).file("a!b").size() == 64, "Valid last ARC byte was rejected");

    auto open = [&] { Disc(path).entry("a", 1); };
    auto badWord = [&](std::size_t pos, std::uint32_t value, const char* reason) {
        auto valid = header;
        word(pos, value);
        writeHeader();
        rejects(open, reason);
        header = valid;
    };
    badWord(0, 0, "Wrong game ID opened");
    badWord(4, 0x45390001, "Wrong disc revision opened");
    badWord(0x1c, 0, "Invalid GameCube magic accepted");
    badWord(0x424, UINT32_MAX, "Disc table overflow accepted");
    badWord(0x448, UINT32_MAX, "Disc entry count overflow accepted");
    badWord(0x450, UINT32_MAX, "Disc file overflow accepted");
    badWord(0x488, UINT32_MAX, "ARC table overflow accepted");
    badWord(0x4ac, 2, "Past-end name offset accepted");
    badWord(0x4b0, 0x30, "ARC member overlapped its file table");
    badWord(0x4b4, 65, "ARC member escaped its archive");
    badWord(0x4b8, 0x62630000, "Unterminated archive name accepted");

    // ARC's directory traversal follows the next index to skip a whole subtree.
    word(0x44c, 0x01000000);
    word(0x450, 0);
    word(0x454, 1);
    writeHeader();
    rejects([&] { Disc image(path); }, "Self-referential directory was accepted");
    close(fd);
}
} // namespace

int main(int argc, char** argv) {
    try {
        check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
        checkMalformed();
        checkRetail(Disc(argv[1]));
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Disc test failed. " << error.what() << '\n';
        return 1;
    }
}
