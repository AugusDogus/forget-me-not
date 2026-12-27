#include "dolphin/types.h"

// Crop hybrid rules use the two parent species codes.
extern "C" {
bool MatchesHybridSpecies19(u16 a, u16 b) {
    return (a & 0x400) && (b & 0x400) && (a & 0x9C0) && (b & 0x9C0);
}

bool MatchesHybridSpecies50(u16 a, u16 b) {
    return (a & 0x80) && (b & 0x80) && ((a & 0xA00) || (b & 0xA00)) &&
           ((a & 0x1560) || (b & 0x1560));
}

bool MatchesHybridSpecies51(u16 a, u16 b) {
    return (a & 0x20) && (b & 0x20) && ((a | b) & 0x800) && ((a | b) & 0x280);
}

bool MatchesHybridSpecies21(u16 a, u16 b) {
    return (a & 0x1000) && (b & 0x1000) && (a & 0xDC0) && (b & 0xDC0);
}

bool MatchesHybridSpecies52(u16 a, u16 b) {
    bool matches = false;
    if ((a & 0x80) && (b & 0x80)) {
        s32 shared = a & b;
        if (!(shared & 0x20) && !(shared & 0x1000) && ((a | b) & 0x1020) && ((a | b) & 0x1560)) {
            matches = true;
        }
    }
    return matches;
}

bool MatchesHybridSpecies22(u16 a, u16 b) {
    s32 combined = a | b;
    return combined == 0x1540 ||
           ((a & 0x1000) && (b & 0x1000) && (combined & 0x200) && (combined & 0x500)) ||
           ((a & 0x100) && (b & 0x100) && (combined & 0x200) && (combined & 0x1400)) ||
           ((a & 0x400) && (b & 0x400) && (a & 0x1320) && (b & 0x1320));
}

bool MatchesHybridSpecies53(u16 a, u16 b) {
    return (a & 0x200) && (b & 0x200) && (a & 0x15E0) && (b & 0x15E0);
}

bool MatchesHybridSpecies23(u16 a, u16 b) {
    return (a & 0x100) && (b & 0x100) && ((a | b) & 0x880) == 0x880;
}

bool MatchesHybridSpecies24(u16 a, u16 b) {
    return (a & 0x40) && (b & 0x40) && ((a | b) & 0x900) == 0x900;
}

bool MatchesHybridSpecies55(u16 a, u16 b) {
    return ((a & 0x80) && (b & 0x80) && ((a | b) & 0xA00) == 0xA00) ||
           ((a & 0x100) && (b & 0x100) && ((a | b) & 0x220) == 0x220);
}

bool MatchesHybridSpecies25(u16 a, u16 b) {
    return (a & 0x800) && (b & 0x800) && ((a | b) & 0x140) == 0x140;
}

bool MatchesHybridSpecies56(u16 a, u16 b) {
    return (a & 0x20) && (b & 0x20) && (a & 0x1540) && (b & 0x1540);
}

bool MatchesHybridSpecies57(u16 a, u16 b) {
    return (a & 0x800) && (b & 0x800) && ((a | b) & 0xA0) == 0xA0;
}

bool MatchesHybridSpecies27(u16 a, u16 b) {
    return (a & 0x80) && (b & 0x80) && (a & 0x540) && (b & 0x540);
}

bool MatchesHybridSpecies58(u16 a, u16 b) {
    return (a & 0x800) && (b & 0x800) && ((a | b) & 0x200) && ((a | b) & 0xA0);
}

bool MatchesHybridSpecies30(u16 a, u16 b) {
    return (a & 0x40) && (b & 0x40) && ((a | b) & 0x100) && ((a | b) & 0x880);
}

bool MatchesHybridSpecies31(u16 a, u16 b) {
    return (a & 0x100) && (b & 0x100) && ((a | b) & 0x40) && ((a | b) & 0x880);
}

bool MatchesHybridSpecies76(u16 a, u16 b) {
    return ((a & 1) && (b & 1) && ((a | b) & 0x14) == 0x14) ||
           ((a & 4) && (b & 4) && ((a | b) & 0x11) == 0x11) ||
           ((a & 0x10) && (b & 0x10) && ((a | b) & 5) == 5);
}

bool MatchesHybridSpecies78(u16 a, u16 b) {
    return ((a & 1) && (b & 1) && ((a | b) & 0xA) == 0xA) ||
           ((a & 2) && (b & 2) && ((a | b) & 9) == 9) || ((a & 8) && (b & 8) && ((a | b) & 3) == 3);
}

bool MatchesHybridSpecies79(u16 a, u16 b) {
    return ((a & 2) && (b & 2) && ((a | b) & 0x18) == 0x18) ||
           ((a & 8) && (b & 8) && ((a | b) & 0x12) == 0x12) ||
           ((a & 0x10) && (b & 0x10) && ((a | b) & 0xA) == 0xA);
}

bool MatchesHybridSpecies83(u16 a, u16 b) {
    return (a & 4) && (b & 4) &&
           (((a | b) & 0x18) == 0x18 || ((a | b) & 0x12) == 0x12 || ((a | b) & 0xA) == 0xA);
}
}
