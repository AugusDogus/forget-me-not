#pragma once

#include <cstdint>

namespace awl {

enum PadButton : std::uint32_t {
    PadLeft = 0x0001, PadRight = 0x0002, PadDown = 0x0004, PadUp = 0x0008,
    PadZ = 0x0010, PadR = 0x0020, PadL = 0x0040,
    PadA = 0x0100, PadB = 0x0200, PadX = 0x0400, PadY = 0x0800, PadStart = 0x1000,
    // HSD synthesizes these bits from the analog channels.
    PadStickUp = 0x10000, PadStickDown = 0x20000, PadStickLeft = 0x40000, PadStickRight = 0x80000,
    PadCUp = 0x100000, PadCDown = 0x200000, PadCLeft = 0x400000, PadCRight = 0x800000,
    PadAnalogL = 0x1000000, PadAnalogR = 0x2000000,
};

inline constexpr std::uint32_t PadPhysicalMask = PadLeft | PadRight | PadDown | PadUp | PadZ |
                                                 PadR | PadL | PadA | PadB | PadX | PadY | PadStart;

// HAL updates the first port's motor immediately before sampling its input.
bool padMotorRunning();

// Host axes are in [-1, 1], positive up and right. Triggers are in [0, 1].
struct PadInput {
    std::uint32_t buttons{};
    float stickX{}, stickY{}, cStickX{}, cStickY{};
    float triggerL{}, triggerR{};

    bool operator==(const PadInput&) const = default;
};

// Preserve HSD_PadStatus field offsets for game code reading padCopyStatus.
struct PadState {
    std::uint32_t held{}, previous{}, pressed{}, repeat{}, released{};
    std::int32_t repeatCount{};
    std::int8_t rawStickX{}, rawStickY{}, rawCStickX{}, rawCStickY{};
    std::uint8_t rawTriggerL{}, rawTriggerR{}, rawA{}, rawB{};
    float stickX{}, stickY{}, cStickX{}, cStickY{};
    float triggerL{}, triggerR{}, analogA{}, analogB{};
    std::uint8_t crossDirection{}, rumble{};
    std::int8_t error{};
};

} // namespace awl
