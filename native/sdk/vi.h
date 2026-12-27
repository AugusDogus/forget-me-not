#pragma once

#include "pad.h"

#include <cstdint>
#include <functional>

namespace awl::vi {

struct Frame {
    std::uint32_t number{}, retraces{}, flips{};
    PadState pad{};
};

struct Callbacks {
    // The original main loop samples once after AdvanceFrame. Input indices
    // start at zero, completed frame numbers at one.
    std::function<PadInput(std::uint32_t)> input;
    std::function<void(const Frame&)> frame;
};

void configure(Callbacks callbacks);
bool black();

// SDK hooks. VI interrupts and completed game frames have different cadences.
void retrace();
PadInput readPad();
void finishFrame(const PadState& pad);

} // namespace awl::vi
