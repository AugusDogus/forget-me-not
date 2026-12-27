#pragma once

#include "pad.h"

#include <filesystem>
#include <fstream>
#include <vector>

namespace awl {

// Each line holds a run of identical frames, optionally followed by a # comment.
// frames buttons stickX stickY cStickX cStickY triggerL triggerR
class Tape {
public:
    explicit Tape(const std::filesystem::path& path);
    std::uint32_t frames() const;
    PadInput at(std::uint32_t frame) const; // Zero-based. Neutral after the final frame.

private:
    struct Run {
        std::uint32_t end;
        PadInput input;
    };
    std::vector<Run> runs;
};

class Recorder {
public:
    explicit Recorder(const std::filesystem::path& path);
    void append(const PadInput& input);
    void finish(); // Write the final run and report any buffered I/O errors.

private:
    void writeRun();

    std::filesystem::path path;
    std::ofstream output;
    PadInput previous;
    std::uint32_t duration{}, total{};
};

} // namespace awl
