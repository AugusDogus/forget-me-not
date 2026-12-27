#include "tape.h"

#include <algorithm>
#include <charconv>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace awl {
namespace {
constexpr auto maxFrames = std::numeric_limits<std::uint32_t>::max();

bool valid(const PadInput& pad) {
    auto stick = [](float axis) { return axis >= -1 && axis <= 1; };
    auto trigger = [](float axis) { return axis >= 0 && axis <= 1; };
    return !(pad.buttons & ~PadPhysicalMask) && stick(pad.stickX) && stick(pad.stickY) &&
           stick(pad.cStickX) && stick(pad.cStickY) && trigger(pad.triggerL) && trigger(pad.triggerR);
}

bool number(std::string_view token, auto& value, auto... options) {
    const char* end = token.data() + token.size();
    const auto result = std::from_chars(token.data(), end, value, options...);
    return result.ec == std::errc{} && result.ptr == end;
}

} // namespace

Tape::Tape(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open input tape " + path.string());
    }
    std::string line;
    std::size_t index = 0;
    while (std::getline(input, line)) {
        ++index;
        std::istringstream row(line.substr(0, line.find('#')));
        row.imbue(std::locale::classic());
        std::string token;
        if (!(row >> token)) {
            continue;
        }
        auto error = [&](const char* reason) {
            return std::runtime_error(path.string() + ":" + std::to_string(index) + ": " + reason);
        };
        std::uint32_t count;
        if (!number(token, count) || !count || count > maxFrames - frames()) {
            throw error("Expected a positive frame count with at most 4294967295 frames in total");
        }
        PadInput pad;
        if (!(row >> token)) {
            throw error("Expected a button mask and six axes after the frame count");
        }
        std::string_view mask(token);
        const bool hex = mask.starts_with("0x") || mask.starts_with("0X");
        if (hex) {
            mask.remove_prefix(2);
        }
        if (!number(mask, pad.buttons, hex ? 16 : 10) || (pad.buttons & ~PadPhysicalMask)) {
            throw error("Expected a decimal or 0x-prefixed GameCube button mask");
        }
        for (auto axis : {&pad.stickX, &pad.stickY, &pad.cStickX, &pad.cStickY, &pad.triggerL, &pad.triggerR}) {
            if (!(row >> token) || !number(token, *axis)) {
                throw error("Expected four stick coordinates and two trigger values");
            }
        }
        if (!valid(pad) || (row >> token)) {
            throw error("Expected exactly four stick coordinates in [-1,1] and two triggers in [0,1]");
        }
        runs.push_back({frames() + count, pad});
    }
    if (input.bad()) {
        throw std::runtime_error("Cannot read input tape " + path.string());
    }
    if (runs.empty()) {
        throw std::runtime_error("No controller frames in input tape " + path.string());
    }
}

std::uint32_t Tape::frames() const {
    return runs.empty() ? 0 : runs.back().end;
}

PadInput Tape::at(std::uint32_t frame) const {
    const auto found = std::ranges::upper_bound(runs, frame, {}, &Run::end);
    return found == runs.end() ? PadInput{} : found->input;
}

Recorder::Recorder(const std::filesystem::path& path) : path(path), output(path) {
    if (!output) {
        throw std::runtime_error("Cannot create input tape " + path.string());
    }
    output.imbue(std::locale::classic());
    output << "# frames buttons stickX stickY cStickX cStickY triggerL triggerR\n"
           << std::setprecision(std::numeric_limits<float>::max_digits10);
}

void Recorder::append(const PadInput& input) {
    if (!output.is_open()) {
        throw std::logic_error("Cannot append to a finished input tape");
    }
    if (!valid(input)) {
        throw std::runtime_error("Invalid controller buttons or axes while recording " + path.string());
    }
    if (total == maxFrames) {
        throw std::runtime_error("Input tape reached the 4294967295 frame limit at " + path.string());
    }
    if (duration && input != previous) {
        writeRun();
    }
    previous = input;
    ++duration;
    ++total;
}

void Recorder::writeRun() {
    output << duration << " 0x" << std::hex << previous.buttons << std::dec
           << ' ' << previous.stickX << ' ' << previous.stickY
           << ' ' << previous.cStickX << ' ' << previous.cStickY
           << ' ' << previous.triggerL << ' ' << previous.triggerR << '\n';
    if (!output) {
        throw std::runtime_error("Cannot write input tape " + path.string() + ". Check free space.");
    }
    duration = 0;
}

void Recorder::finish() {
    if (!total) {
        throw std::runtime_error("No frames recorded in " + path.string() + ". Run at least one game frame.");
    }
    if (duration) {
        writeRun();
    }
    output.close();
    if (!output) {
        throw std::runtime_error("Cannot finish input tape " + path.string() + ". Check free space.");
    }
}

} // namespace awl
