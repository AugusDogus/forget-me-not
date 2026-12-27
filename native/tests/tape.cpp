#include "tape.h"

#include <sys/mman.h>
#include <unistd.h>

#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
using namespace awl;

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

void roundTrip(const std::string& path) {
    const PadInput walk{PadB | PadUp, -0.5678912f, 1.0f, 0.33333334f, -1.0f, 0.625f, 0.01234567f};
    const PadInput action{.buttons = PadA};
    Recorder recorder(path);
    for (int i = 0; i < 30; ++i) {
        recorder.append(walk);
    }
    recorder.append({});
    recorder.append(action);
    recorder.finish();
    const Tape tape(path);
    check(tape.frames() == 32 && tape.at(0) == walk && tape.at(29) == walk, "Recorded axes changed");
    check(tape.at(30) == PadInput{} && tape.at(31) == action && tape.at(32) == PadInput{},
          "Wrong input at run boundaries");
    std::ifstream file(path);
    std::string line;
    unsigned lines = 0;
    while (std::getline(file, line)) {
        if (!line.empty() && line.front() != '#') {
            ++lines;
        }
    }
    check(lines == 3, "Repeated samples should occupy one line");
}

void handwritten(const std::string& path) {
    std::ofstream(path) << "\n   # GameCube inputs\r\n"
                           "1 256 -.5 1. 5e-1 0 1E+0 0 # A\r\n"
                           "4294967294\t0X200 -1 0 0 0 0 1";
    const Tape tape(path);
    const auto last = std::numeric_limits<std::uint32_t>::max();
    check(tape.frames() == last && tape.at(last) == PadInput{}, "Frame count overflowed");
    check(tape.at(0) == PadInput{PadA, -0.5f, 1, 0.5f, 0, 1, 0}, "Decimal mask, axes or CRLF parsing failed");
    check(tape.at(last - 1) == PadInput{.buttons = PadB, .stickX = -1, .triggerR = 1},
          "Final unterminated run was lost");
}

void malformed(const std::string& path) {
    for (const char* text : {
             "# no frames", "0 0 0 0 0 0 0 0", "-1 0 0 0 0 0 0 0",
             "4294967296 0 0 0 0 0 0 0", "4294967295 0 0 0 0 0 0 0\n1 0 0 0 0 0 0 0",
             "1 0x10000 0 0 0 0 0 0", "1 0x 0 0 0 0 0 0", "1 256x 0 0 0 0 0 0",
             "1 0 0 0 0 0 0", "1 0 0 0 0 0 0 0 extra", "1 0 nan 0 0 0 0 0",
             "1 0 +1 0 0 0 0 0", "1 0 -0x1p-1 0 0 0 0 0", "1 0 1e-999 0 0 0 0 0",
             "1 0 .1x 0 0 0 0 0", "1 0 0,4 0 0 0 0 0", "1 0 1e 0 0 0 0 0",
             "1 0 0 0 inf 0 0 0", "1 0 0 0 0 -1.1 0 0", "1 0 0 0 0 0 -0.1 0",
         }) {
        std::ofstream(path) << text;
        rejects([&] { Tape tape(path); }, "Malformed input tape was accepted");
    }
    Recorder recorder(path);
    rejects([&] { recorder.finish(); }, "Empty recording reported success");
    rejects([&] { recorder.append({.triggerR = 1.1f}); }, "Out-of-range trigger was recorded");
    recorder.append({});
    recorder.finish();
    check(Tape(path).frames() == 1, "Rejected sample changed the recording");
    rejects([] {
        Recorder full("/dev/full");
        full.append({});
        full.finish();
    }, "Buffered recording error was ignored");
}
} // namespace

int main() {
    const int fd = memfd_create("input-tape", MFD_CLOEXEC);
    try {
        check(fd >= 0, "Cannot create a temporary input tape");
        const std::string path = "/proc/self/fd/" + std::to_string(fd);
        roundTrip(path);
        handwritten(path);
        malformed(path);
        close(fd);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
