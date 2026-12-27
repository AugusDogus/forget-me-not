#include "game/Motion.h"

// Keep the bank and clip separate. Several residents play clips from a
// different bank. Timed steps use tens of ticks and repeats use a count.
#define CLIP(bank, clip, mode, amount, flags) \
    ((u32(bank) << 25) | (u32(amount) << 14) | (flags) | (MotionStep::mode << 10) | (clip))

// A field of all ones selects the default blend or omits an optional channel.
#define OPTIONS(child, blend, expression, effect) \
    (((u32(effect) & 255) << 19) | ((u32(child) & 127) << 11) | \
     ((u32(blend) & 31) << 6) | (u32(expression) & 63))

// The two deltas are biased by nine. Each movement mode has its own
// two-bit response. The child stat amount is in tenths of a point.
#define RESIDENT(delta, mood, first, second, third, flags, stat, tenths) \
    (0x10000000u | (u32(tenths) << 21) | ((stat) << 18) | (flags) | \
     ((third) << 14) | ((second) << 12) | ((first) << 10) | (((mood) + 9) << 5) | ((delta) + 9))

#define END_MOTION {~0u, ~0u, 0}

namespace {
enum {
    DefaultOptions = OPTIONS(-1, -1, -1, -1),
    ScaleSpeed = MotionStep::ScaleSpeed,
    Flag21 = MotionStep::Flag21,
    Reverse = MotionStep::Reverse,
    CanMove = 1 << 16,
    ChildTimer = 1 << 17
};
}

extern "C" {
// The action lookup code uses this table as the base of the motion data pool.
extern const s32 residentData[23] = {3, 2, 7, 3, 1, 2, 2, 3, 3, 2, 2, 2,
                                     3, 3, 2, 3, 3, 7, 7, 1, 0, 0, 0};

// ban_0 (bank 56)
static const MotionStep ban_0_00[] = {
    {CLIP(56, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_01[] = {
    {CLIP(56, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_02[] = {
    {CLIP(56, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_03[] = {
    {CLIP(56, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_04[] = {
    {CLIP(56, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_05[] = {
    {CLIP(56, 4, Hold, 0, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_06[] = {
    {CLIP(56, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_07[] = {
    {CLIP(56, 5, Once, 0, 0), OPTIONS(-1, 15, 0, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_08[] = {
    {CLIP(56, 6, Timed, 350, 0), OPTIONS(-1, 15, 1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_09[] = {
    {CLIP(56, 7, Once, 0, 0), OPTIONS(-1, 15, 2, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_10[] = {
    {CLIP(56, 8, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_11[] = {
    {CLIP(56, 9, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_12[] = {
    {CLIP(56, 10, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_13[] = {
    {CLIP(56, 11, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_14[] = {
    {CLIP(56, 12, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_15[] = {
    {CLIP(56, 13, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_16[] = {
    {CLIP(56, 14, Hold, 0, 0), OPTIONS(3, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_17[] = {
    {CLIP(56, 15, Hold, 0, 0), OPTIONS(4, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_18[] = {
    {CLIP(56, 16, Hold, 0, 0), OPTIONS(5, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_19[] = {
    {CLIP(56, 17, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_20[] = {
    {CLIP(56, 18, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_21[] = {
    {CLIP(56, 19, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_22[] = {
    {CLIP(56, 20, Once, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ban_0_23[] = {
    {CLIP(56, 21, Once, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* banMotionSequences[24] = {
    ban_0_00, ban_0_01, ban_0_02, ban_0_03, ban_0_04, ban_0_05, ban_0_06, ban_0_07, ban_0_08,
    ban_0_09, ban_0_10, ban_0_11, ban_0_12, ban_0_13, ban_0_14, ban_0_15, ban_0_16, ban_0_17,
    ban_0_18, ban_0_19, ban_0_20, ban_0_21, ban_0_22, ban_0_23,
};

// besu_0 (bank 46)
static const MotionStep besu_0_00[] = {
    {CLIP(46, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep besu_0_01[] = {
    {CLIP(46, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep besu_0_02[] = {
    {CLIP(46, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep besu_0_03[] = {
    {CLIP(46, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep besu_0_04[] = {
    {CLIP(46, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep besu_0_05[] = {
    {CLIP(46, 4, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep besu_0_06[] = {
    {CLIP(46, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep besu_0_07[] = {
    {CLIP(46, 5, Hold, 0, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep besu_0_08[] = {
    {CLIP(46, 6, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep besu_0_09[] = {
    {CLIP(46, 4, Repeat, 1, Reverse), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep besu_0_10[] = {
    {CLIP(46, 5, Timed, 300, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* besuMotionSequences[11] = {
    besu_0_00, besu_0_01, besu_0_02, besu_0_03, besu_0_04, besu_0_05, besu_0_06, besu_0_07,
    besu_0_08, besu_0_09, besu_0_10,
};

// boy_0 (bank 0)
static const MotionStep boy_0_00[] = {
    {CLIP(0, 0, Hold, 0, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_02[] = {
    {CLIP(0, 89, Hold, 0, 0), OPTIONS(67, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_03[] = {
    {CLIP(0, 42, Hold, 0, 0), OPTIONS(25, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_04[] = {
    {CLIP(0, 0, Hold, 0, 0), OPTIONS(-1, 0, -1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_05[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, 0, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_06[] = {
    {CLIP(0, 89, Hold, 0, 0), OPTIONS(67, 0, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_07[] = {
    {CLIP(0, 42, Hold, 0, 0), OPTIONS(25, 0, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_08[] = {
    {CLIP(0, 1, Hold, 0, ScaleSpeed), OPTIONS(-1, -1, -1, 0), 7},
    END_MOTION,
};
static const MotionStep boy_0_09[] = {
    {CLIP(0, 5, Hold, 0, ScaleSpeed), OPTIONS(3, -1, -1, 0), 8},
    END_MOTION,
};
static const MotionStep boy_0_10[] = {
    {CLIP(0, 91, Hold, 0, ScaleSpeed), OPTIONS(69, -1, -1, 0), 8},
    END_MOTION,
};
static const MotionStep boy_0_11[] = {
    {CLIP(0, 112, Hold, 0, ScaleSpeed), OPTIONS(84, -1, -1, 0), 8},
    END_MOTION,
};
static const MotionStep boy_0_12[] = {
    {CLIP(0, 1, Hold, 0, ScaleSpeed | Reverse), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_13[] = {
    {CLIP(0, 5, Hold, 0, ScaleSpeed | Reverse), OPTIONS(3, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_14[] = {
    {CLIP(0, 91, Hold, 0, ScaleSpeed | Reverse), OPTIONS(69, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_15[] = {
    {CLIP(0, 112, Hold, 0, ScaleSpeed | Reverse), OPTIONS(84, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_16[] = {
    {CLIP(0, 7, Hold, 0, ScaleSpeed), OPTIONS(-1, -1, -1, 1), 64},
    END_MOTION,
};
static const MotionStep boy_0_17[] = {
    {CLIP(0, 8, Hold, 0, ScaleSpeed), OPTIONS(5, -1, -1, 1), 65},
    END_MOTION,
};
static const MotionStep boy_0_18[] = {
    {CLIP(0, 93, Hold, 0, ScaleSpeed), OPTIONS(70, -1, -1, 1), 65},
    END_MOTION,
};
static const MotionStep boy_0_19[] = {
    {CLIP(0, 113, Hold, 0, ScaleSpeed), OPTIONS(85, -1, -1, 1), 65},
    END_MOTION,
};
static const MotionStep boy_0_20[] = {
    {CLIP(0, 25, Once, 0, Flag21), DefaultOptions, 72},
    END_MOTION,
};
static const MotionStep boy_0_21[] = {
    {CLIP(0, 26, Once, 0, ScaleSpeed | Flag21), OPTIONS(-1, 1, -1, -1), 72},
    {CLIP(0, 28, Once, 0, ScaleSpeed | Flag21), DefaultOptions, 72},
    END_MOTION,
};
static const MotionStep boy_0_22[] = {
    {CLIP(0, 29, Once, 0, Flag21), DefaultOptions, 72},
    END_MOTION,
};
static const MotionStep boy_0_23[] = {
    {CLIP(0, 30, Once, 0, Flag21), OPTIONS(14, -1, -1, -1), 73},
    END_MOTION,
};
static const MotionStep boy_0_24[] = {
    {CLIP(0, 31, Once, 0, ScaleSpeed | Flag21), OPTIONS(15, 1, -1, -1), 73},
    {CLIP(0, 33, Once, 0, ScaleSpeed | Flag21), OPTIONS(17, -1, -1, -1), 73},
    END_MOTION,
};
static const MotionStep boy_0_25[] = {
    {CLIP(0, 34, Once, 0, Flag21), OPTIONS(18, -1, -1, -1), 73},
    END_MOTION,
};
static const MotionStep boy_0_26[] = {
    {CLIP(0, 94, Once, 0, Flag21), OPTIONS(71, -1, -1, -1), 73},
    END_MOTION,
};
static const MotionStep boy_0_27[] = {
    {CLIP(0, 95, Once, 0, ScaleSpeed | Flag21), OPTIONS(72, 1, -1, -1), 73},
    {CLIP(0, 97, Once, 0, ScaleSpeed | Flag21), OPTIONS(74, -1, -1, -1), 73},
    END_MOTION,
};
static const MotionStep boy_0_28[] = {
    {CLIP(0, 98, Once, 0, Flag21), OPTIONS(75, -1, -1, -1), 73},
    END_MOTION,
};
static const MotionStep boy_0_29[] = {
    {CLIP(0, 114, Once, 0, Flag21), OPTIONS(86, -1, -1, -1), 73},
    END_MOTION,
};
static const MotionStep boy_0_30[] = {
    {CLIP(0, 115, Once, 0, ScaleSpeed | Flag21), OPTIONS(87, 1, -1, -1), 73},
    {CLIP(0, 117, Once, 0, ScaleSpeed | Flag21), OPTIONS(89, -1, -1, -1), 73},
    END_MOTION,
};
static const MotionStep boy_0_31[] = {
    {CLIP(0, 118, Once, 0, Flag21), OPTIONS(90, -1, -1, -1), 73},
    END_MOTION,
};
static const MotionStep boy_0_32[] = {
    {CLIP(0, 85, Once, 0, Flag21), OPTIONS(-1, -1, 14, -1), 3},
    {CLIP(0, 18, Once, 0, Flag21), OPTIONS(-1, -1, 1, -1), 21},
    END_MOTION,
};
static const MotionStep boy_0_33[] = {
    {CLIP(0, 86, Once, 0, Flag21), OPTIONS(65, -1, 15, -1), 4},
    {CLIP(0, 19, Once, 0, Flag21), OPTIONS(12, -1, 2, -1), 2},
    END_MOTION,
};
static const MotionStep boy_0_34[] = {
    {CLIP(0, 90, Once, 0, Flag21), OPTIONS(68, -1, -1, -1), 68},
    {CLIP(0, 0, Timed, 50, Flag21), DefaultOptions, 3},
    {CLIP(0, 85, Once, 0, Flag21), OPTIONS(-1, -1, 14, -1), 3},
    {CLIP(0, 18, Once, 0, Flag21), OPTIONS(-1, -1, 1, -1), 2},
    END_MOTION,
};
static const MotionStep boy_0_35[] = {
    {CLIP(0, 122, Once, 0, Flag21), OPTIONS(93, -1, -1, -1), 69},
    {CLIP(0, 0, Timed, 50, Flag21), DefaultOptions, 3},
    {CLIP(0, 85, Once, 0, Flag21), OPTIONS(-1, -1, 14, -1), 3},
    {CLIP(0, 18, Once, 0, Flag21), OPTIONS(-1, -1, 1, -1), 2},
    END_MOTION,
};
static const MotionStep boy_0_36[] = {
    {CLIP(0, 18, Once, 0, Flag21), OPTIONS(-1, -1, 1, -1), 2},
    END_MOTION,
};
static const MotionStep boy_0_37[] = {
    {CLIP(0, 19, Once, 0, Flag21), OPTIONS(12, -1, 2, -1), 2},
    END_MOTION,
};
static const MotionStep boy_0_38[] = {
    {CLIP(0, 0, Once, 0, Flag21), DefaultOptions, 2},
    {CLIP(0, 3, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), 2},
    END_MOTION,
};
static const MotionStep boy_0_39[] = {
    {CLIP(0, 67, Once, 0, Flag21), DefaultOptions, 2},
    END_MOTION,
};
static const MotionStep boy_0_40[] = {
    {CLIP(0, 69, Once, 0, Flag21), DefaultOptions, 2},
    END_MOTION,
};
static const MotionStep boy_0_41[] = {
    {CLIP(0, 68, Once, 0, Flag21), DefaultOptions, 2},
    END_MOTION,
};
static const MotionStep boy_0_42[] = {
    {CLIP(0, 72, Once, 0, Flag21), OPTIONS(55, -1, -1, -1), 2},
    END_MOTION,
};
static const MotionStep boy_0_43[] = {
    {CLIP(0, 74, Once, 0, Flag21), OPTIONS(57, -1, -1, -1), 2},
    END_MOTION,
};
static const MotionStep boy_0_44[] = {
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 3},
    {CLIP(0, 3, Once, 0, 0), OPTIONS(1, -1, -1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_45[] = {
    {CLIP(0, 85, Once, 0, Flag21), OPTIONS(-1, -1, 14, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_46[] = {
    {CLIP(0, 86, Once, 0, Flag21), OPTIONS(65, -1, 15, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_47[] = {
    {CLIP(0, 89, Once, 0, Flag21), OPTIONS(67, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_48[] = {
    {CLIP(0, 121, Once, 0, Flag21), OPTIONS(92, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_49[] = {
    {CLIP(0, 67, Once, 0, Flag21), DefaultOptions, 9},
    END_MOTION,
};
static const MotionStep boy_0_50[] = {
    {CLIP(0, 69, Once, 0, Flag21), DefaultOptions, 10},
    END_MOTION,
};
static const MotionStep boy_0_51[] = {
    {CLIP(0, 68, Once, 0, Flag21), DefaultOptions, 22},
    END_MOTION,
};
static const MotionStep boy_0_52[] = {
    {CLIP(0, 72, Once, 0, Flag21), OPTIONS(55, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_53[] = {
    {CLIP(0, 74, Once, 0, Flag21), OPTIONS(57, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_54[] = {
    {CLIP(0, 18, Hold, 0, Flag21), OPTIONS(-1, -1, 1, -1), 21},
    END_MOTION,
};
static const MotionStep boy_0_55[] = {
    {CLIP(0, 19, Hold, 0, Flag21), OPTIONS(12, -1, 2, -1), 21},
    END_MOTION,
};
static const MotionStep boy_0_56[] = {
    {CLIP(0, 122, Once, 0, Flag21), OPTIONS(93, -1, -1, -1), 69},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 3},
    {CLIP(0, 18, Hold, 0, Flag21), OPTIONS(-1, -1, 1, -1), 21},
    END_MOTION,
};
static const MotionStep boy_0_57[] = {
    {CLIP(0, 90, Once, 0, Flag21), OPTIONS(68, -1, -1, -1), 68},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 3},
    {CLIP(0, 18, Hold, 0, Flag21), OPTIONS(-1, -1, 1, -1), 21},
    END_MOTION,
};
static const MotionStep boy_0_58[] = {
    {CLIP(0, 18, Once, 0, Flag21), OPTIONS(-1, -1, 1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_59[] = {
    {CLIP(0, 19, Once, 0, Flag21), OPTIONS(12, -1, 2, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_60[] = {
    {CLIP(0, 122, Once, 0, Flag21), OPTIONS(93, -1, -1, -1), 69},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 3},
    {CLIP(0, 18, Once, 0, Flag21), OPTIONS(-1, -1, 1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_61[] = {
    {CLIP(0, 90, Once, 0, Flag21), OPTIONS(68, -1, -1, -1), 68},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 3},
    {CLIP(0, 18, Once, 0, Flag21), OPTIONS(-1, -1, 1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_62[] = {
    {CLIP(0, 20, Once, 0, Flag21), OPTIONS(-1, -1, 3, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_63[] = {
    {CLIP(0, 21, Once, 0, Flag21), OPTIONS(13, -1, 4, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_64[] = {
    {CLIP(0, 122, Once, 0, Flag21), OPTIONS(93, -1, -1, -1), 69},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 3},
    {CLIP(0, 20, Once, 0, Flag21), OPTIONS(-1, -1, 3, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_65[] = {
    {CLIP(0, 90, Once, 0, Flag21), OPTIONS(68, -1, -1, -1), 68},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 3},
    {CLIP(0, 20, Once, 0, Flag21), OPTIONS(-1, -1, 3, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_66[] = {
    {CLIP(0, 18, Once, 0, Flag21), OPTIONS(-1, -1, 1, -1), 21},
    END_MOTION,
};
static const MotionStep boy_0_67[] = {
    {CLIP(0, 19, Once, 0, Flag21), OPTIONS(12, -1, 2, -1), 21},
    END_MOTION,
};
static const MotionStep boy_0_68[] = {
    {CLIP(0, 22, Once, 0, Flag21), OPTIONS(-1, -1, 5, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_69[] = {
    {CLIP(0, 3, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_70[] = {
    {CLIP(0, 121, Once, 0, Flag21), OPTIONS(92, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_71[] = {
    {CLIP(0, 89, Once, 0, Flag21), OPTIONS(67, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_72[] = {
    {CLIP(0, 0, Once, 0, Flag21), DefaultOptions, 3},
    {CLIP(0, 3, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_73[] = {
    {CLIP(0, 67, Once, 0, Flag21), DefaultOptions, 9},
    END_MOTION,
};
static const MotionStep boy_0_74[] = {
    {CLIP(0, 69, Once, 0, Flag21), DefaultOptions, 10},
    END_MOTION,
};
static const MotionStep boy_0_75[] = {
    {CLIP(0, 68, Once, 0, Flag21), DefaultOptions, 22},
    END_MOTION,
};
static const MotionStep boy_0_76[] = {
    {CLIP(0, 72, Once, 0, Flag21), OPTIONS(55, -1, -1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_77[] = {
    {CLIP(0, 74, Once, 0, Flag21), OPTIONS(57, -1, -1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_78[] = {
    {CLIP(0, 18, Once, 0, Flag21), OPTIONS(-1, -1, 1, -1), 21},
    END_MOTION,
};
static const MotionStep boy_0_79[] = {
    {CLIP(0, 19, Once, 0, Flag21), OPTIONS(12, -1, 2, -1), 21},
    END_MOTION,
};
static const MotionStep boy_0_80[] = {
    {CLIP(0, 22, Once, 0, Flag21), OPTIONS(-1, -1, 5, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_81[] = {
    {CLIP(0, 3, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_82[] = {
    {CLIP(0, 121, Once, 0, Flag21), OPTIONS(92, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_83[] = {
    {CLIP(0, 89, Once, 0, Flag21), OPTIONS(67, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_84[] = {
    {CLIP(0, 0, Once, 0, Flag21), DefaultOptions, 3},
    {CLIP(0, 3, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_85[] = {
    {CLIP(0, 67, Once, 0, Flag21), DefaultOptions, 9},
    END_MOTION,
};
static const MotionStep boy_0_86[] = {
    {CLIP(0, 69, Once, 0, Flag21), DefaultOptions, 10},
    END_MOTION,
};
static const MotionStep boy_0_87[] = {
    {CLIP(0, 68, Once, 0, Flag21), DefaultOptions, 22},
    END_MOTION,
};
static const MotionStep boy_0_88[] = {
    {CLIP(0, 72, Once, 0, Flag21), OPTIONS(55, -1, -1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_89[] = {
    {CLIP(0, 74, Once, 0, Flag21), OPTIONS(57, -1, -1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_90[] = {
    {CLIP(0, 0, Once, 0, Flag21), DefaultOptions, 3},
    {CLIP(0, 3, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_91[] = {
    {CLIP(0, 2, Timed, 80, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_92[] = {
    {CLIP(0, 2, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, Flag21), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_93[] = {
    {CLIP(0, 16, Once, 0, Flag21), OPTIONS(10, -1, -1, -1), 0},
    {CLIP(0, 4, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_94[] = {
    {CLIP(0, 2, Timed, 80, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_95[] = {
    {CLIP(0, 2, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, Flag21), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_96[] = {
    {CLIP(0, 17, Once, 0, Flag21), OPTIONS(11, -1, -1, -1), 0},
    {CLIP(0, 4, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_97[] = {
    {CLIP(0, 0, Timed, 10, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_98[] = {
    {CLIP(0, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_99[] = {
    {CLIP(0, 13, Once, 0, Flag21), OPTIONS(7, -1, -1, -1), 0},
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_100[] = {
    {CLIP(0, 15, Once, 0, Flag21), OPTIONS(9, -1, -1, -1), 0},
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_101[] = {
    {CLIP(0, 14, Once, 0, Flag21), OPTIONS(8, -1, -1, -1), 0},
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_102[] = {
    {CLIP(0, 4, Timed, 80, Flag21), OPTIONS(2, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_103[] = {
    {CLIP(0, 4, Hold, 0, 0), OPTIONS(2, -1, -1, -1), 0},
    {CLIP(0, 3, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_104[] = {
    {CLIP(0, 16, Timed, 60, Flag21), OPTIONS(10, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_105[] = {
    {CLIP(0, 2, Timed, 40, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_106[] = {
    {CLIP(0, 4, Timed, 80, Flag21), OPTIONS(2, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_107[] = {
    {CLIP(0, 4, Hold, 0, 0), OPTIONS(2, -1, -1, -1), 0},
    {CLIP(0, 3, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_108[] = {
    {CLIP(0, 17, Timed, 60, Flag21), OPTIONS(11, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_109[] = {
    {CLIP(0, 2, Timed, 40, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_110[] = {
    {CLIP(0, 3, Timed, 10, Flag21), OPTIONS(1, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_111[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), 0},
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_112[] = {
    {CLIP(0, 13, Timed, 60, Flag21), OPTIONS(7, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_113[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_114[] = {
    {CLIP(0, 15, Timed, 60, Flag21), OPTIONS(9, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_115[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_116[] = {
    {CLIP(0, 14, Timed, 60, Flag21), OPTIONS(8, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_117[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_118[] = {
    {CLIP(0, 89, Timed, 40, Flag21), OPTIONS(67, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_119[] = {
    {CLIP(0, 89, Hold, 0, 0), OPTIONS(67, -1, -1, -1), 0},
    {CLIP(0, 89, Timed, 40, Flag21), OPTIONS(67, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_120[] = {
    {CLIP(0, 10, Timed, 100, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_121[] = {
    {CLIP(0, 12, Once, 0, Flag21), OPTIONS(6, -1, -1, -1), 0},
    {CLIP(0, 10, Timed, 100, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_122[] = {
    {CLIP(0, 89, Timed, 70, Flag21), OPTIONS(67, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_123[] = {
    {CLIP(0, 12, Timed, 100, Flag21), OPTIONS(6, -1, -1, -1), 0},
    {CLIP(0, 10, Once, 0, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_124[] = {
    {CLIP(0, 11, Once, 0, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_125[] = {
    {CLIP(0, 12, Once, 0, Flag21), OPTIONS(6, -1, -1, -1), 0},
    {CLIP(0, 11, Once, 0, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_126[] = {
    {CLIP(0, 89, Once, 0, Flag21), OPTIONS(67, -1, -1, -1), 16},
    END_MOTION,
};
static const MotionStep boy_0_127[] = {
    {CLIP(0, 12, Once, 0, Flag21), OPTIONS(6, -1, -1, -1), 0},
    {CLIP(0, 11, Once, 0, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_128[] = {
    {CLIP(0, 10, Timed, 100, Flag21), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_129[] = {
    {CLIP(0, 3, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_130[] = {
    {CLIP(0, 89, Once, 0, Flag21), OPTIONS(67, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_131[] = {
    {CLIP(0, 42, Once, 0, Flag21), OPTIONS(25, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_132[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 0},
    {CLIP(0, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_133[] = {
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, -1), 0},
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), 0},
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_134[] = {
    {CLIP(0, 89, Timed, 40, Flag21), OPTIONS(67, -1, -1, -1), 0},
    {CLIP(0, 89, Hold, 0, 0), OPTIONS(67, -1, -1, -1), 0},
    {CLIP(0, 89, Timed, 40, Flag21), OPTIONS(67, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_135[] = {
    {CLIP(0, 42, Once, 0, 0), OPTIONS(25, -1, -1, -1), 0},
    {CLIP(0, 42, Hold, 0, 0), OPTIONS(25, -1, -1, -1), 0},
    {CLIP(0, 42, Timed, 40, Flag21), OPTIONS(25, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_136[] = {
    {CLIP(0, 2, Once, 0, Flag21), DefaultOptions, 0},
    {CLIP(0, 2, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, Flag21), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_137[] = {
    {CLIP(0, 4, Once, 0, Flag21), OPTIONS(2, -1, -1, -1), 0},
    {CLIP(0, 4, Hold, 0, 0), OPTIONS(2, -1, -1, -1), 0},
    {CLIP(0, 3, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_138[] = {
    {CLIP(0, 12, Once, 0, Flag21), OPTIONS(6, -1, -1, -1), 14},
    END_MOTION,
};
static const MotionStep boy_0_139[] = {
    {CLIP(0, 12, Once, 0, Flag21 | Reverse), OPTIONS(6, -1, -1, -1), 14},
    END_MOTION,
};
static const MotionStep boy_0_140[] = {
    {CLIP(0, 36, Once, 0, Flag21), OPTIONS(20, -1, 8, -1), 3},
    {CLIP(0, 37, Once, 0, Flag21), OPTIONS(-1, -1, 9, 16), 3},
    {CLIP(0, 23, Once, 0, Flag21), OPTIONS(-1, -1, 6, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_141[] = {
    {CLIP(0, 36, Once, 0, Flag21), OPTIONS(20, -1, 8, -1), 3},
    {CLIP(0, 37, Once, 0, Flag21), OPTIONS(-1, -1, 9, 16), 3},
    {CLIP(0, 24, Once, 0, Flag21), OPTIONS(-1, -1, 7, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_142[] = {
    {CLIP(0, 36, Once, 0, Flag21), OPTIONS(20, -1, 8, -1), 3},
    {CLIP(0, 37, Once, 0, Flag21), OPTIONS(-1, -1, 9, 16), 3},
    {CLIP(0, 119, Once, 0, Flag21), OPTIONS(-1, -1, 18, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_143[] = {
    {CLIP(0, 38, Once, 0, Flag21), OPTIONS(21, -1, -1, 15), 3},
    {CLIP(0, 23, Once, 0, Flag21), OPTIONS(-1, -1, 6, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_144[] = {
    {CLIP(0, 38, Once, 0, Flag21), OPTIONS(21, -1, -1, 15), 3},
    {CLIP(0, 24, Once, 0, Flag21), OPTIONS(-1, -1, 7, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_145[] = {
    {CLIP(0, 38, Once, 0, Flag21), OPTIONS(21, -1, -1, 15), 3},
    {CLIP(0, 119, Once, 0, Flag21), OPTIONS(-1, -1, 18, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_146[] = {
    {CLIP(0, 35, Once, 0, Flag21), OPTIONS(19, -1, -1, -1), 66},
    END_MOTION,
};
static const MotionStep boy_0_147[] = {
    {CLIP(0, 35, Once, 0, Flag21), OPTIONS(19, -1, -1, -1), 67},
    END_MOTION,
};
static const MotionStep boy_0_148[] = {
    {CLIP(0, 65, Once, 0, Flag21), OPTIONS(-1, 0, -1, -1), 88},
    END_MOTION,
};
static const MotionStep boy_0_149[] = {
    {CLIP(0, 66, Once, 0, Flag21), OPTIONS(-1, 0, -1, -1), 88},
    END_MOTION,
};
static const MotionStep boy_0_150[] = {
    {CLIP(0, 65, Once, 0, Flag21 | Reverse), DefaultOptions, 24},
    END_MOTION,
};
static const MotionStep boy_0_151[] = {
    {CLIP(0, 66, Once, 0, Flag21 | Reverse), DefaultOptions, 24},
    END_MOTION,
};
static const MotionStep boy_0_152[] = {
    {CLIP(0, 67, Hold, 0, 0), DefaultOptions, 9},
    END_MOTION,
};
static const MotionStep boy_0_153[] = {
    {CLIP(0, 67, Hold, 0, 0), OPTIONS(-1, 0, -1, -1), 9},
    END_MOTION,
};
static const MotionStep boy_0_154[] = {
    {CLIP(0, 69, Hold, 0, ScaleSpeed), DefaultOptions, 10},
    END_MOTION,
};
static const MotionStep boy_0_155[] = {
    {CLIP(0, 68, Hold, 0, 0), DefaultOptions, 22},
    END_MOTION,
};
static const MotionStep boy_0_156[] = {
    {CLIP(0, 70, Once, 0, Flag21), DefaultOptions, 23},
    END_MOTION,
};
static const MotionStep boy_0_157[] = {
    {CLIP(0, 71, Once, 0, Flag21), OPTIONS(-1, -1, 13, -1), 23},
    END_MOTION,
};
static const MotionStep boy_0_158[] = {
    {CLIP(0, 2, Timed, 40, Flag21), DefaultOptions, 68},
    {CLIP(0, 17, Timed, 40, Flag21), OPTIONS(11, -1, -1, -1), 68},
    {CLIP(0, 4, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), 68},
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_159[] = {
    {CLIP(0, 2, Timed, 40, Flag21), DefaultOptions, 69},
    {CLIP(0, 17, Timed, 40, Flag21), OPTIONS(11, -1, -1, -1), 69},
    {CLIP(0, 4, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), 69},
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_160[] = {
    {CLIP(0, 15, Timed, 40, Flag21), OPTIONS(9, -1, -1, -1), 15},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_161[] = {
    {CLIP(0, 15, Timed, 40, Flag21), OPTIONS(9, -1, -1, -1), 16},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_162[] = {
    {CLIP(0, 120, Once, 0, Flag21), OPTIONS(91, -1, -1, 31), 0},
    END_MOTION,
};
static const MotionStep boy_0_163[] = {
    {CLIP(0, 121, Hold, 0, 0), OPTIONS(92, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_164[] = {
    {CLIP(0, 122, Once, 0, Flag21), OPTIONS(93, -1, -1, 32), 0},
    END_MOTION,
};
static const MotionStep boy_0_165[] = {
    {CLIP(0, 121, Timed, 40, Flag21), OPTIONS(92, -1, -1, -1), 0},
    {CLIP(0, 121, Hold, 0, 0), OPTIONS(92, -1, -1, -1), 0},
    {CLIP(0, 121, Timed, 40, Flag21), OPTIONS(92, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_166[] = {
    {CLIP(0, 124, Once, 0, Flag21), OPTIONS(95, -1, -1, -1), 13},
    END_MOTION,
};
static const MotionStep boy_0_167[] = {
    {CLIP(0, 125, Once, 0, Flag21), OPTIONS(96, -1, -1, 33), 0},
    END_MOTION,
};
static const MotionStep boy_0_168[] = {
    {CLIP(0, 123, Once, 0, Flag21), OPTIONS(94, -1, -1, -1), 13},
    END_MOTION,
};
static const MotionStep boy_0_169[] = {
    {CLIP(0, 39, Once, 0, ScaleSpeed | Flag21), OPTIONS(22, 3, -1, 5), 93},
    {CLIP(0, 40, Timed, 200, 0), OPTIONS(23, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_170[] = {
    {CLIP(0, 39, Once, 0, ScaleSpeed | Flag21), OPTIONS(22, 3, -1, 5), 94},
    {CLIP(0, 40, Timed, 200, 0), OPTIONS(23, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_171[] = {
    {CLIP(0, 39, Once, 0, ScaleSpeed | Flag21), OPTIONS(22, 3, -1, 5), 95},
    {CLIP(0, 40, Timed, 200, 0), OPTIONS(23, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_172[] = {
    {CLIP(0, 39, Once, 0, ScaleSpeed | Flag21), OPTIONS(22, 3, -1, 5), 96},
    {CLIP(0, 40, Timed, 200, 0), OPTIONS(23, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_173[] = {
    {CLIP(0, 39, Once, 0, ScaleSpeed | Flag21), OPTIONS(22, 3, -1, 5), 97},
    {CLIP(0, 40, Timed, 200, 0), OPTIONS(23, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_174[] = {
    {CLIP(0, 48, Once, 0, ScaleSpeed | Flag21), OPTIONS(31, -1, -1, 2), 110},
    END_MOTION,
};
static const MotionStep boy_0_175[] = {
    {CLIP(0, 44, Once, 0, ScaleSpeed | Flag21), OPTIONS(27, -1, -1, 3), 98},
    {CLIP(0, 45, Timed, 200, 0), OPTIONS(28, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_176[] = {
    {CLIP(0, 44, Once, 0, ScaleSpeed | Flag21), OPTIONS(27, -1, -1, 3), 99},
    {CLIP(0, 45, Timed, 200, 0), OPTIONS(28, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_177[] = {
    {CLIP(0, 44, Once, 0, ScaleSpeed | Flag21), OPTIONS(27, -1, -1, 3), 100},
    {CLIP(0, 45, Timed, 200, 0), OPTIONS(28, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_178[] = {
    {CLIP(0, 44, Once, 0, ScaleSpeed | Flag21), OPTIONS(27, -1, -1, 4), 101},
    {CLIP(0, 45, Timed, 200, 0), OPTIONS(28, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_179[] = {
    {CLIP(0, 46, Once, 0, ScaleSpeed | Flag21), OPTIONS(29, -1, -1, 22), 98},
    {CLIP(0, 47, Timed, 50, 0), OPTIONS(30, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_180[] = {
    {CLIP(0, 46, Once, 0, ScaleSpeed | Flag21), OPTIONS(29, -1, -1, 22), 99},
    {CLIP(0, 47, Timed, 50, 0), OPTIONS(30, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_181[] = {
    {CLIP(0, 46, Once, 0, ScaleSpeed | Flag21), OPTIONS(29, -1, -1, 22), 100},
    {CLIP(0, 47, Timed, 50, 0), OPTIONS(30, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_182[] = {
    {CLIP(0, 46, Once, 0, ScaleSpeed | Flag21), OPTIONS(29, -1, -1, 22), 101},
    {CLIP(0, 47, Timed, 50, 0), OPTIONS(30, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_183[] = {
    {CLIP(0, 17, Timed, 60, Flag21), OPTIONS(11, -1, -1, -1), 110},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_184[] = {
    {CLIP(0, 13, Timed, 60, Flag21), OPTIONS(7, -1, -1, -1), 109},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_185[] = {
    {CLIP(0, 2, Timed, 40, Flag21), DefaultOptions, 3},
    {CLIP(0, 17, Timed, 60, Flag21), OPTIONS(11, -1, -1, -1), 108},
    {CLIP(0, 4, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), 108},
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_186[] = {
    {CLIP(0, 49, Timed, 40, Flag21), DefaultOptions, 13},
    {CLIP(0, 50, Once, 0, Flag21), DefaultOptions, 71},
    {CLIP(0, 49, Timed, 200, 0), DefaultOptions, 13},
    END_MOTION,
};
static const MotionStep boy_0_187[] = {
    {CLIP(0, 41, Once, 0, ScaleSpeed | Flag21), OPTIONS(24, 3, -1, 17), 103},
    {CLIP(0, 42, Timed, 200, 0), OPTIONS(25, 18, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_188[] = {
    {CLIP(0, 41, Once, 0, ScaleSpeed | Flag21), OPTIONS(24, 3, -1, 17), 104},
    {CLIP(0, 42, Timed, 200, 0), OPTIONS(25, 18, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_189[] = {
    {CLIP(0, 41, Once, 0, ScaleSpeed | Flag21), OPTIONS(24, 3, -1, 17), 105},
    {CLIP(0, 42, Timed, 200, 0), OPTIONS(25, 18, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_190[] = {
    {CLIP(0, 41, Once, 0, ScaleSpeed | Flag21), OPTIONS(24, 3, -1, 17), 106},
    {CLIP(0, 42, Timed, 200, 0), OPTIONS(25, 18, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_191[] = {
    {CLIP(0, 41, Once, 0, ScaleSpeed | Flag21), OPTIONS(24, 3, -1, 17), 107},
    {CLIP(0, 42, Timed, 200, 0), OPTIONS(25, 18, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_192[] = {
    {CLIP(0, 13, Timed, 100, Flag21), OPTIONS(7, -1, -1, -1), 13},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_193[] = {
    {CLIP(0, 13, Timed, 150, Flag21), OPTIONS(7, -1, -1, -1), 13},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_194[] = {
    {CLIP(0, 15, Timed, 100, Flag21), OPTIONS(9, -1, -1, -1), 13},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_195[] = {
    {CLIP(0, 15, Timed, 150, Flag21), OPTIONS(9, -1, -1, -1), 13},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_196[] = {
    {CLIP(0, 13, Timed, 50, Flag21), OPTIONS(7, -1, -1, -1), 67},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_197[] = {
    {CLIP(0, 4, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), 13},
    {CLIP(0, 17, Timed, 100, Flag21), OPTIONS(11, -1, -1, -1), 13},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_198[] = {
    {CLIP(0, 17, Timed, 150, Flag21), OPTIONS(11, -1, -1, -1), 13},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_199[] = {
    {CLIP(0, 84, Timed, 400, Flag21), OPTIONS(63, -1, -1, -1), 13},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_200[] = {
    {CLIP(0, 13, Timed, 50, Flag21), OPTIONS(7, -1, -1, -1), 13},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_201[] = {
    {CLIP(0, 13, Timed, 50, Flag21), OPTIONS(7, -1, -1, -1), 68},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_202[] = {
    {CLIP(0, 13, Timed, 50, Flag21), OPTIONS(7, -1, -1, -1), 68},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_203[] = {
    {CLIP(0, 6, Hold, 0, ScaleSpeed), OPTIONS(4, -1, -1, -1), 82},
    END_MOTION,
};
static const MotionStep boy_0_204[] = {
    {CLIP(0, 5, Hold, 0, ScaleSpeed), OPTIONS(3, -1, -1, -1), 82},
    END_MOTION,
};
static const MotionStep boy_0_205[] = {
    {CLIP(0, 91, Hold, 0, ScaleSpeed), OPTIONS(69, -1, -1, -1), 82},
    END_MOTION,
};
static const MotionStep boy_0_206[] = {
    {CLIP(0, 6, Hold, 0, ScaleSpeed), OPTIONS(4, -1, -1, -1), 85},
    END_MOTION,
};
static const MotionStep boy_0_207[] = {
    {CLIP(0, 5, Hold, 0, ScaleSpeed), OPTIONS(3, -1, -1, -1), 85},
    END_MOTION,
};
static const MotionStep boy_0_208[] = {
    {CLIP(0, 91, Hold, 0, ScaleSpeed), OPTIONS(69, -1, -1, -1), 85},
    END_MOTION,
};
static const MotionStep boy_0_209[] = {
    {CLIP(0, 88, Once, 0, Flag21), OPTIONS(66, -1, -1, 29), 69},
    {CLIP(0, 89, Once, 0, 0), OPTIONS(67, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_210[] = {
    {CLIP(0, 13, Timed, 200, Flag21), OPTIONS(7, -1, -1, -1), 13},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_211[] = {
    {CLIP(0, 4, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), 13},
    {CLIP(0, 16, Timed, 200, Flag21), OPTIONS(10, -1, -1, -1), 13},
    {CLIP(0, 2, Timed, 40, 0), DefaultOptions, 3},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_212[] = {
    {CLIP(0, 53, Timed, 50, Flag21), OPTIONS(35, -1, -1, -1), 81},
    {CLIP(0, 54, Timed, 200, Flag21), OPTIONS(37, -1, -1, 24), 81},
    {CLIP(0, 55, Once, 0, Flag21), OPTIONS(39, -1, -1, -1), 81},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_213[] = {
    {CLIP(0, 56, Timed, 40, Flag21), OPTIONS(41, -1, -1, -1), 84},
    {CLIP(0, 57, Timed, 50, Flag21), OPTIONS(43, -1, -1, 24), 84},
    {CLIP(0, 58, Once, 0, Flag21), OPTIONS(45, -1, -1, -1), 84},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_214[] = {
    {CLIP(0, 59, Once, 0, Flag21), OPTIONS(47, -1, -1, -1), 87},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_215[] = {
    {CLIP(0, 4, Timed, 190, Flag21), OPTIONS(2, -1, -1, -1), 4},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 3},
    END_MOTION,
};
static const MotionStep boy_0_216[] = {
    {CLIP(0, 4, Timed, 150, Flag21), OPTIONS(2, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_217[] = {
    {CLIP(0, 2, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_218[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_219[] = {
    {CLIP(0, 2, Timed, 50, Flag21), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_220[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_221[] = {
    {CLIP(0, 2, Timed, 40, 0), DefaultOptions, 3},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_222[] = {
    {CLIP(0, 51, Once, 0, Flag21), OPTIONS(32, -1, -1, -1), 74},
    END_MOTION,
};
static const MotionStep boy_0_223[] = {
    {CLIP(0, 4, Once, 0, 0), OPTIONS(2, -1, -1, -1), 69},
    {CLIP(0, 3, Once, 0, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_224[] = {
    {CLIP(0, 4, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_225[] = {
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_226[] = {
    {CLIP(0, 52, Once, 0, Flag21), OPTIONS(33, -1, -1, -1), 75},
    END_MOTION,
};
static const MotionStep boy_0_227[] = {
    {CLIP(0, 4, Timed, 40, 0), OPTIONS(2, -1, -1, -1), 4},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_228[] = {
    {CLIP(0, 2, Timed, 40, Flag21), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_229[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_230[] = {
    {CLIP(0, 2, Hold, 0, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_231[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_232[] = {
    {CLIP(0, 51, Once, 0, Flag21), OPTIONS(32, -1, -1, -1), 76},
    END_MOTION,
};
static const MotionStep boy_0_233[] = {
    {CLIP(0, 4, Timed, 40, 0), OPTIONS(2, -1, -1, -1), 68},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_234[] = {
    {CLIP(0, 4, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_235[] = {
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_236[] = {
    {CLIP(0, 52, Once, 0, Flag21), OPTIONS(33, -1, -1, -1), 77},
    END_MOTION,
};
static const MotionStep boy_0_237[] = {
    {CLIP(0, 4, Timed, 40, 0), OPTIONS(2, -1, -1, -1), 4},
    {CLIP(0, 3, Timed, 40, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_238[] = {
    {CLIP(0, 60, Timed, 40, Flag21), OPTIONS(48, -1, -1, -1), 4},
    {CLIP(0, 61, Once, 0, ScaleSpeed | Flag21), OPTIONS(50, -1, -1, 25), 78},
    {CLIP(0, 60, Timed, 40, 0), OPTIONS(48, -1, -1, 26), 4},
    END_MOTION,
};
static const MotionStep boy_0_239[] = {
    {CLIP(0, 60, Timed, 40, Flag21), OPTIONS(48, -1, -1, -1), 4},
    {CLIP(0, 61, Once, 0, ScaleSpeed | Flag21), OPTIONS(50, -1, -1, 25), 79},
    {CLIP(0, 60, Timed, 40, 0), OPTIONS(48, -1, -1, 26), 4},
    END_MOTION,
};
static const MotionStep boy_0_240[] = {
    {CLIP(0, 60, Timed, 40, Flag21), OPTIONS(48, -1, -1, -1), 4},
    {CLIP(0, 61, Once, 0, ScaleSpeed | Flag21), OPTIONS(50, -1, -1, 27), 80},
    {CLIP(0, 60, Timed, 40, 0), OPTIONS(48, -1, -1, 28), 4},
    END_MOTION,
};
static const MotionStep boy_0_241[] = {
    {CLIP(0, 62, Once, 0, Flag21), OPTIONS(52, -1, 10, -1), 19},
    END_MOTION,
};
static const MotionStep boy_0_242[] = {
    {CLIP(0, 63, Once, 0, Flag21), OPTIONS(53, -1, 11, -1), 19},
    END_MOTION,
};
static const MotionStep boy_0_243[] = {
    {CLIP(0, 64, Once, 0, Flag21), OPTIONS(54, -1, 12, -1), 19},
    END_MOTION,
};
static const MotionStep boy_0_244[] = {
    {CLIP(0, 53, Timed, 40, Flag21), OPTIONS(35, -1, -1, -1), 4},
    {CLIP(0, 54, Once, 0, Flag21), OPTIONS(37, -1, -1, 23), 20},
    {CLIP(0, 53, Timed, 40, 0), OPTIONS(35, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_245[] = {
    {CLIP(0, 56, Timed, 40, Flag21), OPTIONS(41, -1, -1, -1), 4},
    {CLIP(0, 57, Once, 0, Flag21), OPTIONS(43, -1, -1, 23), 23},
    {CLIP(0, 56, Timed, 40, 0), OPTIONS(41, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_246[] = {
    {CLIP(0, 90, Once, 0, Flag21), OPTIONS(68, -1, -1, 30), 69},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 3},
    END_MOTION,
};
static const MotionStep boy_0_247[] = {
    {CLIP(0, 3, Timed, 100, Flag21), OPTIONS(1, -1, -1, -1), 4},
    {CLIP(0, 4, Timed, 100, Flag21), OPTIONS(2, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_248[] = {
    {CLIP(0, 100, Timed, 60, Flag21), OPTIONS(76, -1, -1, -1), 0},
    {CLIP(0, 101, Once, 0, Flag21), OPTIONS(77, -1, -1, 11), 0},
    {CLIP(0, 100, Timed, 60, Flag21), OPTIONS(76, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_249[] = {
    {CLIP(0, 2, Timed, 60, Flag21), DefaultOptions, 0},
    {CLIP(0, 2, Once, 0, Flag21), OPTIONS(-1, -1, -1, 12), 0},
    {CLIP(0, 2, Timed, 60, Flag21), DefaultOptions, 0},
    {CLIP(0, 2, Once, 0, Flag21), OPTIONS(-1, -1, -1, 13), 0},
    {CLIP(0, 2, Timed, 60, Flag21), DefaultOptions, 0},
    {CLIP(0, 17, Timed, 40, Flag21), OPTIONS(11, -1, -1, -1), 0},
    {CLIP(0, 4, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), 0},
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, 14), 0},
    END_MOTION,
};
static const MotionStep boy_0_250[] = {
    {CLIP(0, 3, Timed, 40, Flag21), OPTIONS(1, -1, -1, -1), 0},
    {CLIP(0, 12, Once, 0, Flag21), OPTIONS(6, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_251[] = {
    {CLIP(0, 13, Once, 0, Flag21), OPTIONS(7, -1, -1, -1), 13},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 13},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 13},
    {CLIP(0, 0, Timed, 100, Flag21), DefaultOptions, 13},
    {CLIP(0, 13, Once, 0, Flag21), OPTIONS(7, -1, -1, -1), 13},
    {CLIP(0, 3, Once, 0, 0), OPTIONS(1, -1, -1, -1), 4},
    {CLIP(0, 13, Once, 0, Flag21), OPTIONS(7, -1, -1, -1), 13},
    {CLIP(0, 0, Timed, 100, Flag21), DefaultOptions, 13},
    {CLIP(0, 13, Once, 0, Flag21), OPTIONS(7, -1, -1, -1), 13},
    {CLIP(0, 3, Once, 0, 0), OPTIONS(1, -1, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_252[] = {
    {CLIP(0, 9, Once, 0, Flag21), OPTIONS(-1, -1, 0, -1), 70},
    END_MOTION,
};
static const MotionStep boy_0_253[] = {
    {CLIP(0, 9, Once, 0, Flag21), OPTIONS(-1, -1, 0, -1), 0},
    {CLIP(0, 2, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 17, Hold, 0, 0), OPTIONS(11, -1, -1, -1), 0},
    {CLIP(0, 13, Hold, 0, 0), OPTIONS(7, -1, -1, -1), 0},
    {CLIP(0, 16, Hold, 0, 0), OPTIONS(10, -1, -1, -1), 0},
    {CLIP(0, 79, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 2, Timed, 40, Flag21), DefaultOptions, 0},
    {CLIP(0, 17, Once, 0, 0), OPTIONS(11, -1, -1, -1), 0},
    {CLIP(0, 72, Hold, 0, 0), OPTIONS(55, -1, -1, -1), 0},
    {CLIP(0, 73, Once, 0, Flag21), OPTIONS(56, -1, -1, 21), 0},
    {CLIP(0, 74, Hold, 0, 0), OPTIONS(57, -1, -1, -1), 0},
    {CLIP(0, 75, Once, 0, Flag21), OPTIONS(58, -1, -1, -1), 0},
    {CLIP(0, 76, Once, 0, 0), OPTIONS(59, -1, -1, -1), 0},
    {CLIP(0, 77, Once, 0, Flag21), OPTIONS(60, -1, -1, -1), 0},
    {CLIP(0, 78, Hold, 0, 0), OPTIONS(61, -1, -1, -1), 0},
    {CLIP(0, 87, Once, 0, Flag21), OPTIONS(-1, -1, 16, -1), 0},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 0},
    {CLIP(0, 10, Timed, 100, Flag21), DefaultOptions, 0},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 0},
    {CLIP(0, 11, Once, 0, Flag21), DefaultOptions, 0},
    {CLIP(0, 10, Timed, 35, Flag21), DefaultOptions, 0},
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_254[] = {
    {CLIP(0, 79, Repeat, 3, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_255[] = {
    {CLIP(0, 80, Repeat, 3, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_256[] = {
    {CLIP(0, 81, Repeat, 3, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_257[] = {
    {CLIP(0, 82, Repeat, 5, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_258[] = {
    {CLIP(0, 83, Repeat, 1, Flag21), OPTIONS(62, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_259[] = {
    {CLIP(0, 72, Timed, 30, Flag21), OPTIONS(55, -1, -1, -1), 0},
    {CLIP(0, 73, Once, 0, Flag21), OPTIONS(56, -1, -1, 21), 0},
    END_MOTION,
};
static const MotionStep boy_0_260[] = {
    {CLIP(0, 74, Hold, 0, Flag21), OPTIONS(57, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_261[] = {
    {CLIP(0, 75, Once, 0, Flag21), OPTIONS(58, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_262[] = {
    {CLIP(0, 76, Hold, 0, Flag21), OPTIONS(59, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_263[] = {
    {CLIP(0, 77, Once, 0, Flag21), OPTIONS(60, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_264[] = {
    {CLIP(0, 17, Timed, 30, Flag21), OPTIONS(11, 8, -1, -1), 68},
    END_MOTION,
};
static const MotionStep boy_0_265[] = {
    {CLIP(0, 3, Timed, 30, Flag21), OPTIONS(1, 8, -1, 34), 4},
    END_MOTION,
};
static const MotionStep boy_0_266[] = {
    {CLIP(0, 17, Timed, 30, Flag21), OPTIONS(11, 8, -1, -1), 69},
    END_MOTION,
};
static const MotionStep boy_0_267[] = {
    {CLIP(0, 3, Timed, 30, Flag21), OPTIONS(1, 8, -1, 34), 4},
    END_MOTION,
};
static const MotionStep boy_0_268[] = {
    {CLIP(0, 13, Timed, 30, Flag21), OPTIONS(7, 8, -1, -1), 69},
    END_MOTION,
};
static const MotionStep boy_0_269[] = {
    {CLIP(0, 3, Timed, 30, Flag21), OPTIONS(1, 8, -1, -1), 4},
    END_MOTION,
};
static const MotionStep boy_0_270[] = {
    {CLIP(0, 13, Timed, 30, Flag21), OPTIONS(7, 8, -1, -1), 109},
    END_MOTION,
};
static const MotionStep boy_0_271[] = {
    {CLIP(0, 3, Timed, 30, Flag21), OPTIONS(1, 8, -1, 35), 4},
    END_MOTION,
};
static const MotionStep boy_0_272[] = {
    {CLIP(0, 17, Timed, 30, Flag21), OPTIONS(11, 8, -1, -1), 108},
    END_MOTION,
};
static const MotionStep boy_0_273[] = {
    {CLIP(0, 3, Timed, 30, Flag21), OPTIONS(1, 8, -1, 36), 4},
    END_MOTION,
};
static const MotionStep boy_0_274[] = {
    {CLIP(0, 110, Once, 0, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_275[] = {
    {CLIP(0, 103, Once, 0, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_276[] = {
    {CLIP(0, 104, Once, 0, Flag21), OPTIONS(79, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_277[] = {
    {CLIP(0, 105, Once, 0, Flag21), OPTIONS(80, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_278[] = {
    {CLIP(0, 106, Once, 0, Flag21), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep boy_0_279[] = {
    {CLIP(0, 107, Once, 0, Flag21), OPTIONS(81, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_280[] = {
    {CLIP(0, 108, Once, 0, Flag21), OPTIONS(82, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_281[] = {
    {CLIP(0, 78, Once, 0, Flag21), OPTIONS(61, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep boy_0_282[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 0},
    {CLIP(0, 82, Timed, 40, 0), DefaultOptions, 0},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* playerMotionSequences[283] = {
    boy_0_00, boy_0_01, boy_0_02, boy_0_03, boy_0_04, boy_0_05, boy_0_06, boy_0_07, boy_0_08,
    boy_0_09, boy_0_10, boy_0_11, boy_0_12, boy_0_13, boy_0_14, boy_0_15, boy_0_16, boy_0_17,
    boy_0_18, boy_0_19, boy_0_20, boy_0_21, boy_0_22, boy_0_23, boy_0_24, boy_0_25, boy_0_26,
    boy_0_27, boy_0_28, boy_0_29, boy_0_30, boy_0_31, boy_0_32, boy_0_33, boy_0_34, boy_0_35,
    boy_0_36, boy_0_37, boy_0_38, boy_0_39, boy_0_40, boy_0_41, boy_0_42, boy_0_43, boy_0_44,
    boy_0_45, boy_0_46, boy_0_47, boy_0_48, boy_0_49, boy_0_50, boy_0_51, boy_0_52, boy_0_53,
    boy_0_54, boy_0_55, boy_0_56, boy_0_57, boy_0_58, boy_0_59, boy_0_60, boy_0_61, boy_0_62,
    boy_0_63, boy_0_64, boy_0_65, boy_0_66, boy_0_67, boy_0_68, boy_0_69, boy_0_70, boy_0_71,
    boy_0_72, boy_0_73, boy_0_74, boy_0_75, boy_0_76, boy_0_77, boy_0_78, boy_0_79, boy_0_80,
    boy_0_81, boy_0_82, boy_0_83, boy_0_84, boy_0_85, boy_0_86, boy_0_87, boy_0_88, boy_0_89,
    boy_0_90, boy_0_91, boy_0_92, boy_0_93, boy_0_94, boy_0_95, boy_0_96, boy_0_97, boy_0_98,
    boy_0_99, boy_0_100, boy_0_101, boy_0_102, boy_0_103, boy_0_104, boy_0_105, boy_0_106,
    boy_0_107, boy_0_108, boy_0_109, boy_0_110, boy_0_111, boy_0_112, boy_0_113, boy_0_114,
    boy_0_115, boy_0_116, boy_0_117, boy_0_118, boy_0_119, boy_0_120, boy_0_121, boy_0_122,
    boy_0_123, boy_0_124, boy_0_125, boy_0_126, boy_0_127, boy_0_128, boy_0_129, boy_0_130,
    boy_0_131, boy_0_132, boy_0_133, boy_0_134, boy_0_135, boy_0_136, boy_0_137, boy_0_138,
    boy_0_139, boy_0_140, boy_0_141, boy_0_142, boy_0_143, boy_0_144, boy_0_145, boy_0_146,
    boy_0_147, boy_0_148, boy_0_149, boy_0_150, boy_0_151, boy_0_152, boy_0_153, boy_0_154,
    boy_0_155, boy_0_156, boy_0_157, boy_0_158, boy_0_159, boy_0_160, boy_0_161, boy_0_162,
    boy_0_163, boy_0_164, boy_0_165, boy_0_166, boy_0_167, boy_0_168, boy_0_169, boy_0_170,
    boy_0_171, boy_0_172, boy_0_173, boy_0_174, boy_0_175, boy_0_176, boy_0_177, boy_0_178,
    boy_0_179, boy_0_180, boy_0_181, boy_0_182, boy_0_183, boy_0_184, boy_0_185, boy_0_186,
    boy_0_187, boy_0_188, boy_0_189, boy_0_190, boy_0_191, boy_0_192, boy_0_193, boy_0_194,
    boy_0_195, boy_0_196, boy_0_197, boy_0_198, boy_0_199, boy_0_200, boy_0_201, boy_0_202,
    boy_0_203, boy_0_204, boy_0_205, boy_0_206, boy_0_207, boy_0_208, boy_0_209, boy_0_210,
    boy_0_211, boy_0_212, boy_0_213, boy_0_214, boy_0_215, boy_0_216, boy_0_217, boy_0_218,
    boy_0_219, boy_0_220, boy_0_221, boy_0_222, boy_0_223, boy_0_224, boy_0_225, boy_0_226,
    boy_0_227, boy_0_228, boy_0_229, boy_0_230, boy_0_231, boy_0_232, boy_0_233, boy_0_234,
    boy_0_235, boy_0_236, boy_0_237, boy_0_238, boy_0_239, boy_0_240, boy_0_241, boy_0_242,
    boy_0_243, boy_0_244, boy_0_245, boy_0_246, boy_0_247, boy_0_248, boy_0_249, boy_0_250,
    boy_0_251, boy_0_252, boy_0_253, boy_0_254, boy_0_255, boy_0_256, boy_0_257, boy_0_258,
    boy_0_259, boy_0_260, boy_0_261, boy_0_262, boy_0_263, boy_0_264, boy_0_265, boy_0_266,
    boy_0_267, boy_0_268, boy_0_269, boy_0_270, boy_0_271, boy_0_272, boy_0_273, boy_0_274,
    boy_0_275, boy_0_276, boy_0_277, boy_0_278, boy_0_279, boy_0_280, boy_0_281, boy_0_282,
};

// cat (bank 66)
static const MotionStep cat_00[] = {
    {CLIP(66, 0, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_01[] = {
    {CLIP(66, 1, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_02[] = {
    {CLIP(66, 2, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_03[] = {
    {CLIP(66, 3, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_04[] = {
    {CLIP(66, 4, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_05[] = {
    {CLIP(66, 5, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_06[] = {
    {CLIP(66, 6, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_07[] = {
    {CLIP(66, 7, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_08[] = {
    {CLIP(66, 8, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_09[] = {
    {CLIP(66, 9, Once, 0, ScaleSpeed), OPTIONS(-1, -1, 0, -1), 0},
    END_MOTION,
};
static const MotionStep cat_10[] = {
    {CLIP(66, 10, Once, 0, ScaleSpeed), OPTIONS(-1, -1, 1, -1), 0},
    END_MOTION,
};
static const MotionStep cat_11[] = {
    {CLIP(66, 11, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_12[] = {
    {CLIP(66, 12, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_13[] = {
    {CLIP(66, 13, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_14[] = {
    {CLIP(66, 14, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_15[] = {
    {CLIP(66, 15, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_16[] = {
    {CLIP(66, 16, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_17[] = {
    {CLIP(66, 17, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_18[] = {
    {CLIP(66, 18, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_19[] = {
    {CLIP(66, 19, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_20[] = {
    {CLIP(66, 20, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_21[] = {
    {CLIP(66, 21, Once, 0, ScaleSpeed), OPTIONS(-1, -1, 2, -1), 0},
    END_MOTION,
};
static const MotionStep cat_22[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_23[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_24[] = {
    {CLIP(0, 0, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_25[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_26[] = {
    {CLIP(66, 25, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_27[] = {
    {CLIP(66, 26, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cat_28[] = {
    {CLIP(66, 27, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* catMotionSequences[29] = {
    cat_00, cat_01, cat_02, cat_03, cat_04, cat_05, cat_06, cat_07, cat_08, cat_09, cat_10, cat_11,
    cat_12, cat_13, cat_14, cat_15, cat_16, cat_17, cat_18, cat_19, cat_20, cat_21, cat_22, cat_23,
    cat_24, cat_25, cat_26, cat_27, cat_28,
};

// cock1 (bank 62)
static const MotionStep cock1_00[] = {
    {CLIP(62, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_01[] = {
    {CLIP(62, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_02[] = {
    {CLIP(62, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_03[] = {
    {CLIP(62, 3, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_04[] = {
    {CLIP(62, 4, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_05[] = {
    {CLIP(62, 5, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_06[] = {
    {CLIP(62, 6, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_07[] = {
    {CLIP(62, 7, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_08[] = {
    {CLIP(62, 8, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_09[] = {
    {CLIP(62, 9, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_10[] = {
    {CLIP(62, 10, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_11[] = {
    {CLIP(62, 11, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_12[] = {
    {CLIP(62, 12, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_13[] = {
    {CLIP(62, 13, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_14[] = {
    {CLIP(62, 14, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_15[] = {
    {CLIP(62, 15, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_16[] = {
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 2, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 3, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 13, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 13, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(62, 9, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 2, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(62, 6, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 2, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(62, 12, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 2, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(62, 15, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 2, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 2, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(62, 11, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(62, 8, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(62, 4, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(62, 5, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(62, 10, Once, 0, 0), DefaultOptions, 0},
    {CLIP(62, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cock1_17[] = {
    {CLIP(62, 16, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* chickenMotionSequences[18] = {
    cock1_00, cock1_01, cock1_02, cock1_03, cock1_04, cock1_05, cock1_06, cock1_07, cock1_08,
    cock1_09, cock1_10, cock1_11, cock1_12, cock1_13, cock1_14, cock1_15, cock1_16, cock1_17,
};

// cow0 (bank 58)
static const MotionStep cow0_00[] = {
    {CLIP(58, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_01[] = {
    {CLIP(58, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_02[] = {
    {CLIP(58, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_03[] = {
    {CLIP(58, 3, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_04[] = {
    {CLIP(58, 4, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_05[] = {
    {CLIP(58, 5, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_06[] = {
    {CLIP(58, 6, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_07[] = {
    {CLIP(58, 7, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_08[] = {
    {CLIP(58, 8, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_09[] = {
    {CLIP(58, 9, Once, 0, 0), OPTIONS(-1, -1, 0, -1), 0},
    END_MOTION,
};
static const MotionStep cow0_10[] = {
    {CLIP(58, 10, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_11[] = {
    {CLIP(58, 11, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_12[] = {
    {CLIP(58, 12, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_13[] = {
    {CLIP(58, 13, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_14[] = {
    {CLIP(58, 14, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_15[] = {
    {CLIP(58, 15, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow0_16[] = {
    {CLIP(58, 16, Once, 0, 0), OPTIONS(-1, -1, 1, -1), 0},
    END_MOTION,
};
static const MotionStep cow0_17[] = {
    {CLIP(58, 17, Once, 0, 0), DefaultOptions, 0},
    {CLIP(58, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(58, 18, Once, 0, 0), DefaultOptions, 0},
    {CLIP(58, 3, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* cowMotionSequences0[18] = {
    cow0_00, cow0_01, cow0_02, cow0_03, cow0_04, cow0_05, cow0_06, cow0_07, cow0_08, cow0_09,
    cow0_10, cow0_11, cow0_12, cow0_13, cow0_14, cow0_15, cow0_16, cow0_17,
};

// cow1 (bank 59)
static const MotionStep cow1_00[] = {
    {CLIP(59, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_01[] = {
    {CLIP(59, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_02[] = {
    {CLIP(59, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_03[] = {
    {CLIP(59, 3, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_04[] = {
    {CLIP(59, 4, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_05[] = {
    {CLIP(59, 5, Once, 0, 0), OPTIONS(-1, -1, 0, -1), 0},
    END_MOTION,
};
static const MotionStep cow1_06[] = {
    {CLIP(59, 6, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_07[] = {
    {CLIP(59, 7, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_08[] = {
    {CLIP(59, 8, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_09[] = {
    {CLIP(59, 9, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_10[] = {
    {CLIP(59, 10, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_11[] = {
    {CLIP(59, 11, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_12[] = {
    {CLIP(59, 12, Once, 0, 0), OPTIONS(-1, -1, 1, -1), 0},
    END_MOTION,
};
static const MotionStep cow1_13[] = {
    {CLIP(59, 13, Once, 0, 0), OPTIONS(-1, -1, 2, -1), 0},
    END_MOTION,
};
static const MotionStep cow1_14[] = {
    {CLIP(59, 14, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_15[] = {
    {CLIP(59, 15, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_16[] = {
    {CLIP(59, 16, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_17[] = {
    {CLIP(59, 17, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_18[] = {
    {CLIP(59, 18, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_19[] = {
    {CLIP(59, 19, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_20[] = {
    {CLIP(59, 20, Once, 0, 0), OPTIONS(-1, -1, 3, -1), 0},
    END_MOTION,
};
static const MotionStep cow1_21[] = {
    {CLIP(59, 21, Once, 0, 0), OPTIONS(-1, -1, 4, -1), 0},
    END_MOTION,
};
static const MotionStep cow1_22[] = {
    {CLIP(59, 22, Once, 0, 0), OPTIONS(-1, -1, 5, -1), 0},
    END_MOTION,
};
static const MotionStep cow1_23[] = {
    {CLIP(59, 23, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_24[] = {
    {CLIP(59, 24, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_25[] = {
    {CLIP(59, 25, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_26[] = {
    {CLIP(59, 26, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_27[] = {
    {CLIP(59, 27, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_28[] = {
    {CLIP(59, 28, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_29[] = {
    {CLIP(59, 29, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_30[] = {
    {CLIP(59, 30, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_31[] = {
    {CLIP(59, 31, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_32[] = {
    {CLIP(59, 32, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_33[] = {
    {CLIP(59, 33, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_34[] = {
    {CLIP(59, 34, Once, 0, 0), OPTIONS(-1, -1, 6, -1), 0},
    END_MOTION,
};
static const MotionStep cow1_35[] = {
    {CLIP(59, 35, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_36[] = {
    {CLIP(59, 36, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep cow1_37[] = {
    {CLIP(59, 37, Once, 0, 0), DefaultOptions, 0},
    {CLIP(59, 0, Hold, 0, 0), DefaultOptions, 0},
    {CLIP(59, 38, Once, 0, 0), DefaultOptions, 0},
    {CLIP(59, 3, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* cowMotionSequences1[38] = {
    cow1_00, cow1_01, cow1_02, cow1_03, cow1_04, cow1_05, cow1_06, cow1_07, cow1_08, cow1_09,
    cow1_10, cow1_11, cow1_12, cow1_13, cow1_14, cow1_15, cow1_16, cow1_17, cow1_18, cow1_19,
    cow1_20, cow1_21, cow1_22, cow1_23, cow1_24, cow1_25, cow1_26, cow1_27, cow1_28, cow1_29,
    cow1_30, cow1_31, cow1_32, cow1_33, cow1_34, cow1_35, cow1_36, cow1_37,
};

// dar_0 (bank 71)
static const MotionStep dar_0_00[] = {
    {CLIP(71, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dar_0_01[] = {
    {CLIP(71, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dar_0_02[] = {
    {CLIP(71, 2, Repeat, 1, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* darActorMotionSequences[3] = {
    dar_0_00, dar_0_01, dar_0_02,
};

// daril_0 (bank 26)
static const MotionStep daril_0_00[] = {
    {CLIP(26, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep daril_0_01[] = {
    {CLIP(26, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep daril_0_02[] = {
    {CLIP(26, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep daril_0_03[] = {
    {CLIP(26, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep daril_0_04[] = {
    {CLIP(26, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep daril_0_05[] = {
    {CLIP(26, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep daril_0_06[] = {
    {CLIP(26, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep daril_0_07[] = {
    {CLIP(26, 5, Once, 0, 0), OPTIONS(-1, -1, 0, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep daril_0_08[] = {
    {CLIP(26, 6, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 0, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep daril_0_09[] = {
    {CLIP(26, 7, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* darilMotionSequences[10] = {
    daril_0_00, daril_0_01, daril_0_02, daril_0_03, daril_0_04, daril_0_05, daril_0_06, daril_0_07,
    daril_0_08, daril_0_09,
};

// dog0 and dog1 share these sequences.
static const MotionStep dog_00[] = {
    {CLIP(65, 0, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_01[] = {
    {CLIP(65, 1, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_02[] = {
    {CLIP(65, 2, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_03[] = {
    {CLIP(65, 3, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_04[] = {
    {CLIP(65, 4, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_05[] = {
    {CLIP(65, 5, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_06[] = {
    {CLIP(0, 0, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_07[] = {
    {CLIP(65, 6, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_08[] = {
    {CLIP(65, 7, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_09[] = {
    {CLIP(65, 8, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_10[] = {
    {CLIP(65, 9, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_11[] = {
    {CLIP(65, 10, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_12[] = {
    {CLIP(65, 11, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_13[] = {
    {CLIP(65, 12, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_14[] = {
    {CLIP(65, 13, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_15[] = {
    {CLIP(0, 0, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_16[] = {
    {CLIP(0, 0, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_17[] = {
    {CLIP(0, 0, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_18[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_19[] = {
    {CLIP(65, 14, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_20[] = {
    {CLIP(0, 0, Hold, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_21[] = {
    {CLIP(65, 15, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_22[] = {
    {CLIP(65, 16, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_23[] = {
    {CLIP(65, 17, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_24[] = {
    {CLIP(65, 18, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_25[] = {
    {CLIP(65, 19, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_26[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep dog_27[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* dogMotionSequences[28] = {
    dog_00, dog_01, dog_02, dog_03, dog_04, dog_05, dog_06, dog_07, dog_08, dog_09, dog_10, dog_11,
    dog_12, dog_13, dog_14, dog_15, dog_16, dog_17, dog_18, dog_19, dog_20, dog_21, dog_22, dog_23,
    dog_24, dog_25, dog_26, dog_27,
};

// duck1 (bank 63)
static const MotionStep duck1_00[] = {
    {CLIP(63, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_01[] = {
    {CLIP(63, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_02[] = {
    {CLIP(63, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_03[] = {
    {CLIP(63, 3, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_04[] = {
    {CLIP(63, 4, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_05[] = {
    {CLIP(63, 6, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_06[] = {
    {CLIP(63, 7, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_07[] = {
    {CLIP(63, 10, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_08[] = {
    {CLIP(63, 11, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_09[] = {
    {CLIP(63, 8, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_10[] = {
    {CLIP(63, 12, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_11[] = {
    {CLIP(63, 13, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_12[] = {
    {CLIP(63, 14, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_13[] = {
    {CLIP(63, 16, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_14[] = {
    {CLIP(63, 17, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_15[] = {
    {CLIP(63, 5, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep duck1_16[] = {
    {CLIP(63, 18, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* duckMotionSequences[17] = {
    duck1_00, duck1_01, duck1_02, duck1_03, duck1_04, duck1_05, duck1_06, duck1_07, duck1_08,
    duck1_09, duck1_10, duck1_11, duck1_12, duck1_13, duck1_14, duck1_15, duck1_16,
};

// flora_0 (bank 45)
static const MotionStep flora_0_00[] = {
    {CLIP(37, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep flora_0_01[] = {
    {CLIP(37, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep flora_0_02[] = {
    {CLIP(37, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep flora_0_03[] = {
    {CLIP(37, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep flora_0_04[] = {
    {CLIP(37, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep flora_0_05[] = {
    {CLIP(37, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep flora_0_06[] = {
    {CLIP(37, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep flora_0_07[] = {
    {CLIP(45, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep flora_0_08[] = {
    {CLIP(45, 1, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep flora_0_09[] = {
    {CLIP(37, 0, Timed, 150, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep flora_0_10[] = {
    {CLIP(37, 4, Repeat, 1, Reverse), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* floraMotionSequences[11] = {
    flora_0_00, flora_0_01, flora_0_02, flora_0_03, flora_0_04, flora_0_05, flora_0_06, flora_0_07,
    flora_0_08, flora_0_09, flora_0_10,
};

// gafa_0 (bank 40)
static const MotionStep gafa_0_00[] = {
    {CLIP(40, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_0_01[] = {
    {CLIP(40, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_0_02[] = {
    {CLIP(40, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_0_03[] = {
    {CLIP(40, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_0_04[] = {
    {CLIP(40, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_0_05[] = {
    {CLIP(40, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_0_06[] = {
    {CLIP(40, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_0_07[] = {
    {CLIP(40, 5, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_0_08[] = {
    {CLIP(40, 0, Timed, 100, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* gafaMotionSequences0[9] = {
    gafa_0_00, gafa_0_01, gafa_0_02, gafa_0_03, gafa_0_04, gafa_0_05, gafa_0_06, gafa_0_07,
    gafa_0_08,
};

// gari_0 (bank 24)
static const MotionStep gari_0_00[] = {
    {CLIP(24, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_01[] = {
    {CLIP(24, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_02[] = {
    {CLIP(24, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_03[] = {
    {CLIP(24, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_04[] = {
    {CLIP(24, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_05[] = {
    {CLIP(24, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_06[] = {
    {CLIP(24, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_07[] = {
    {CLIP(24, 5, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(0, 3, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_08[] = {
    {CLIP(24, 6, Once, 0, 0), OPTIONS(-1, -1, 0, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_09[] = {
    {CLIP(24, 7, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_10[] = {
    {CLIP(24, 8, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_11[] = {
    {CLIP(24, 9, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_12[] = {
    {CLIP(24, 10, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_13[] = {
    {CLIP(24, 11, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_14[] = {
    {CLIP(24, 12, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_15[] = {
    {CLIP(24, 13, Hold, 0, 0), OPTIONS(3, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_16[] = {
    {CLIP(24, 14, Hold, 0, 0), OPTIONS(4, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_17[] = {
    {CLIP(24, 15, Hold, 0, 0), OPTIONS(5, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_18[] = {
    {CLIP(24, 16, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_19[] = {
    {CLIP(24, 17, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_20[] = {
    {CLIP(24, 18, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_21[] = {
    {CLIP(24, 19, Hold, 0, 0), OPTIONS(6, -1, -1, -1), RESIDENT(0, 4, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_22[] = {
    {CLIP(24, 20, Once, 0, 0), OPTIONS(7, -1, -1, -1), RESIDENT(0, 4, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_23[] = {
    {CLIP(24, 21, Hold, 0, 0), OPTIONS(8, -1, -1, -1), RESIDENT(0, 4, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_24[] = {
    {CLIP(24, 20, Once, 0, Reverse), OPTIONS(7, -1, -1, -1), RESIDENT(0, 4, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_25[] = {
    {CLIP(24, 22, Once, 0, 0), DefaultOptions, RESIDENT(0, 4, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(24, 5, Hold, 0, 0), DefaultOptions, RESIDENT(0, 3, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_26[] = {
    {CLIP(24, 22, Once, 0, Reverse), DefaultOptions, RESIDENT(0, 3, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(24, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_27[] = {
    {CLIP(24, 4, Repeat, 1, Reverse), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_28[] = {
    {CLIP(24, 0, Timed, 120, 0), OPTIONS(-1, 21, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_29[] = {
    {CLIP(24, 6, Once, 0, 0), OPTIONS(-1, -1, 0, -1), 0},
    END_MOTION,
};
static const MotionStep gari_0_30[] = {
    {CLIP(24, 20, Once, 0, 0), OPTIONS(7, -1, -1, -1), RESIDENT(0, 4, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(24, 19, Hold, 0, 0), OPTIONS(6, -1, -1, -1), RESIDENT(0, 4, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_31[] = {
    {CLIP(24, 8, Once, 0, Reverse), DefaultOptions, RESIDENT(0, 4, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(24, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gari_0_32[] = {
    {CLIP(24, 22, Repeat, 1, Reverse), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* gariMotionSequences[33] = {
    gari_0_00, gari_0_01, gari_0_02, gari_0_03, gari_0_04, gari_0_05, gari_0_06, gari_0_07,
    gari_0_08, gari_0_09, gari_0_10, gari_0_11, gari_0_12, gari_0_13, gari_0_14, gari_0_15,
    gari_0_16, gari_0_17, gari_0_18, gari_0_19, gari_0_20, gari_0_21, gari_0_22, gari_0_23,
    gari_0_24, gari_0_25, gari_0_26, gari_0_27, gari_0_28, gari_0_29, gari_0_30, gari_0_31,
    gari_0_32,
};

// godi_0 (bank 30)
static const MotionStep godi_0_00[] = {
    {CLIP(30, 0, Hold, 0, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_01[] = {
    {CLIP(30, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_02[] = {
    {CLIP(30, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_03[] = {
    {CLIP(30, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_04[] = {
    {CLIP(30, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_05[] = {
    {CLIP(30, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_06[] = {
    {CLIP(30, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_07[] = {
    {CLIP(30, 5, Hold, 0, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(3, 4, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_08[] = {
    {CLIP(30, 6, Hold, 0, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_09[] = {
    {CLIP(30, 7, Hold, 0, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(1, -2, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_10[] = {
    {CLIP(30, 8, Hold, 0, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(2, -2, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep godi_0_11[] = {
    {CLIP(30, 7, Repeat, 1, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(1, -2, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* godiMotionSequences[12] = {
    godi_0_00, godi_0_01, godi_0_02, godi_0_03, godi_0_04, godi_0_05, godi_0_06, godi_0_07,
    godi_0_08, godi_0_09, godi_0_10, godi_0_11,
};

// gura_0 (bank 20)
static const MotionStep gura_0_00[] = {
    {CLIP(0, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_02[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_03[] = {
    {CLIP(0, 111, Once, 0, 0), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_04[] = {
    {CLIP(0, 111, Once, 0, Reverse), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_05[] = {
    {CLIP(0, 110, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_06[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_07[] = {
    {CLIP(20, 0, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 3, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_08[] = {
    {CLIP(20, 1, Once, 0, 0), OPTIONS(-1, 30, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_09[] = {
    {CLIP(20, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(0, 3, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_10[] = {
    {CLIP(20, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(0, 3, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_11[] = {
    {CLIP(20, 4, Hold, 0, 0), OPTIONS(3, -1, -1, -1), RESIDENT(0, 3, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_12[] = {
    {CLIP(20, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(0, 3, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_13[] = {
    {CLIP(0, 0, Timed, 130, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_14[] = {
    {CLIP(20, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(0, 3, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(20, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(0, 3, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_15[] = {
    {CLIP(20, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(0, 3, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(0, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gura_0_16[] = {
    {CLIP(20, 3, Timed, 30, 0), OPTIONS(2, 6, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    {CLIP(20, 3, Timed, 50, 0), OPTIONS(2, 5, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    {CLIP(0, 0, Timed, 100, 0), OPTIONS(-1, 30, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    {CLIP(20, 1, Timed, 60, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    {CLIP(20, 1, Repeat, 1, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* guraMotionSequences[17] = {
    gura_0_00, gura_0_01, gura_0_02, gura_0_03, gura_0_04, gura_0_05, gura_0_06, gura_0_07,
    gura_0_08, gura_0_09, gura_0_10, gura_0_11, gura_0_12, gura_0_13, gura_0_14, gura_0_15,
    gura_0_16,
};

// gusu_0 (bank 27)
static const MotionStep gusu_0_00[] = {
    {CLIP(27, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_0_01[] = {
    {CLIP(27, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_0_02[] = {
    {CLIP(27, 1, Hold, 0, ScaleSpeed), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_0_03[] = {
    {CLIP(27, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_0_04[] = {
    {CLIP(27, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_0_05[] = {
    {CLIP(27, 4, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_0_06[] = {
    {CLIP(27, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_0_07[] = {
    {CLIP(27, 4, Timed, 50, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    {CLIP(27, 4, Timed, 70, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    {CLIP(27, 0, Timed, 50, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* gusuMotionSequences0[8] = {
    gusu_0_00, gusu_0_01, gusu_0_02, gusu_0_03, gusu_0_04, gusu_0_05, gusu_0_06, gusu_0_07,
};

// hi (bank 57)
static const MotionStep hi_00[] = {
    {CLIP(57, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep hi_01[] = {
    {CLIP(57, 1, Hold, 0, 0), OPTIONS(-1, -1, 0, -1), 0},
    END_MOTION,
};
static const MotionStep hi_02[] = {
    {CLIP(57, 2, Once, 0, 0), OPTIONS(-1, -1, 1, -1), 0},
    END_MOTION,
};
static const MotionStep hi_03[] = {
    {CLIP(57, 3, Once, 0, 0), OPTIONS(-1, -1, 2, -1), 0},
    END_MOTION,
};
static const MotionStep hi_04[] = {
    {CLIP(57, 4, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep hi_05[] = {
    {CLIP(57, 5, Once, 0, 0), OPTIONS(-1, -1, 3, -1), 0},
    END_MOTION,
};
static const MotionStep hi_06[] = {
    {CLIP(57, 6, Once, 0, 0), OPTIONS(-1, -1, 4, -1), 0},
    END_MOTION,
};
static const MotionStep hi_07[] = {
    {CLIP(57, 7, Once, 0, 0), OPTIONS(-1, -1, 5, -1), 0},
    END_MOTION,
};
static const MotionStep hi_08[] = {
    {CLIP(57, 8, Once, 0, 0), OPTIONS(-1, -1, 6, -1), 0},
    END_MOTION,
};
static const MotionStep hi_09[] = {
    {CLIP(57, 9, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep hi_10[] = {
    {CLIP(57, 10, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep hi_11[] = {
    {CLIP(57, 11, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep hi_12[] = {
    {CLIP(57, 12, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep hi_13[] = {
    {CLIP(57, 13, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep hi_14[] = {
    {CLIP(57, 14, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep hi_15[] = {
    {CLIP(57, 15, Once, 0, 0), OPTIONS(-1, -1, 7, -1), 0},
    END_MOTION,
};
static const MotionStep hi_16[] = {
    {CLIP(57, 16, Once, 0, 0), OPTIONS(-1, -1, 8, -1), 0},
    END_MOTION,
};
static const MotionStep hi_17[] = {
    {CLIP(57, 17, Once, 0, 0), OPTIONS(-1, -1, 9, -1), 0},
    END_MOTION,
};
static const MotionStep hi_18[] = {
    {CLIP(57, 18, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep hi_19[] = {
    {CLIP(57, 19, Once, 0, 0), OPTIONS(-1, -1, 10, -1), 0},
    END_MOTION,
};
static const MotionStep hi_20[] = {
    {CLIP(57, 20, Once, 0, 0), OPTIONS(-1, -1, 11, -1), 0},
    END_MOTION,
};
const MotionStep* hiActorMotionSequences[21] = {
    hi_00, hi_01, hi_02, hi_03, hi_04, hi_05, hi_06, hi_07, hi_08, hi_09, hi_10, hi_11, hi_12,
    hi_13, hi_14, hi_15, hi_16, hi_17, hi_18, hi_19, hi_20,
};

// hyu_0 (bank 16)
static const MotionStep hyu_0_00[] = {
    {CLIP(0, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_02[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_03[] = {
    {CLIP(0, 111, Once, 0, 0), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_04[] = {
    {CLIP(0, 111, Once, 0, Reverse), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_05[] = {
    {CLIP(0, 110, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_06[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_07[] = {
    {CLIP(16, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(3, 2, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_08[] = {
    {CLIP(16, 1, Once, 0, 0), OPTIONS(-1, -1, 0, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_09[] = {
    {CLIP(16, 2, Hold, 0, 0), OPTIONS(-1, 18, 1, -1), RESIDENT(1, -6, 3, 0, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_10[] = {
    {CLIP(16, 3, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_11[] = {
    {CLIP(0, 110, Repeat, 1, Reverse), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_0_12[] = {
    {CLIP(0, 0, Timed, 110, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* hyuMotionSequences0[13] = {
    hyu_0_00, hyu_0_01, hyu_0_02, hyu_0_03, hyu_0_04, hyu_0_05, hyu_0_06, hyu_0_07, hyu_0_08,
    hyu_0_09, hyu_0_10, hyu_0_11, hyu_0_12,
};

// hyu_1 (bank 17)
static const MotionStep hyu_1_00[] = {
    {CLIP(0, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_02[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_03[] = {
    {CLIP(0, 111, Once, 0, 0), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_04[] = {
    {CLIP(0, 111, Once, 0, Reverse), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_05[] = {
    {CLIP(0, 110, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_06[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_07[] = {
    {CLIP(17, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(3, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_08[] = {
    {CLIP(17, 1, Once, 0, 0), OPTIONS(-1, -1, 0, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_09[] = {
    {CLIP(17, 2, Hold, 0, 0), OPTIONS(-1, 18, 1, -1), RESIDENT(1, -6, 3, 0, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_10[] = {
    {CLIP(17, 3, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_11[] = {
    {CLIP(0, 110, Repeat, 1, Reverse), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_1_12[] = {
    {CLIP(0, 0, Timed, 110, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* hyuMotionSequences1[13] = {
    hyu_1_00, hyu_1_01, hyu_1_02, hyu_1_03, hyu_1_04, hyu_1_05, hyu_1_06, hyu_1_07, hyu_1_08,
    hyu_1_09, hyu_1_10, hyu_1_11, hyu_1_12,
};

// hyu_2 (bank 18)
static const MotionStep hyu_2_00[] = {
    {CLIP(0, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_02[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_03[] = {
    {CLIP(0, 111, Once, 0, 0), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_04[] = {
    {CLIP(0, 111, Once, 0, Reverse), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_05[] = {
    {CLIP(0, 110, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_06[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_07[] = {
    {CLIP(18, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(3, -1, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_08[] = {
    {CLIP(18, 1, Once, 0, 0), OPTIONS(-1, -1, 0, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_09[] = {
    {CLIP(18, 2, Hold, 0, 0), OPTIONS(-1, 18, 1, -1), RESIDENT(1, -6, 3, 0, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_10[] = {
    {CLIP(18, 3, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_11[] = {
    {CLIP(0, 110, Repeat, 1, Reverse), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_2_12[] = {
    {CLIP(0, 0, Timed, 140, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* hyuMotionSequences2[13] = {
    hyu_2_00, hyu_2_01, hyu_2_02, hyu_2_03, hyu_2_04, hyu_2_05, hyu_2_06, hyu_2_07, hyu_2_08,
    hyu_2_09, hyu_2_10, hyu_2_11, hyu_2_12,
};

// hyu_3 (bank 19)
static const MotionStep hyu_3_00[] = {
    {CLIP(0, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_02[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_03[] = {
    {CLIP(0, 111, Once, 0, 0), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_04[] = {
    {CLIP(0, 111, Once, 0, Reverse), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_05[] = {
    {CLIP(0, 110, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_06[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_07[] = {
    {CLIP(19, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(3, 3, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_08[] = {
    {CLIP(19, 1, Once, 0, 0), OPTIONS(-1, 15, 0, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_09[] = {
    {CLIP(19, 2, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_10[] = {
    {CLIP(0, 110, Repeat, 1, Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep hyu_3_11[] = {
    {CLIP(0, 0, Timed, 160, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* hyuMotionSequences3[12] = {
    hyu_3_00, hyu_3_01, hyu_3_02, hyu_3_03, hyu_3_04, hyu_3_05, hyu_3_06, hyu_3_07, hyu_3_08,
    hyu_3_09, hyu_3_10, hyu_3_11,
};

// kame (bank 69)
static const MotionStep kame_00[] = {
    {CLIP(69, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_01[] = {
    {CLIP(69, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_02[] = {
    {CLIP(69, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_03[] = {
    {CLIP(69, 3, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_04[] = {
    {CLIP(69, 4, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_05[] = {
    {CLIP(69, 5, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_06[] = {
    {CLIP(69, 6, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_07[] = {
    {CLIP(69, 7, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_08[] = {
    {CLIP(69, 8, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_09[] = {
    {CLIP(69, 9, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_10[] = {
    {CLIP(69, 10, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_11[] = {
    {CLIP(69, 11, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_12[] = {
    {CLIP(69, 12, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep kame_13[] = {
    {CLIP(69, 13, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* turtleMotionSequences[14] = {
    kame_00, kame_01, kame_02, kame_03, kame_04, kame_05, kame_06, kame_07, kame_08, kame_09,
    kame_10, kame_11, kame_12, kame_13,
};

// kart_0 (bank 44)
static const MotionStep kart_0_00[] = {
    {CLIP(46, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kart_0_01[] = {
    {CLIP(46, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kart_0_02[] = {
    {CLIP(46, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kart_0_03[] = {
    {CLIP(46, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kart_0_04[] = {
    {CLIP(46, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kart_0_05[] = {
    {CLIP(46, 4, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kart_0_06[] = {
    {CLIP(46, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kart_0_07[] = {
    {CLIP(44, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kart_0_08[] = {
    {CLIP(44, 1, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 8, 3, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kart_0_09[] = {
    {CLIP(44, 2, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kart_0_10[] = {
    {CLIP(46, 4, Repeat, 1, Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* kartMotionSequences[11] = {
    kart_0_00, kart_0_01, kart_0_02, kart_0_03, kart_0_04, kart_0_05, kart_0_06, kart_0_07,
    kart_0_08, kart_0_09, kart_0_10,
};

// keit_0 (bank 22)
static const MotionStep keit_0_00[] = {
    {CLIP(0, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_0_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_0_02[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_0_03[] = {
    {CLIP(0, 111, Once, 0, 0), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_0_04[] = {
    {CLIP(0, 111, Once, 0, Reverse), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_0_05[] = {
    {CLIP(0, 110, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_0_06[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_0_07[] = {
    {CLIP(22, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(3, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_0_08[] = {
    {CLIP(22, 1, Once, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_0_09[] = {
    {CLIP(22, 1, Once, 0, Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_0_10[] = {
    {CLIP(0, 110, Once, 0, Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* keitMotionSequences0[11] = {
    keit_0_00, keit_0_01, keit_0_02, keit_0_03, keit_0_04, keit_0_05, keit_0_06, keit_0_07,
    keit_0_08, keit_0_09, keit_0_10,
};

// keit_1 (bank 23)
static const MotionStep keit_1_00[] = {
    {CLIP(48, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_01[] = {
    {CLIP(48, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_02[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed), OPTIONS(-1, 15, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_03[] = {
    {CLIP(48, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_04[] = {
    {CLIP(48, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_05[] = {
    {CLIP(23, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_06[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_07[] = {
    {CLIP(23, 1, Once, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_08[] = {
    {CLIP(23, 2, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_09[] = {
    {CLIP(23, 0, Once, 0, Reverse), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_10[] = {
    {CLIP(48, 0, Timed, 120, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_11[] = {
    {CLIP(23, 1, Timed, 100, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep keit_1_12[] = {
    {CLIP(23, 2, Timed, 240, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    {CLIP(23, 0, Repeat, 1, Reverse), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* keitMotionSequences1[13] = {
    keit_1_00, keit_1_01, keit_1_02, keit_1_03, keit_1_04, keit_1_05, keit_1_06, keit_1_07,
    keit_1_08, keit_1_09, keit_1_10, keit_1_11, keit_1_12,
};

// kese_0 (bank 31)
static const MotionStep kese_0_00[] = {
    {CLIP(31, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_01[] = {
    {CLIP(31, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_02[] = {
    {CLIP(31, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_03[] = {
    {CLIP(31, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_04[] = {
    {CLIP(31, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_05[] = {
    {CLIP(31, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_06[] = {
    {CLIP(31, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_07[] = {
    {CLIP(31, 5, Once, 0, 0), OPTIONS(-1, -1, 0, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_08[] = {
    {CLIP(31, 6, Once, 0, 0), OPTIONS(-1, -1, 1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_09[] = {
    {CLIP(31, 7, Hold, 0, 0), OPTIONS(3, -1, -1, -1), RESIDENT(2, -1, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_10[] = {
    {CLIP(31, 8, Hold, 0, 0), OPTIONS(4, -1, -1, -1), RESIDENT(2, -1, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_11[] = {
    {CLIP(31, 9, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_12[] = {
    {CLIP(31, 10, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_13[] = {
    {CLIP(31, 11, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_14[] = {
    {CLIP(31, 12, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_15[] = {
    {CLIP(31, 13, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_16[] = {
    {CLIP(31, 14, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_17[] = {
    {CLIP(31, 15, Hold, 0, 0), OPTIONS(5, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_18[] = {
    {CLIP(31, 16, Hold, 0, 0), OPTIONS(6, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_19[] = {
    {CLIP(31, 17, Hold, 0, 0), OPTIONS(7, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_20[] = {
    {CLIP(31, 18, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_21[] = {
    {CLIP(31, 19, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_22[] = {
    {CLIP(31, 20, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_23[] = {
    {CLIP(31, 21, Hold, 0, 0), OPTIONS(8, -1, -1, -1), RESIDENT(1, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep kese_0_24[] = {
    {CLIP(31, 22, Hold, 0, 0), OPTIONS(9, -1, -1, -1), RESIDENT(2, -1, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
const MotionStep* keseMotionSequences[25] = {
    kese_0_00, kese_0_01, kese_0_02, kese_0_03, kese_0_04, kese_0_05, kese_0_06, kese_0_07,
    kese_0_08, kese_0_09, kese_0_10, kese_0_11, kese_0_12, kese_0_13, kese_0_14, kese_0_15,
    kese_0_16, kese_0_17, kese_0_18, kese_0_19, kese_0_20, kese_0_21, kese_0_22, kese_0_23,
    kese_0_24,
};

// koro1_0 (bank 52)
static const MotionStep koro1_0_00[] = {
    {CLIP(52, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_01[] = {
    {CLIP(52, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_02[] = {
    {CLIP(52, 1, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_03[] = {
    {CLIP(52, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_04[] = {
    {CLIP(52, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_05[] = {
    {CLIP(52, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_06[] = {
    {CLIP(52, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_07[] = {
    {CLIP(52, 3, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_08[] = {
    {CLIP(52, 5, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_09[] = {
    {CLIP(52, 6, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_10[] = {
    {CLIP(52, 7, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_11[] = {
    {CLIP(52, 8, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_12[] = {
    {CLIP(52, 9, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_13[] = {
    {CLIP(52, 10, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_14[] = {
    {CLIP(52, 11, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro1_0_15[] = {
    {CLIP(52, 12, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* koro1MotionSequences[16] = {
    koro1_0_00, koro1_0_01, koro1_0_02, koro1_0_03, koro1_0_04, koro1_0_05, koro1_0_06, koro1_0_07,
    koro1_0_08, koro1_0_09, koro1_0_10, koro1_0_11, koro1_0_12, koro1_0_13, koro1_0_14, koro1_0_15,
};

// koro2_0 (bank 53)
static const MotionStep koro2_0_00[] = {
    {CLIP(53, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_01[] = {
    {CLIP(53, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_02[] = {
    {CLIP(53, 1, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_03[] = {
    {CLIP(53, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_04[] = {
    {CLIP(53, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_05[] = {
    {CLIP(53, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_06[] = {
    {CLIP(53, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_07[] = {
    {CLIP(53, 3, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_08[] = {
    {CLIP(53, 5, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_09[] = {
    {CLIP(53, 6, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_10[] = {
    {CLIP(53, 7, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_11[] = {
    {CLIP(53, 8, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_12[] = {
    {CLIP(53, 9, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_13[] = {
    {CLIP(53, 10, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_14[] = {
    {CLIP(53, 11, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro2_0_15[] = {
    {CLIP(53, 12, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* koro2MotionSequences[16] = {
    koro2_0_00, koro2_0_01, koro2_0_02, koro2_0_03, koro2_0_04, koro2_0_05, koro2_0_06, koro2_0_07,
    koro2_0_08, koro2_0_09, koro2_0_10, koro2_0_11, koro2_0_12, koro2_0_13, koro2_0_14, koro2_0_15,
};

// koro3_0 (bank 54)
static const MotionStep koro3_0_00[] = {
    {CLIP(54, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_01[] = {
    {CLIP(54, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_02[] = {
    {CLIP(54, 1, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_03[] = {
    {CLIP(54, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_04[] = {
    {CLIP(54, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_05[] = {
    {CLIP(54, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_06[] = {
    {CLIP(54, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_07[] = {
    {CLIP(54, 3, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_08[] = {
    {CLIP(54, 5, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_09[] = {
    {CLIP(54, 6, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_10[] = {
    {CLIP(54, 7, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_11[] = {
    {CLIP(54, 8, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_12[] = {
    {CLIP(54, 9, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_13[] = {
    {CLIP(54, 10, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_14[] = {
    {CLIP(54, 11, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep koro3_0_15[] = {
    {CLIP(54, 12, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* koro3MotionSequences[16] = {
    koro3_0_00, koro3_0_01, koro3_0_02, koro3_0_03, koro3_0_04, koro3_0_05, koro3_0_06, koro3_0_07,
    koro3_0_08, koro3_0_09, koro3_0_10, koro3_0_11, koro3_0_12, koro3_0_13, koro3_0_14, koro3_0_15,
};

// kuri_0 (bank 15)
static const MotionStep kuri_0_00[] = {
    {CLIP(48, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kuri_0_01[] = {
    {CLIP(48, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kuri_0_02[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kuri_0_03[] = {
    {CLIP(48, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kuri_0_04[] = {
    {CLIP(48, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kuri_0_05[] = {
    {CLIP(48, 4, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kuri_0_06[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kuri_0_07[] = {
    {CLIP(15, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kuri_0_08[] = {
    {CLIP(48, 0, Timed, 150, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep kuri_0_09[] = {
    {CLIP(15, 0, Repeat, 1, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 3, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* kuriMotionSequences[10] = {
    kuri_0_00, kuri_0_01, kuri_0_02, kuri_0_03, kuri_0_04, kuri_0_05, kuri_0_06, kuri_0_07,
    kuri_0_08, kuri_0_09,
};

// lizard (bank 67)
static const MotionStep lizard_00[] = {
    {CLIP(67, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep lizard_01[] = {
    {CLIP(67, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep lizard_02[] = {
    {CLIP(67, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep lizard_03[] = {
    {CLIP(67, 3, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep lizard_04[] = {
    {CLIP(67, 4, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep lizard_05[] = {
    {CLIP(67, 5, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep lizard_06[] = {
    {CLIP(67, 6, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep lizard_07[] = {
    {CLIP(67, 7, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep lizard_08[] = {
    {CLIP(67, 8, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep lizard_09[] = {
    {CLIP(67, 9, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep lizard_10[] = {
    {CLIP(67, 10, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* lizardMotionSequences[11] = {
    lizard_00, lizard_01, lizard_02, lizard_03, lizard_04, lizard_05, lizard_06, lizard_07,
    lizard_08, lizard_09, lizard_10,
};

// mash_0 (bank 47)
static const MotionStep mash_0_00[] = {
    {CLIP(0, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mash_0_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mash_0_02[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mash_0_03[] = {
    {CLIP(0, 111, Once, 0, 0), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mash_0_04[] = {
    {CLIP(0, 111, Once, 0, Reverse), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mash_0_05[] = {
    {CLIP(0, 110, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mash_0_06[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mash_0_07[] = {
    {CLIP(47, 0, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mash_0_08[] = {
    {CLIP(47, 1, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mash_0_09[] = {
    {CLIP(0, 110, Repeat, 1, Reverse), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mash_0_10[] = {
    {CLIP(47, 1, Timed, 200, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* mashMotionSequences[11] = {
    mash_0_00, mash_0_01, mash_0_02, mash_0_03, mash_0_04, mash_0_05, mash_0_06, mash_0_07,
    mash_0_08, mash_0_09, mash_0_10,
};

// mkmk_0 (bank 55)
static const MotionStep mkmk_0_00[] = {
    {CLIP(55, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mkmk_0_01[] = {
    {CLIP(55, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mkmk_0_02[] = {
    {CLIP(55, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mkmk_0_03[] = {
    {CLIP(55, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mkmk_0_04[] = {
    {CLIP(55, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mkmk_0_05[] = {
    {CLIP(55, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mkmk_0_06[] = {
    {CLIP(55, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mkmk_0_07[] = {
    {CLIP(55, 5, Once, 0, 0), DefaultOptions, RESIDENT(3, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mkmk_0_08[] = {
    {CLIP(55, 6, Hold, 0, 0), DefaultOptions, RESIDENT(3, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mkmk_0_09[] = {
    {CLIP(55, 0, Timed, 100, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* mkmkMotionSequences[10] = {
    mkmk_0_00, mkmk_0_01, mkmk_0_02, mkmk_0_03, mkmk_0_04, mkmk_0_05, mkmk_0_06, mkmk_0_07,
    mkmk_0_08, mkmk_0_09,
};

// moi_0 (bank 33)
static const MotionStep moi_0_00[] = {
    {CLIP(33, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_0_01[] = {
    {CLIP(33, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_0_02[] = {
    {CLIP(33, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_0_03[] = {
    {CLIP(33, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_0_04[] = {
    {CLIP(33, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_0_05[] = {
    {CLIP(33, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_0_06[] = {
    {CLIP(33, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* moiMotionSequences0[7] = {
    moi_0_00, moi_0_01, moi_0_02, moi_0_03, moi_0_04, moi_0_05, moi_0_06,
};

// mouse (bank 72)
static const MotionStep mouse_00[] = {
    {CLIP(72, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep mouse_01[] = {
    {CLIP(72, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep mouse_02[] = {
    {CLIP(72, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep mouse_03[] = {
    {CLIP(72, 3, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep mouse_04[] = {
    {CLIP(72, 4, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep mouse_05[] = {
    {CLIP(72, 5, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* mouseMotionSequences[6] = {
    mouse_00, mouse_01, mouse_02, mouse_03, mouse_04, mouse_05,
};

// mumu_0 (bank 42)
static const MotionStep mumu_0_00[] = {
    {CLIP(48, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_01[] = {
    {CLIP(48, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_02[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_03[] = {
    {CLIP(48, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_04[] = {
    {CLIP(48, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_05[] = {
    {CLIP(48, 4, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_06[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_07[] = {
    {CLIP(42, 0, Hold, 0, 0), DefaultOptions, RESIDENT(3, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_08[] = {
    {CLIP(42, 1, Once, 0, 0), OPTIONS(-1, 15, 0, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_09[] = {
    {CLIP(42, 2, Hold, 0, 0), DefaultOptions, RESIDENT(1, 4, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_10[] = {
    {CLIP(42, 3, Hold, 0, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_11[] = {
    {CLIP(42, 4, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_12[] = {
    {CLIP(42, 1, Once, 0, 0), OPTIONS(-1, -1, 0, -1), RESIDENT(2, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_13[] = {
    {CLIP(42, 2, Repeat, 1, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 4, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep mumu_0_14[] = {
    {CLIP(48, 4, Repeat, 1, Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* mumuMotionSequences0[15] = {
    mumu_0_00, mumu_0_01, mumu_0_02, mumu_0_03, mumu_0_04, mumu_0_05, mumu_0_06, mumu_0_07,
    mumu_0_08, mumu_0_09, mumu_0_10, mumu_0_11, mumu_0_12, mumu_0_13, mumu_0_14,
};

// nami_0 (bank 37)
static const MotionStep nami_0_00[] = {
    {CLIP(37, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_01[] = {
    {CLIP(37, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_02[] = {
    {CLIP(37, 1, Hold, 0, ScaleSpeed), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_03[] = {
    {CLIP(37, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_04[] = {
    {CLIP(37, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_05[] = {
    {CLIP(37, 4, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_06[] = {
    {CLIP(37, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_07[] = {
    {CLIP(37, 5, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(3, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_08[] = {
    {CLIP(37, 6, Once, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_09[] = {
    {CLIP(37, 7, Hold, 0, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 3, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_10[] = {
    {CLIP(37, 8, Hold, 0, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_11[] = {
    {CLIP(37, 9, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(2, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nami_0_12[] = {
    {CLIP(37, 4, Repeat, 1, Reverse), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* namiMotionSequences0[13] = {
    nami_0_00, nami_0_01, nami_0_02, nami_0_03, nami_0_04, nami_0_05, nami_0_06, nami_0_07,
    nami_0_08, nami_0_09, nami_0_10, nami_0_11, nami_0_12,
};

// nina_0 (bank 25)
static const MotionStep nina_0_00[] = {
    {CLIP(8, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nina_0_01[] = {
    {CLIP(8, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nina_0_02[] = {
    {CLIP(8, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nina_0_03[] = {
    {CLIP(8, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nina_0_04[] = {
    {CLIP(8, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nina_0_05[] = {
    {CLIP(8, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nina_0_06[] = {
    {CLIP(8, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nina_0_07[] = {
    {CLIP(25, 0, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nina_0_08[] = {
    {CLIP(8, 4, Repeat, 1, Reverse), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep nina_0_09[] = {
    {CLIP(8, 0, Timed, 130, 0), OPTIONS(-1, 21, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* ninaMotionSequences[10] = {
    nina_0_00, nina_0_01, nina_0_02, nina_0_03, nina_0_04, nina_0_05, nina_0_06, nina_0_07,
    nina_0_08, nina_0_09,
};

// owl (bank 70)
static const MotionStep owl_00[] = {
    {CLIP(70, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep owl_01[] = {
    {CLIP(70, 1, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep owl_02[] = {
    {CLIP(70, 2, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep owl_03[] = {
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep owl_04[] = {
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* owlMotionSequences[5] = {
    owl_00, owl_01, owl_02, owl_03, owl_04,
};

// pado_0 (bank 50)
static const MotionStep pado_0_00[] = {
    {CLIP(7, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_0_01[] = {
    {CLIP(7, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_0_02[] = {
    {CLIP(7, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_0_03[] = {
    {CLIP(7, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_0_04[] = {
    {CLIP(7, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_0_05[] = {
    {CLIP(7, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_0_06[] = {
    {CLIP(7, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_0_07[] = {
    {CLIP(7, 0, Timed, 100, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* padoMotionSequences0[8] = {
    pado_0_00, pado_0_01, pado_0_02, pado_0_03, pado_0_04, pado_0_05, pado_0_06, pado_0_07,
};

// pasa_0 (bank 32)
static const MotionStep pasa_0_00[] = {
    {CLIP(31, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_01[] = {
    {CLIP(31, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_02[] = {
    {CLIP(31, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_03[] = {
    {CLIP(31, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_04[] = {
    {CLIP(31, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_05[] = {
    {CLIP(31, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_06[] = {
    {CLIP(31, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_07[] = {
    {CLIP(32, 0, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_08[] = {
    {CLIP(32, 1, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(2, 2, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_09[] = {
    {CLIP(32, 2, Hold, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(2, 2, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_10[] = {
    {CLIP(31, 9, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_11[] = {
    {CLIP(31, 10, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_12[] = {
    {CLIP(31, 11, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_13[] = {
    {CLIP(31, 12, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_14[] = {
    {CLIP(31, 13, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_15[] = {
    {CLIP(31, 14, Hold, 0, 0), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_16[] = {
    {CLIP(31, 15, Hold, 0, 0), OPTIONS(5, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_17[] = {
    {CLIP(31, 16, Hold, 0, 0), OPTIONS(6, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_18[] = {
    {CLIP(31, 17, Hold, 0, 0), OPTIONS(7, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_19[] = {
    {CLIP(31, 18, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_20[] = {
    {CLIP(31, 19, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_21[] = {
    {CLIP(31, 20, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_22[] = {
    {CLIP(31, 21, Hold, 0, 0), OPTIONS(8, -1, -1, -1), RESIDENT(1, 0, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep pasa_0_23[] = {
    {CLIP(32, 3, Hold, 0, 0), OPTIONS(3, -1, -1, -1), RESIDENT(1, 2, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
const MotionStep* pasaMotionSequences[24] = {
    pasa_0_00, pasa_0_01, pasa_0_02, pasa_0_03, pasa_0_04, pasa_0_05, pasa_0_06, pasa_0_07,
    pasa_0_08, pasa_0_09, pasa_0_10, pasa_0_11, pasa_0_12, pasa_0_13, pasa_0_14, pasa_0_15,
    pasa_0_16, pasa_0_17, pasa_0_18, pasa_0_19, pasa_0_20, pasa_0_21, pasa_0_22, pasa_0_23,
};

// rock_0 (bank 39)
static const MotionStep rock_0_00[] = {
    {CLIP(0, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_02[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_03[] = {
    {CLIP(0, 111, Once, 0, 0), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_04[] = {
    {CLIP(0, 111, Once, 0, Reverse), OPTIONS(83, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_05[] = {
    {CLIP(0, 110, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_06[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_07[] = {
    {CLIP(39, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 7, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_08[] = {
    {CLIP(39, 1, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_09[] = {
    {CLIP(39, 2, Repeat, 1, 0), DefaultOptions, RESIDENT(0, 7, 3, 3, 3, 0, 0, 0)},
    {CLIP(39, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 7, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_10[] = {
    {CLIP(39, 2, Repeat, 1, Reverse), DefaultOptions, RESIDENT(0, 7, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_11[] = {
    {CLIP(39, 2, Repeat, 1, Reverse), DefaultOptions, RESIDENT(0, 7, 3, 3, 3, 0, 0, 0)},
    {CLIP(0, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rock_0_12[] = {
    {CLIP(0, 110, Repeat, 1, Reverse), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* rockMotionSequences[13] = {
    rock_0_00, rock_0_01, rock_0_02, rock_0_03, rock_0_04, rock_0_05, rock_0_06, rock_0_07,
    rock_0_08, rock_0_09, rock_0_10, rock_0_11, rock_0_12,
};

// roma_0 (bank 8)
static const MotionStep roma_0_00[] = {
    {CLIP(8, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_0_01[] = {
    {CLIP(8, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_0_02[] = {
    {CLIP(8, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_0_03[] = {
    {CLIP(8, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_0_04[] = {
    {CLIP(8, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_0_05[] = {
    {CLIP(8, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_0_06[] = {
    {CLIP(8, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_0_07[] = {
    {CLIP(8, 5, Repeat, 1, 0), DefaultOptions, RESIDENT(1, 0, 3, 2, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_0_08[] = {
    {CLIP(8, 5, Hold, 0, 0), DefaultOptions, RESIDENT(1, 3, 3, 2, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_0_09[] = {
    {CLIP(8, 4, Repeat, 1, Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_0_10[] = {
    {CLIP(8, 0, Timed, 80, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* romaMotionSequences0[11] = {
    roma_0_00, roma_0_01, roma_0_02, roma_0_03, roma_0_04, roma_0_05, roma_0_06, roma_0_07,
    roma_0_08, roma_0_09, roma_0_10,
};

// ru_0 (bank 36)
static const MotionStep ru_0_00[] = {
    {CLIP(36, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ru_0_01[] = {
    {CLIP(36, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ru_0_02[] = {
    {CLIP(36, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ru_0_03[] = {
    {CLIP(36, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ru_0_04[] = {
    {CLIP(36, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ru_0_05[] = {
    {CLIP(36, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ru_0_06[] = {
    {CLIP(36, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ru_0_07[] = {
    {CLIP(36, 5, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep ru_0_08[] = {
    {CLIP(36, 0, Timed, 150, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* ruMotionSequences[9] = {
    ru_0_00, ru_0_01, ru_0_02, ru_0_03, ru_0_04, ru_0_05, ru_0_06, ru_0_07, ru_0_08,
};

// rumi_0 (bank 10)
static const MotionStep rumi_0_00[] = {
    {CLIP(10, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_01[] = {
    {CLIP(10, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_02[] = {
    {CLIP(10, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_03[] = {
    {CLIP(10, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_04[] = {
    {CLIP(10, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_05[] = {
    {CLIP(10, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_06[] = {
    {CLIP(10, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_07[] = {
    {CLIP(10, 5, Hold, 0, 0), DefaultOptions, RESIDENT(3, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_08[] = {
    {CLIP(10, 6, Hold, 0, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, -5, 3, 3, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_09[] = {
    {CLIP(10, 7, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_10[] = {
    {CLIP(10, 8, Hold, 0, 0), DefaultOptions, RESIDENT(2, 2, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_11[] = {
    {CLIP(10, 8, Repeat, 1, Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 2, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_12[] = {
    {CLIP(10, 9, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_13[] = {
    {CLIP(10, 0, Timed, 120, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_14[] = {
    {CLIP(10, 6, Repeat, 1, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, -5, 3, 3, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_15[] = {
    {CLIP(10, 7, Repeat, 1, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_0_16[] = {
    {CLIP(10, 10, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
const MotionStep* rumiMotionSequences0[17] = {
    rumi_0_00, rumi_0_01, rumi_0_02, rumi_0_03, rumi_0_04, rumi_0_05, rumi_0_06, rumi_0_07,
    rumi_0_08, rumi_0_09, rumi_0_10, rumi_0_11, rumi_0_12, rumi_0_13, rumi_0_14, rumi_0_15,
    rumi_0_16,
};

// rumi_1 (bank 11)
static const MotionStep rumi_1_00[] = {
    {CLIP(48, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_01[] = {
    {CLIP(48, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_02[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_03[] = {
    {CLIP(48, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_04[] = {
    {CLIP(48, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_05[] = {
    {CLIP(48, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_06[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_07[] = {
    {CLIP(11, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, -5, 3, 3, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_08[] = {
    {CLIP(11, 1, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_09[] = {
    {CLIP(11, 2, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_10[] = {
    {CLIP(48, 0, Timed, 150, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_11[] = {
    {CLIP(11, 0, Repeat, 1, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, -5, 3, 3, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_1_12[] = {
    {CLIP(11, 1, Repeat, 1, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* rumiMotionSequences1[13] = {
    rumi_1_00, rumi_1_01, rumi_1_02, rumi_1_03, rumi_1_04, rumi_1_05, rumi_1_06, rumi_1_07,
    rumi_1_08, rumi_1_09, rumi_1_10, rumi_1_11, rumi_1_12,
};

// san_0 (bank 21)
static const MotionStep san_0_00[] = {
    {CLIP(48, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep san_0_01[] = {
    {CLIP(48, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep san_0_02[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep san_0_03[] = {
    {CLIP(48, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep san_0_04[] = {
    {CLIP(48, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep san_0_05[] = {
    {CLIP(21, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep san_0_06[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep san_0_07[] = {
    {CLIP(21, 1, Once, 0, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep san_0_08[] = {
    {CLIP(48, 0, Timed, 150, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* sanMotionSequences[9] = {
    san_0_00, san_0_01, san_0_02, san_0_03, san_0_04, san_0_05, san_0_06, san_0_07, san_0_08,
};

// seba_0 (bank 13)
static const MotionStep seba_0_00[] = {
    {CLIP(13, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_01[] = {
    {CLIP(13, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_02[] = {
    {CLIP(13, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_03[] = {
    {CLIP(13, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_04[] = {
    {CLIP(13, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_05[] = {
    {CLIP(13, 4, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_06[] = {
    {CLIP(13, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_07[] = {
    {CLIP(13, 5, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 3, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_08[] = {
    {CLIP(13, 0, Timed, 120, 0), OPTIONS(-1, 21, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_09[] = {
    {CLIP(13, 6, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_10[] = {
    {CLIP(13, 0, Timed, 50, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    {CLIP(13, 6, Timed, 120, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep seba_0_11[] = {
    {CLIP(13, 4, Repeat, 1, Reverse), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* sebaMotionSequences[12] = {
    seba_0_00, seba_0_01, seba_0_02, seba_0_03, seba_0_04, seba_0_05, seba_0_06, seba_0_07,
    seba_0_08, seba_0_09, seba_0_10, seba_0_11,
};

// sepi_0 (bank 48)
static const MotionStep sepi_0_00[] = {
    {CLIP(48, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_01[] = {
    {CLIP(48, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_02[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_03[] = {
    {CLIP(48, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_04[] = {
    {CLIP(48, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_05[] = {
    {CLIP(48, 4, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_06[] = {
    {CLIP(48, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_07[] = {
    {CLIP(48, 5, Hold, 0, 0), DefaultOptions, RESIDENT(3, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_08[] = {
    {CLIP(48, 6, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_09[] = {
    {CLIP(48, 7, Once, 0, 0), OPTIONS(-1, 18, 0, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_10[] = {
    {CLIP(48, 8, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_11[] = {
    {CLIP(48, 9, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_12[] = {
    {CLIP(48, 7, Once, 0, 0), OPTIONS(-1, -1, 0, -1), RESIDENT(2, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_13[] = {
    {CLIP(48, 4, Repeat, 1, Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sepi_0_14[] = {
    {CLIP(48, 6, Once, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* sepiMotionSequences0[15] = {
    sepi_0_00, sepi_0_01, sepi_0_02, sepi_0_03, sepi_0_04, sepi_0_05, sepi_0_06, sepi_0_07,
    sepi_0_08, sepi_0_09, sepi_0_10, sepi_0_11, sepi_0_12, sepi_0_13, sepi_0_14,
};

// sheep2 (bank 61)
static const MotionStep sheep2_00[] = {
    {CLIP(61, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_01[] = {
    {CLIP(61, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_02[] = {
    {CLIP(61, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_03[] = {
    {CLIP(61, 3, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_04[] = {
    {CLIP(61, 4, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_05[] = {
    {CLIP(61, 5, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_06[] = {
    {CLIP(61, 9, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_07[] = {
    {CLIP(61, 10, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_08[] = {
    {CLIP(61, 11, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_09[] = {
    {CLIP(61, 12, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_10[] = {
    {CLIP(61, 13, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_11[] = {
    {CLIP(61, 14, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_12[] = {
    {CLIP(61, 15, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_13[] = {
    {CLIP(61, 16, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_14[] = {
    {CLIP(61, 17, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_15[] = {
    {CLIP(61, 18, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_16[] = {
    {CLIP(61, 19, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_17[] = {
    {CLIP(61, 20, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_18[] = {
    {CLIP(61, 21, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_19[] = {
    {CLIP(61, 22, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_20[] = {
    {CLIP(61, 23, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_21[] = {
    {CLIP(61, 24, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_22[] = {
    {CLIP(61, 25, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_23[] = {
    {CLIP(61, 26, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_24[] = {
    {CLIP(61, 27, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_25[] = {
    {CLIP(61, 30, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_26[] = {
    {CLIP(61, 31, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_27[] = {
    {CLIP(61, 32, Once, 0, Reverse), DefaultOptions, 0},
    {CLIP(61, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_28[] = {
    {CLIP(61, 33, Once, 0, 0), DefaultOptions, 0},
    {CLIP(61, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_29[] = {
    {CLIP(61, 33, Once, 0, 0), DefaultOptions, 0},
    {CLIP(61, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_30[] = {
    {CLIP(61, 32, Once, 0, 0), DefaultOptions, 0},
    {CLIP(61, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep sheep2_31[] = {
    {CLIP(61, 33, Once, 0, 0), DefaultOptions, 0},
    {CLIP(61, 12, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* sheepGoatMotionSequences[32] = {
    sheep2_00, sheep2_01, sheep2_02, sheep2_03, sheep2_04, sheep2_05, sheep2_06, sheep2_07,
    sheep2_08, sheep2_09, sheep2_10, sheep2_11, sheep2_12, sheep2_13, sheep2_14, sheep2_15,
    sheep2_16, sheep2_17, sheep2_18, sheep2_19, sheep2_20, sheep2_21, sheep2_22, sheep2_23,
    sheep2_24, sheep2_25, sheep2_26, sheep2_27, sheep2_28, sheep2_29, sheep2_30, sheep2_31,
};

// son_0 (bank 1)
static const MotionStep son_0_00[] = {
    {CLIP(1, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_01[] = {
    {CLIP(1, 10, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(0, 0, 3, 2, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_02[] = {
    {CLIP(1, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_03[] = {
    {CLIP(1, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_04[] = {
    {CLIP(1, 64, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_05[] = {
    {CLIP(1, 21, Timed, 200, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_06[] = {
    {CLIP(1, 25, Once, 0, 0), OPTIONS(-1, -1, 3, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_07[] = {
    {CLIP(1, 62, Timed, 150, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 5, 3, 2, 1, 0, 0, 0)},
    {CLIP(1, 67, Once, 0, 0), DefaultOptions, RESIDENT(0, 5, 3, 2, 1, 0, 0, 0)},
    {CLIP(1, 0, Timed, 50, 0), DefaultOptions, RESIDENT(0, 5, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_08[] = {
    {CLIP(1, 67, Once, 0, 0), DefaultOptions, RESIDENT(0, 3, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_09[] = {
    {CLIP(1, 62, Once, 0, 0), DefaultOptions, RESIDENT(0, 7, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_10[] = {
    {CLIP(1, 65, Once, 0, 0), OPTIONS(-1, -1, 18, -1), RESIDENT(0, -3, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_11[] = {
    {CLIP(1, 61, Once, 0, 0), DefaultOptions, RESIDENT(0, -9, 3, 2, 1, 0, 0, 0)},
    {CLIP(1, 62, Repeat, 2, 0), DefaultOptions, RESIDENT(0, -9, 3, 2, 1, 0, 0, 0)},
    {CLIP(1, 63, Once, 0, 0), DefaultOptions, RESIDENT(0, -9, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_12[] = {
    {CLIP(1, 19, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_13[] = {
    {CLIP(1, 39, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_14[] = {
    {CLIP(1, 66, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_15[] = {
    {CLIP(1, 22, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_16[] = {
    {CLIP(1, 6, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 12)},
    END_MOTION,
};
static const MotionStep son_0_17[] = {
    {CLIP(1, 36, Hold, 0, 0), OPTIONS(10, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 12)},
    END_MOTION,
};
static const MotionStep son_0_18[] = {
    {CLIP(1, 2, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_19[] = {
    {CLIP(1, 38, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 2, 10)},
    END_MOTION,
};
static const MotionStep son_0_20[] = {
    {CLIP(1, 5, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_21[] = {
    {CLIP(1, 3, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 1, 10)},
    END_MOTION,
};
static const MotionStep son_0_22[] = {
    {CLIP(1, 28, Hold, 0, 0), OPTIONS(-1, -1, 5, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 2, 10)},
    END_MOTION,
};
static const MotionStep son_0_23[] = {
    {CLIP(1, 78, Timed, 110, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_24[] = {
    {CLIP(1, 80, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_25[] = {
    {CLIP(1, 84, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_26[] = {
    {CLIP(1, 95, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_27[] = {
    {CLIP(1, 85, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_28[] = {
    {CLIP(1, 85, Once, 0, Flag21 | Reverse), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_29[] = {
    {CLIP(1, 81, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_30[] = {
    {CLIP(1, 81, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 85, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_31[] = {
    {CLIP(1, 11, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), RESIDENT(0, 0, 3, 2, 0, 0, 1, 20)},
    {CLIP(1, 15, Timed, 310, Flag21), OPTIONS(6, -1, 0, -1), RESIDENT(0, 0, 3, 2, 0, 0, 1, 20)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 0, 0, 1, 20)},
    END_MOTION,
};
static const MotionStep son_0_32[] = {
    {CLIP(1, 11, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), RESIDENT(0, 0, 3, 2, 0, 0, 0, 0)},
    {CLIP(1, 17, Once, 0, Flag21), OPTIONS(8, -1, 2, -1), RESIDENT(0, 0, 3, 2, 0, 0, 0, 0)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_33[] = {
    {CLIP(1, 40, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 41, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 42, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_34[] = {
    {CLIP(1, 68, Once, 0, Flag21), OPTIONS(-1, -1, 10, -1), RESIDENT(0, -3, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(1, 0, Once, 0, 0), DefaultOptions, RESIDENT(0, -3, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_35[] = {
    {CLIP(1, 68, Once, 0, Flag21), DefaultOptions, RESIDENT(0, -3, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(1, 0, Once, 0, 0), DefaultOptions, RESIDENT(0, -3, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_36[] = {
    {CLIP(1, 64, Once, 0, Flag21), DefaultOptions, RESIDENT(0, -3, 3, 2, 1, CanMove, 6, 50)},
    {CLIP(1, 2, Timed, 200, 0), DefaultOptions, RESIDENT(0, -3, 3, 2, 1, CanMove, 6, 50)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, -3, 3, 2, 1, CanMove, 6, 50)},
    END_MOTION,
};
static const MotionStep son_0_37[] = {
    {CLIP(1, 72, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 3, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_38[] = {
    {CLIP(1, 73, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_39[] = {
    {CLIP(1, 74, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_40[] = {
    {CLIP(1, 73, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 73, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 73, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_41[] = {
    {CLIP(1, 76, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 3, 80)},
    END_MOTION,
};
static const MotionStep son_0_42[] = {
    {CLIP(1, 77, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 5, 20)},
    END_MOTION,
};
static const MotionStep son_0_43[] = {
    {CLIP(1, 75, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 1, 30)},
    END_MOTION,
};
static const MotionStep son_0_44[] = {
    {CLIP(1, 43, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_45[] = {
    {CLIP(1, 44, Hold, 0, 0), DefaultOptions, RESIDENT(0, -1, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_46[] = {
    {CLIP(1, 45, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 2, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_47[] = {
    {CLIP(1, 40, Timed, 85, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 41, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_48[] = {
    {CLIP(1, 41, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 0, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_49[] = {
    {CLIP(1, 42, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_50[] = {
    {CLIP(1, 20, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_51[] = {
    {CLIP(1, 29, Hold, 0, 0), OPTIONS(-1, -1, 6, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_52[] = {
    {CLIP(1, 11, Timed, 40, Flag21), OPTIONS(2, -1, -1, -1), RESIDENT(0, 0, 3, 3, 1, 0, 0, 0)},
    {CLIP(1, 16, Timed, 360, Flag21), OPTIONS(7, -1, 1, -1), RESIDENT(0, 0, 3, 3, 1, 0, 0, 0)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_53[] = {
    {CLIP(1, 24, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 5, 50)},
    END_MOTION,
};
static const MotionStep son_0_54[] = {
    {CLIP(1, 70, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 4, 30)},
    END_MOTION,
};
static const MotionStep son_0_55[] = {
    {CLIP(1, 78, Timed, 70, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 81, Timed, 30, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 3, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_56[] = {
    {CLIP(1, 84, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 80, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_57[] = {
    {CLIP(1, 95, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 80, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_58[] = {
    {CLIP(1, 27, Once, 0, Flag21), OPTIONS(-1, -1, 4, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_59[] = {
    {CLIP(1, 30, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_60[] = {
    {CLIP(1, 31, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_61[] = {
    {CLIP(1, 3, Timed, 70, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 4, Repeat, 4, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 3, Timed, 70, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_62[] = {
    {CLIP(1, 3, Timed, 70, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 1, 10)},
    {CLIP(1, 85, Once, 0, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 1, 10)},
    {CLIP(1, 28, Timed, 220, 0), OPTIONS(-1, 20, 5, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 1, 10)},
    {CLIP(1, 85, Once, 0, Flag21 | Reverse), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 1, 10)},
    {CLIP(1, 3, Timed, 70, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 1, 10)},
    END_MOTION,
};
static const MotionStep son_0_63[] = {
    {CLIP(1, 3, Timed, 70, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 1, 10)},
    {CLIP(1, 85, Once, 0, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 1, 10)},
    {CLIP(1, 29, Timed, 220, 0), OPTIONS(-1, 20, 6, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 1, 10)},
    {CLIP(1, 85, Once, 0, Flag21 | Reverse), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 1, 10)},
    {CLIP(1, 3, Timed, 70, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 1, 10)},
    END_MOTION,
};
static const MotionStep son_0_64[] = {
    {CLIP(1, 3, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 84, Once, 0, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 82, Once, 0, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 3, Timed, 70, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_65[] = {
    {CLIP(1, 26, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 5, 20)},
    END_MOTION,
};
static const MotionStep son_0_66[] = {
    {CLIP(1, 46, Timed, 60, Flag21), OPTIONS(12, -1, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 30)},
    {CLIP(1, 47, Timed, 35, 0), OPTIONS(13, -1, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 30)},
    END_MOTION,
};
static const MotionStep son_0_67[] = {
    {CLIP(1, 47, Hold, 0, 0), OPTIONS(13, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 6, 40)},
    END_MOTION,
};
static const MotionStep son_0_68[] = {
    {CLIP(1, 48, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 30)},
    END_MOTION,
};
static const MotionStep son_0_69[] = {
    {CLIP(1, 21, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_70[] = {
    {CLIP(1, 23, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_71[] = {
    {CLIP(1, 93, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_72[] = {
    {CLIP(1, 94, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_73[] = {
    {CLIP(1, 93, Timed, 135, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 23, Timed, 150, Flag21), OPTIONS(-1, 10, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 81, Timed, 40, Flag21), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 85, Timed, 90, Flag21), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 29, Timed, 40, 0), OPTIONS(-1, -1, 6, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_74[] = {
    {CLIP(1, 97, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_75[] = {
    {CLIP(1, 95, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 30, Once, 0, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 23, Timed, 160, 0), OPTIONS(-1, 21, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 81, Timed, 40, Flag21), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 85, Once, 0, Flag21), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(1, 28, Timed, 70, 0), OPTIONS(-1, 20, 5, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_76[] = {
    {CLIP(1, 85, Once, 0, Flag21 | Reverse), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 2, 10)},
    {CLIP(1, 3, Timed, 130, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 2, 10)},
    {CLIP(1, 85, Once, 0, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 2, 10)},
    {CLIP(1, 29, Timed, 70, 0), OPTIONS(-1, 20, 6, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 2, 10)},
    END_MOTION,
};
static const MotionStep son_0_77[] = {
    {CLIP(1, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(1, 2, Timed, 250, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_78[] = {
    {CLIP(1, 23, Timed, 200, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_79[] = {
    {CLIP(1, 93, Timed, 135, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 23, Timed, 150, 0), OPTIONS(-1, 10, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 81, Timed, 40, Flag21), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 85, Timed, 90, Flag21), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 28, Timed, 40, 0), OPTIONS(-1, -1, 5, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_80[] = {
    {CLIP(1, 78, Timed, 70, Flag21), OPTIONS(-1, 21, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 81, Timed, 35, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 85, Timed, 70, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 28, Timed, 70, 0), OPTIONS(-1, -1, 5, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_81[] = {
    {CLIP(1, 40, Timed, 200, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 1, CanMove, 6, 50)},
    {CLIP(1, 64, Timed, 170, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 1, CanMove, 6, 50)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 1, CanMove, 6, 50)},
    {CLIP(1, 21, Timed, 400, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 1, CanMove, 6, 50)},
    {CLIP(1, 64, Timed, 300, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 1, CanMove, 6, 50)},
    {CLIP(1, 2, Timed, 330, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 1, CanMove, 6, 50)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 1, CanMove, 6, 50)},
    END_MOTION,
};
static const MotionStep son_0_82[] = {
    {CLIP(1, 64, Timed, 110, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 1, CanMove, 4, 20)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 1, CanMove, 4, 20)},
    {CLIP(1, 2, Timed, 220, 0), OPTIONS(-1, 24, -1, -1), RESIDENT(0, 0, 3, 3, 1, CanMove, 4, 20)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 1, CanMove, 4, 20)},
    END_MOTION,
};
static const MotionStep son_0_83[] = {
    {CLIP(1, 49, Timed, 150, Flag21), OPTIONS(14, -1, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 4, 20)},
    END_MOTION,
};
static const MotionStep son_0_84[] = {
    {CLIP(1, 50, Hold, 0, 0), OPTIONS(15, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 4, 80)},
    END_MOTION,
};
static const MotionStep son_0_85[] = {
    {CLIP(1, 51, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 4, 20)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 4, 20)},
    END_MOTION,
};
static const MotionStep son_0_86[] = {
    {CLIP(1, 52, Timed, 60, 0), OPTIONS(16, -1, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 20)},
    END_MOTION,
};
static const MotionStep son_0_87[] = {
    {CLIP(1, 53, Hold, 0, 0), OPTIONS(17, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 4, 50)},
    END_MOTION,
};
static const MotionStep son_0_88[] = {
    {CLIP(1, 54, Once, 0, 0), OPTIONS(18, -1, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 20)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 20)},
    END_MOTION,
};
static const MotionStep son_0_89[] = {
    {CLIP(1, 55, Timed, 60, 0), OPTIONS(19, -1, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 20)},
    END_MOTION,
};
static const MotionStep son_0_90[] = {
    {CLIP(1, 56, Hold, 0, 0), OPTIONS(20, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 6, 50)},
    END_MOTION,
};
static const MotionStep son_0_91[] = {
    {CLIP(1, 57, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 20)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 20)},
    END_MOTION,
};
static const MotionStep son_0_92[] = {
    {CLIP(1, 10, Timed, 40, 0), OPTIONS(1, -1, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_93[] = {
    {CLIP(1, 18, Hold, 0, 0), OPTIONS(9, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove | ChildTimer, 5, 30)},
    END_MOTION,
};
static const MotionStep son_0_94[] = {
    {CLIP(1, 10, Timed, 200, 0), OPTIONS(1, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_95[] = {
    {CLIP(1, 71, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_96[] = {
    {CLIP(1, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 40, Timed, 300, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_97[] = {
    {CLIP(1, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 93, Timed, 85, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 0, Timed, 60, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 64, Timed, 150, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 0, Timed, 80, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 9, Timed, 35, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 0, Timed, 60, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 93, Timed, 50, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(1, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_98[] = {
    {CLIP(1, 21, Timed, 200, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_99[] = {
    {CLIP(1, 13, Timed, 210, 0), OPTIONS(4, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_0_100[] = {
    {CLIP(1, 5, Timed, 240, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, 0, 3, 99)},
    {CLIP(1, 33, Timed, 50, 0), OPTIONS(-1, 3, -1, -1), RESIDENT(0, 0, 3, 2, 2, 0, 3, 99)},
    {CLIP(1, 33, Timed, 50, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, 0, 3, 99)},
    {CLIP(1, 33, Timed, 50, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, 0, 3, 99)},
    END_MOTION,
};
static const MotionStep son_0_101[] = {
    {CLIP(1, 7, Once, 0, Flag21), OPTIONS(-1, -1, 12, -1), 0},
    {CLIP(1, 90, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep son_0_102[] = {
    {CLIP(1, 8, Once, 0, 0), DefaultOptions, 0},
    {CLIP(1, 91, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep son_0_103[] = {
    {CLIP(1, 0, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* childMotionSequences0[104] = {
    son_0_00, son_0_01, son_0_02, son_0_03, son_0_04, son_0_05, son_0_06, son_0_07, son_0_08,
    son_0_09, son_0_10, son_0_11, son_0_12, son_0_13, son_0_14, son_0_15, son_0_16, son_0_17,
    son_0_18, son_0_19, son_0_20, son_0_21, son_0_22, son_0_23, son_0_24, son_0_25, son_0_26,
    son_0_27, son_0_28, son_0_29, son_0_30, son_0_31, son_0_32, son_0_33, son_0_34, son_0_35,
    son_0_36, son_0_37, son_0_38, son_0_39, son_0_40, son_0_41, son_0_42, son_0_43, son_0_44,
    son_0_45, son_0_46, son_0_47, son_0_48, son_0_49, son_0_50, son_0_51, son_0_52, son_0_53,
    son_0_54, son_0_55, son_0_56, son_0_57, son_0_58, son_0_59, son_0_60, son_0_61, son_0_62,
    son_0_63, son_0_64, son_0_65, son_0_66, son_0_67, son_0_68, son_0_69, son_0_70, son_0_71,
    son_0_72, son_0_73, son_0_74, son_0_75, son_0_76, son_0_77, son_0_78, son_0_79, son_0_80,
    son_0_81, son_0_82, son_0_83, son_0_84, son_0_85, son_0_86, son_0_87, son_0_88, son_0_89,
    son_0_90, son_0_91, son_0_92, son_0_93, son_0_94, son_0_95, son_0_96, son_0_97, son_0_98,
    son_0_99, son_0_100, son_0_101, son_0_102, son_0_103,
};

// son_1 (bank 2)
static const MotionStep son_1_00[] = {
    {CLIP(0, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_02[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_03[] = {
    {CLIP(0, 111, Once, 0, 0), OPTIONS(83, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_04[] = {
    {CLIP(0, 111, Once, 0, Reverse), OPTIONS(83, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_05[] = {
    {CLIP(2, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_06[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_07[] = {
    {CLIP(2, 0, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_08[] = {
    {CLIP(0, 0, Timed, 80, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_09[] = {
    {CLIP(0, 85, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_10[] = {
    {CLIP(2, 7, Once, 0, 0), OPTIONS(-1, -1, 6, -1), RESIDENT(0, 5, 3, 2, 2, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_11[] = {
    {CLIP(2, 13, Once, 0, 0), OPTIONS(-1, -1, 10, -1), RESIDENT(0, 3, 3, 2, 2, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_12[] = {
    {CLIP(2, 13, Timed, 130, 0), OPTIONS(-1, -1, 10, -1), RESIDENT(0, 7, 3, 2, 2, 0, 3, 40)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 7, 3, 2, 2, 0, 3, 40)},
    END_MOTION,
};
static const MotionStep son_1_13[] = {
    {CLIP(2, 8, Once, 0, 0), OPTIONS(-1, -1, 7, -1), RESIDENT(0, -3, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(2, 9, Once, 0, 0), OPTIONS(-1, -1, 8, -1), RESIDENT(0, -3, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_14[] = {
    {CLIP(2, 10, Once, 0, 0), OPTIONS(-1, -1, 9, -1), RESIDENT(0, -8, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(2, 11, Once, 0, 0), OPTIONS(-1, -1, 26, -1), RESIDENT(0, -8, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(2, 17, Timed, 250, 0), OPTIONS(-1, 20, 30, -1), RESIDENT(0, -8, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, -8, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_15[] = {
    {CLIP(0, 103, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_16[] = {
    {CLIP(0, 106, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_17[] = {
    {CLIP(2, 14, Timed, 150, 0), OPTIONS(-1, -1, 11, -1), RESIDENT(0, 0, 3, 1, 1, 0, 3, 40)},
    {CLIP(2, 15, Timed, 150, 0), OPTIONS(-1, 22, 28, -1), RESIDENT(0, 0, 3, 1, 1, 0, 3, 40)},
    {CLIP(2, 5, Timed, 250, 0), OPTIONS(-1, 22, -1, -1), RESIDENT(0, 0, 3, 1, 1, 0, 3, 40)},
    {CLIP(0, 0, Timed, 80, 0), DefaultOptions, RESIDENT(0, 0, 3, 1, 1, 0, 3, 40)},
    END_MOTION,
};
static const MotionStep son_1_18[] = {
    {CLIP(2, 4, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 1, 1, 0, 2, 30)},
    END_MOTION,
};
static const MotionStep son_1_19[] = {
    {CLIP(0, 7, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(0, 0, 3, 1, 1, 0, 5, 10)},
    END_MOTION,
};
static const MotionStep son_1_20[] = {
    {CLIP(0, 8, Hold, 0, ScaleSpeed), OPTIONS(5, -1, -1, -1), RESIDENT(0, 0, 3, 1, 1, 0, 5, 20)},
    END_MOTION,
};
static const MotionStep son_1_21[] = {
    {CLIP(0, 2, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 2, 50)},
    END_MOTION,
};
static const MotionStep son_1_22[] = {
    {CLIP(2, 5, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 2, 10)},
    END_MOTION,
};
static const MotionStep son_1_23[] = {
    {CLIP(2, 24, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_24[] = {
    {CLIP(2, 1, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 1, 10)},
    END_MOTION,
};
static const MotionStep son_1_25[] = {
    {CLIP(2, 2, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 2, 20)},
    END_MOTION,
};
static const MotionStep son_1_26[] = {
    {CLIP(2, 56, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_27[] = {
    {CLIP(2, 51, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_28[] = {
    {CLIP(2, 54, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 1, 10)},
    END_MOTION,
};
static const MotionStep son_1_29[] = {
    {CLIP(2, 55, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 2, 10)},
    END_MOTION,
};
static const MotionStep son_1_30[] = {
    {CLIP(2, 49, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 1, 10)},
    END_MOTION,
};
static const MotionStep son_1_31[] = {
    {CLIP(2, 50, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 2, 10)},
    END_MOTION,
};
static const MotionStep son_1_32[] = {
    {CLIP(2, 52, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 1, 10)},
    END_MOTION,
};
static const MotionStep son_1_33[] = {
    {CLIP(2, 53, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 2, 10)},
    END_MOTION,
};
static const MotionStep son_1_34[] = {
    {CLIP(0, 16, Timed, 35, Flag21), OPTIONS(10, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    {CLIP(0, 36, Timed, 130, Flag21), OPTIONS(20, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    {CLIP(0, 37, Timed, 110, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    END_MOTION,
};
static const MotionStep son_1_35[] = {
    {CLIP(0, 16, Timed, 40, Flag21), OPTIONS(10, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 38, Once, 0, Flag21), OPTIONS(21, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 70, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_36[] = {
    {CLIP(2, 16, Once, 0, 0), OPTIONS(-1, -1, 29, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(2, 17, Timed, 100, 0), OPTIONS(-1, -1, 30, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(2, 16, Once, 0, Reverse), OPTIONS(-1, -1, 29, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_37[] = {
    {CLIP(0, 10, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 50, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_38[] = {
    {CLIP(0, 20, Timed, 90, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(0, 60, Timed, 67, 0), OPTIONS(48, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_39[] = {
    {CLIP(2, 8, Once, 0, 0), OPTIONS(-1, -1, 7, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_40[] = {
    {CLIP(2, 9, Once, 0, 0), OPTIONS(-1, -1, 8, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_41[] = {
    {CLIP(2, 12, Once, 0, 0), OPTIONS(-1, -1, 27, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_42[] = {
    {CLIP(2, 10, Once, 0, 0), OPTIONS(-1, -1, 9, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_43[] = {
    {CLIP(2, 6, Once, 0, 0), OPTIONS(-1, -1, 5, -1), RESIDENT(0, -1, 3, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_44[] = {
    {CLIP(2, 16, Once, 0, 0), OPTIONS(-1, -1, 29, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(2, 17, Repeat, 2, 0), OPTIONS(-1, -1, 30, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(2, 20, Once, 0, 0), OPTIONS(-1, -1, 33, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_45[] = {
    {CLIP(0, 104, Once, 0, 0), OPTIONS(79, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_46[] = {
    {CLIP(0, 105, Once, 0, 0), OPTIONS(80, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_47[] = {
    {CLIP(0, 108, Once, 0, 0), OPTIONS(82, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_48[] = {
    {CLIP(2, 48, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_49[] = {
    {CLIP(2, 16, Once, 0, Flag21), OPTIONS(-1, -1, 29, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(2, 17, Repeat, 2, 0), OPTIONS(-1, -1, 30, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(2, 20, Once, 0, Flag21), OPTIONS(-1, -1, 33, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_50[] = {
    {CLIP(0, 72, Timed, 40, Flag21), OPTIONS(55, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 5, 10)},
    {CLIP(2, 21, Timed, 100, Flag21), OPTIONS(1, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 5, 10)},
    {CLIP(2, 22, Timed, 40, 0), OPTIONS(2, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 5, 10)},
    END_MOTION,
};
static const MotionStep son_1_51[] = {
    {CLIP(2, 22, Hold, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 5, 5)},
    END_MOTION,
};
static const MotionStep son_1_52[] = {
    {CLIP(2, 23, Once, 0, Flag21), OPTIONS(3, -1, 34, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(0, 2, Timed, 300, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 100, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(0, 72, Timed, 35, 0), OPTIONS(55, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(2, 21, Once, 0, Flag21), OPTIONS(1, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(2, 22, Timed, 40, 0), OPTIONS(2, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_53[] = {
    {CLIP(2, 23, Once, 0, Flag21), OPTIONS(3, -1, 34, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 72, Timed, 40, Flag21), OPTIONS(55, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_54[] = {
    {CLIP(0, 0, Timed, 70, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 2, Timed, 100, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_55[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 6, 20)},
    {CLIP(2, 56, Timed, 190, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 6, 20)},
    {CLIP(2, 32, Timed, 150, Flag21), OPTIONS(4, -1, 13, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 6, 20)},
    {CLIP(2, 33, Timed, 40, 0), OPTIONS(5, -1, 14, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 6, 20)},
    END_MOTION,
};
static const MotionStep son_1_56[] = {
    {CLIP(2, 33, Hold, 0, 0), OPTIONS(5, -1, 14, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 6, 50)},
    END_MOTION,
};
static const MotionStep son_1_57[] = {
    {CLIP(2, 34, Once, 0, 0), OPTIONS(6, -1, 15, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_58[] = {
    {CLIP(2, 35, Once, 0, 0), OPTIONS(7, -1, 16, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_59[] = {
    {CLIP(2, 36, Once, 0, Flag21), OPTIONS(8, -1, 17, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(2, 51, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 85, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_60[] = {
    {CLIP(2, 42, Timed, 50, Flag21), OPTIONS(-1, -1, 22, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 3, 99)},
    {CLIP(2, 43, Repeat, 3, 0), OPTIONS(-1, -1, 38, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 3, 99)},
    {CLIP(2, 44, Timed, 120, Flag21), OPTIONS(-1, -1, 39, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 3, 99)},
    END_MOTION,
};
static const MotionStep son_1_61[] = {
    {CLIP(2, 28, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_62[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 2, Timed, 50, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 48, Timed, 50, Flag21), OPTIONS(31, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 16, Timed, 40, Flag21), OPTIONS(10, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 2, Timed, 60, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_63[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    {CLIP(0, 10, Timed, 70, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    END_MOTION,
};
static const MotionStep son_1_64[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    {CLIP(0, 13, Timed, 50, Flag21), OPTIONS(7, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    {CLIP(2, 0, Timed, 90, Flag21 | Reverse), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    END_MOTION,
};
static const MotionStep son_1_65[] = {
    {CLIP(2, 48, Timed, 200, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_66[] = {
    {CLIP(2, 5, Timed, 300, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_67[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    {CLIP(2, 56, Timed, 190, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    {CLIP(2, 37, Timed, 150, Flag21), OPTIONS(9, -1, 18, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    {CLIP(2, 38, Timed, 40, 0), OPTIONS(10, -1, 19, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_68[] = {
    {CLIP(2, 38, Hold, 0, 0), OPTIONS(10, -1, 19, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 6, 30)},
    END_MOTION,
};
static const MotionStep son_1_69[] = {
    {CLIP(2, 39, Once, 0, 0), OPTIONS(11, -1, 20, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_70[] = {
    {CLIP(2, 40, Once, 0, 0), OPTIONS(12, -1, 36, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_71[] = {
    {CLIP(2, 41, Once, 0, Flag21), OPTIONS(13, -1, 21, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(2, 51, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(0, 85, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_72[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(2, 56, Timed, 190, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(2, 37, Timed, 150, Flag21), OPTIONS(9, -1, 18, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(2, 38, Timed, 40, 0), OPTIONS(10, -1, 19, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_73[] = {
    {CLIP(2, 38, Hold, 0, 0), OPTIONS(10, -1, 19, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 4, 80)},
    END_MOTION,
};
static const MotionStep son_1_74[] = {
    {CLIP(2, 39, Once, 0, 0), OPTIONS(11, -1, 20, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_75[] = {
    {CLIP(2, 40, Once, 0, 0), OPTIONS(12, -1, 36, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_76[] = {
    {CLIP(2, 41, Once, 0, Flag21), OPTIONS(13, -1, 21, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(2, 51, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 85, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_77[] = {
    {CLIP(2, 3, Once, 0, 0), OPTIONS(-1, -1, 4, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 30)},
    END_MOTION,
};
static const MotionStep son_1_78[] = {
    {CLIP(2, 45, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    {CLIP(2, 46, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    {CLIP(2, 47, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    END_MOTION,
};
static const MotionStep son_1_79[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 40)},
    {CLIP(0, 2, Timed, 40, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 40)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 40)},
    {CLIP(0, 2, Timed, 40, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 40)},
    {CLIP(0, 0, Timed, 35, 0), OPTIONS(-1, 9, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 40)},
    {CLIP(0, 20, Timed, 170, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 40)},
    {CLIP(0, 27, Timed, 40, Flag21), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 40)},
    {CLIP(0, 28, Timed, 30, Flag21), OPTIONS(-1, 9, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 40)},
    {CLIP(0, 0, Timed, 30, 0), OPTIONS(-1, 9, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 40)},
    END_MOTION,
};
static const MotionStep son_1_80[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    {CLIP(0, 35, Timed, 80, 0), OPTIONS(19, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    {CLIP(0, 35, Timed, 80, 0), OPTIONS(19, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    {CLIP(0, 17, Timed, 130, 0), OPTIONS(11, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    END_MOTION,
};
static const MotionStep son_1_81[] = {
    {CLIP(0, 22, Once, 0, 0), OPTIONS(-1, -1, 1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_82[] = {
    {CLIP(2, 31, Once, 0, 0), OPTIONS(-1, -1, 12, -1), RESIDENT(0, -2, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_83[] = {
    {CLIP(2, 30, Timed, 200, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_84[] = {
    {CLIP(2, 30, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_85[] = {
    {CLIP(2, 25, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_86[] = {
    {CLIP(2, 26, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_87[] = {
    {CLIP(2, 56, Timed, 100, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(2, 53, Timed, 120, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(2, 2, Timed, 70, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_88[] = {
    {CLIP(2, 55, Timed, 160, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(2, 51, Timed, 260, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_89[] = {
    {CLIP(2, 56, Timed, 130, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(2, 52, Timed, 90, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(2, 1, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_90[] = {
    {CLIP(2, 54, Timed, 140, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(2, 51, Timed, 220, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_1_91[] = {
    {CLIP(0, 20, Timed, 150, 0), DefaultOptions, RESIDENT(0, -5, 3, 2, 1, 0, 2, 20)},
    {CLIP(2, 16, Once, 0, Flag21), OPTIONS(-1, -1, 29, -1), RESIDENT(0, -5, 3, 2, 1, 0, 2, 20)},
    {CLIP(2, 17, Timed, 60, 0), OPTIONS(-1, 18, 30, -1), RESIDENT(0, -5, 3, 2, 1, 0, 2, 20)},
    {CLIP(2, 20, Once, 0, Flag21), OPTIONS(-1, -1, 33, -1), RESIDENT(0, -5, 3, 2, 1, 0, 2, 20)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, -5, 3, 2, 1, 0, 2, 20)},
    END_MOTION,
};
const MotionStep* childMotionSequences1[92] = {
    son_1_00, son_1_01, son_1_02, son_1_03, son_1_04, son_1_05, son_1_06, son_1_07, son_1_08,
    son_1_09, son_1_10, son_1_11, son_1_12, son_1_13, son_1_14, son_1_15, son_1_16, son_1_17,
    son_1_18, son_1_19, son_1_20, son_1_21, son_1_22, son_1_23, son_1_24, son_1_25, son_1_26,
    son_1_27, son_1_28, son_1_29, son_1_30, son_1_31, son_1_32, son_1_33, son_1_34, son_1_35,
    son_1_36, son_1_37, son_1_38, son_1_39, son_1_40, son_1_41, son_1_42, son_1_43, son_1_44,
    son_1_45, son_1_46, son_1_47, son_1_48, son_1_49, son_1_50, son_1_51, son_1_52, son_1_53,
    son_1_54, son_1_55, son_1_56, son_1_57, son_1_58, son_1_59, son_1_60, son_1_61, son_1_62,
    son_1_63, son_1_64, son_1_65, son_1_66, son_1_67, son_1_68, son_1_69, son_1_70, son_1_71,
    son_1_72, son_1_73, son_1_74, son_1_75, son_1_76, son_1_77, son_1_78, son_1_79, son_1_80,
    son_1_81, son_1_82, son_1_83, son_1_84, son_1_85, son_1_86, son_1_87, son_1_88, son_1_89,
    son_1_90, son_1_91,
};

// son_2 (bank 3)
static const MotionStep son_2_00[] = {
    {CLIP(0, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_01[] = {
    {CLIP(0, 3, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(0, 0, 3, 2, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_02[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_03[] = {
    {CLIP(0, 111, Once, 0, 0), OPTIONS(83, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_04[] = {
    {CLIP(0, 111, Once, 0, Reverse), OPTIONS(83, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_05[] = {
    {CLIP(3, 1, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_06[] = {
    {CLIP(0, 109, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_07[] = {
    {CLIP(3, 1, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_08[] = {
    {CLIP(0, 0, Timed, 80, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_09[] = {
    {CLIP(0, 85, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_10[] = {
    {CLIP(3, 15, Once, 0, 0), OPTIONS(-1, -1, 6, -1), RESIDENT(0, 5, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_11[] = {
    {CLIP(3, 46, Once, 0, 0), OPTIONS(-1, -1, 37, -1), RESIDENT(0, 3, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_12[] = {
    {CLIP(3, 21, Timed, 130, Flag21), DefaultOptions, RESIDENT(0, 7, 3, 2, 1, 0, 3, 50)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 7, 3, 2, 1, 0, 3, 50)},
    END_MOTION,
};
static const MotionStep son_2_13[] = {
    {CLIP(3, 16, Once, 0, 0), OPTIONS(-1, -1, 10, -1), RESIDENT(0, -3, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_14[] = {
    {CLIP(3, 17, Timed, 80, 0), OPTIONS(-1, -1, 11, -1), RESIDENT(0, -8, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 18, Once, 0, 0), OPTIONS(-1, 20, 12, -1), RESIDENT(0, -8, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 19, Once, 0, 0), OPTIONS(-1, -1, 13, -1), RESIDENT(0, -8, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 25, Timed, 250, 0), OPTIONS(-1, 20, 18, -1), RESIDENT(0, -8, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, -8, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_15[] = {
    {CLIP(0, 103, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_16[] = {
    {CLIP(0, 106, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 3, 20)},
    END_MOTION,
};
static const MotionStep son_2_17[] = {
    {CLIP(3, 22, Timed, 150, 0), OPTIONS(-1, -1, 15, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 23, Timed, 150, 0), OPTIONS(-1, 22, 16, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 11, Timed, 250, 0), OPTIONS(-1, 22, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 0, Timed, 80, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_18[] = {
    {CLIP(3, 10, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 2, 10)},
    END_MOTION,
};
static const MotionStep son_2_19[] = {
    {CLIP(0, 7, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(0, 0, 3, 1, 1, 0, 5, 10)},
    END_MOTION,
};
static const MotionStep son_2_20[] = {
    {CLIP(0, 8, Hold, 0, ScaleSpeed), OPTIONS(5, -1, -1, -1), RESIDENT(0, 0, 3, 1, 1, 0, 5, 10)},
    END_MOTION,
};
static const MotionStep son_2_21[] = {
    {CLIP(0, 2, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_22[] = {
    {CLIP(3, 11, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 2, 10)},
    END_MOTION,
};
static const MotionStep son_2_23[] = {
    {CLIP(3, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_24[] = {
    {CLIP(3, 7, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 1, 20)},
    END_MOTION,
};
static const MotionStep son_2_25[] = {
    {CLIP(3, 8, Hold, 0, 0), OPTIONS(-1, -1, 3, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 2, 20)},
    END_MOTION,
};
static const MotionStep son_2_26[] = {
    {CLIP(3, 64, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_27[] = {
    {CLIP(3, 47, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_28[] = {
    {CLIP(3, 52, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_29[] = {
    {CLIP(3, 54, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_30[] = {
    {CLIP(3, 53, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_31[] = {
    {CLIP(3, 55, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_32[] = {
    {CLIP(3, 48, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_33[] = {
    {CLIP(3, 49, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_34[] = {
    {CLIP(0, 15, Timed, 35, Flag21), OPTIONS(9, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 10)},
    {CLIP(0, 36, Timed, 130, Flag21), OPTIONS(20, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 10)},
    {CLIP(0, 37, Timed, 110, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 10)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 1, 10)},
    END_MOTION,
};
static const MotionStep son_2_35[] = {
    {CLIP(0, 15, Timed, 40, Flag21), OPTIONS(9, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 38, Once, 0, Flag21), OPTIONS(21, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 70, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_36[] = {
    {CLIP(3, 23, Once, 0, 0), OPTIONS(-1, -1, 16, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_37[] = {
    {CLIP(3, 24, Once, 0, 0), OPTIONS(-1, -1, 17, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_38[] = {
    {CLIP(3, 25, Hold, 0, 0), OPTIONS(-1, -1, 18, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_39[] = {
    {CLIP(3, 26, Once, 0, 0), OPTIONS(-1, -1, 19, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_40[] = {
    {CLIP(3, 27, Once, 0, 0), OPTIONS(-1, -1, 20, -1), RESIDENT(0, 0, 3, 3, 3, 0, 3, 50)},
    END_MOTION,
};
static const MotionStep son_2_41[] = {
    {CLIP(3, 28, Once, 0, 0), OPTIONS(-1, -1, 21, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_42[] = {
    {CLIP(3, 24, Once, 0, 0), OPTIONS(-1, -1, 17, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 25, Repeat, 2, 0), OPTIONS(-1, -1, 18, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 28, Once, 0, 0), OPTIONS(-1, -1, 21, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_43[] = {
    {CLIP(3, 12, Once, 0, 0), OPTIONS(-1, -1, 4, -1), RESIDENT(0, -2, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_44[] = {
    {CLIP(3, 21, Once, 0, 0), DefaultOptions, RESIDENT(0, 3, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_45[] = {
    {CLIP(3, 24, Timed, 50, 0), OPTIONS(-1, -1, 17, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_46[] = {
    {CLIP(3, 25, Hold, 0, 0), OPTIONS(-1, -1, 18, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_47[] = {
    {CLIP(3, 28, Once, 0, 0), OPTIONS(-1, -1, 21, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_48[] = {
    {CLIP(3, 26, Once, 0, 0), OPTIONS(-1, -1, 19, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_49[] = {
    {CLIP(3, 27, Once, 0, 0), OPTIONS(-1, -1, 20, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 3, 50)},
    END_MOTION,
};
static const MotionStep son_2_50[] = {
    {CLIP(3, 11, Repeat, 2, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_51[] = {
    {CLIP(3, 24, Once, 0, 0), OPTIONS(-1, -1, 17, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 25, Repeat, 2, 0), OPTIONS(-1, -1, 18, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 28, Once, 0, 0), OPTIONS(-1, -1, 21, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_52[] = {
    {CLIP(0, 72, Timed, 40, Flag21), OPTIONS(55, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 5, 10)},
    {CLIP(3, 43, Timed, 100, Flag21), OPTIONS(14, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 5, 10)},
    {CLIP(3, 44, Timed, 40, 0), OPTIONS(15, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 5, 10)},
    END_MOTION,
};
static const MotionStep son_2_53[] = {
    {CLIP(3, 44, Hold, 0, 0), OPTIONS(15, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 5, 5)},
    END_MOTION,
};
static const MotionStep son_2_54[] = {
    {CLIP(3, 45, Once, 0, Flag21), OPTIONS(16, -1, 36, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(0, 2, Timed, 300, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 100, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(0, 72, Timed, 35, 0), OPTIONS(55, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 43, Once, 0, Flag21), OPTIONS(14, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 44, Timed, 40, 0), OPTIONS(15, -1, -1, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_55[] = {
    {CLIP(3, 45, Once, 0, Flag21), OPTIONS(16, -1, 36, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 72, Once, 0, Flag21), OPTIONS(55, -1, -1, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_56[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 64, Timed, 130, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 30, Timed, 150, Flag21), OPTIONS(4, -1, 23, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 31, Timed, 40, 0), OPTIONS(5, -1, 24, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_57[] = {
    {CLIP(3, 31, Hold, 0, 0), OPTIONS(5, -1, 24, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 6, 50)},
    END_MOTION,
};
static const MotionStep son_2_58[] = {
    {CLIP(3, 32, Once, 0, 0), OPTIONS(6, -1, 25, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_59[] = {
    {CLIP(3, 33, Once, 0, 0), OPTIONS(7, -1, 26, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_60[] = {
    {CLIP(3, 34, Once, 0, Flag21), OPTIONS(8, -1, 27, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(3, 47, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 85, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_61[] = {
    {CLIP(3, 40, Timed, 50, Flag21), OPTIONS(-1, -1, 33, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 3, 99)},
    {CLIP(3, 41, Repeat, 2, 0), OPTIONS(-1, -1, 34, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 3, 99)},
    {CLIP(3, 42, Timed, 120, Flag21), OPTIONS(-1, -1, 35, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 3, 99)},
    END_MOTION,
};
static const MotionStep son_2_62[] = {
    {CLIP(3, 5, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_63[] = {
    {CLIP(3, 13, Once, 0, 0), DefaultOptions, RESIDENT(0, -2, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_64[] = {
    {CLIP(3, 14, Timed, 200, 0), OPTIONS(-1, -1, 5, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_65[] = {
    {CLIP(3, 13, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_66[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 10, Timed, 70, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_67[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 2, Timed, 300, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_68[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 4, 20)},
    {CLIP(3, 64, Timed, 130, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 4, 20)},
    {CLIP(3, 35, Timed, 150, Flag21), OPTIONS(9, -1, 28, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 4, 20)},
    {CLIP(3, 36, Timed, 40, 0), OPTIONS(10, -1, 29, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 4, 20)},
    END_MOTION,
};
static const MotionStep son_2_69[] = {
    {CLIP(3, 36, Hold, 0, 0), OPTIONS(10, -1, 29, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 4, 80)},
    END_MOTION,
};
static const MotionStep son_2_70[] = {
    {CLIP(3, 37, Once, 0, 0), OPTIONS(11, -1, 30, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_71[] = {
    {CLIP(3, 38, Once, 0, 0), OPTIONS(12, -1, 31, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_72[] = {
    {CLIP(3, 39, Once, 0, Flag21), OPTIONS(13, -1, 32, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 4, 20)},
    {CLIP(3, 47, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 4, 20)},
    {CLIP(0, 85, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 4, 20)},
    END_MOTION,
};
static const MotionStep son_2_73[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, 0, 6, 20)},
    {CLIP(3, 64, Timed, 130, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, 0, 6, 20)},
    {CLIP(3, 35, Timed, 150, Flag21), OPTIONS(9, -1, 28, -1), RESIDENT(0, 0, 3, 3, 3, 0, 6, 20)},
    {CLIP(3, 36, Timed, 40, 0), OPTIONS(10, -1, 29, -1), RESIDENT(0, 0, 3, 3, 3, 0, 6, 20)},
    END_MOTION,
};
static const MotionStep son_2_74[] = {
    {CLIP(3, 36, Hold, 0, 0), OPTIONS(10, -1, 29, -1), RESIDENT(0, 0, 3, 2, 2, CanMove | ChildTimer, 6, 50)},
    END_MOTION,
};
static const MotionStep son_2_75[] = {
    {CLIP(3, 37, Once, 0, 0), OPTIONS(11, -1, 30, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_76[] = {
    {CLIP(3, 38, Once, 0, 0), OPTIONS(12, -1, 31, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_77[] = {
    {CLIP(3, 39, Once, 0, Flag21), OPTIONS(13, -1, 32, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 20)},
    {CLIP(3, 47, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 20)},
    {CLIP(0, 85, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 6, 20)},
    END_MOTION,
};
static const MotionStep son_2_78[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 20)},
    {CLIP(0, 2, Timed, 40, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 20)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 20)},
    {CLIP(0, 2, Timed, 40, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 20)},
    {CLIP(0, 0, Timed, 35, 0), OPTIONS(-1, 9, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 20)},
    {CLIP(0, 20, Timed, 170, 0), OPTIONS(-1, 20, 1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 20)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 21, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 20)},
    END_MOTION,
};
static const MotionStep son_2_79[] = {
    {CLIP(3, 9, Once, 0, 0), OPTIONS(-1, -1, 9, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_80[] = {
    {CLIP(0, 25, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 21, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    {CLIP(0, 25, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    {CLIP(0, 0, Timed, 70, 0), OPTIONS(-1, 21, -1, -1), RESIDENT(0, 0, 3, 2, 1, CanMove, 5, 30)},
    END_MOTION,
};
static const MotionStep son_2_81[] = {
    {CLIP(0, 22, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_82[] = {
    {CLIP(3, 64, Timed, 100, Flag21), OPTIONS(-1, 20, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(3, 49, Timed, 80, Flag21), OPTIONS(-1, 10, -1, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(3, 8, Timed, 70, 0), OPTIONS(-1, -1, 3, -1), RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_83[] = {
    {CLIP(3, 54, Timed, 160, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 47, Timed, 260, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_84[] = {
    {CLIP(3, 64, Timed, 130, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(3, 48, Timed, 90, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    {CLIP(3, 7, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_85[] = {
    {CLIP(3, 52, Timed, 140, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 47, Timed, 220, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_86[] = {
    {CLIP(0, 0, Timed, 40, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 64, Timed, 100, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 50, Timed, 160, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 29, Timed, 40, 0), OPTIONS(-1, -1, 22, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_87[] = {
    {CLIP(3, 29, Hold, 0, 0), OPTIONS(-1, -1, 22, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_88[] = {
    {CLIP(3, 62, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 47, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(3, 12, Once, 0, 0), OPTIONS(-1, -1, 4, -1), RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    {CLIP(0, 0, Once, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_89[] = {
    {CLIP(3, 63, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 14, Once, 0, 0), OPTIONS(-1, -1, 5, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 13, Timed, 200, 0), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 61, Once, 0, Flag21), DefaultOptions, RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    {CLIP(3, 29, Once, 0, 0), OPTIONS(-1, -1, 22, -1), RESIDENT(0, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_90[] = {
    {CLIP(0, 20, Timed, 150, 0), OPTIONS(-1, -1, 1, -1), RESIDENT(0, -5, 3, 2, 1, 0, 2, 20)},
    {CLIP(3, 24, Once, 0, Flag21), OPTIONS(-1, -1, 17, -1), RESIDENT(0, -5, 3, 2, 1, 0, 2, 20)},
    {CLIP(3, 25, Timed, 60, 0), OPTIONS(-1, 18, 18, -1), RESIDENT(0, -5, 3, 2, 1, 0, 2, 20)},
    {CLIP(3, 28, Once, 0, Flag21), OPTIONS(-1, -1, 21, -1), RESIDENT(0, -5, 3, 2, 1, 0, 2, 20)},
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, -5, 3, 2, 1, 0, 2, 20)},
    END_MOTION,
};
static const MotionStep son_2_91[] = {
    {CLIP(0, 51, Hold, 0, 0), OPTIONS(32, -1, -1, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_92[] = {
    {CLIP(0, 0, Timed, 40, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    {CLIP(3, 22, Once, 0, 0), OPTIONS(-1, -1, 15, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep son_2_93[] = {
    {CLIP(0, 103, Timed, 70, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    {CLIP(0, 103, Timed, 70, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    {CLIP(0, 103, Timed, 70, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    {CLIP(0, 103, Timed, 70, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* childMotionSequences2[94] = {
    son_2_00, son_2_01, son_2_02, son_2_03, son_2_04, son_2_05, son_2_06, son_2_07, son_2_08,
    son_2_09, son_2_10, son_2_11, son_2_12, son_2_13, son_2_14, son_2_15, son_2_16, son_2_17,
    son_2_18, son_2_19, son_2_20, son_2_21, son_2_22, son_2_23, son_2_24, son_2_25, son_2_26,
    son_2_27, son_2_28, son_2_29, son_2_30, son_2_31, son_2_32, son_2_33, son_2_34, son_2_35,
    son_2_36, son_2_37, son_2_38, son_2_39, son_2_40, son_2_41, son_2_42, son_2_43, son_2_44,
    son_2_45, son_2_46, son_2_47, son_2_48, son_2_49, son_2_50, son_2_51, son_2_52, son_2_53,
    son_2_54, son_2_55, son_2_56, son_2_57, son_2_58, son_2_59, son_2_60, son_2_61, son_2_62,
    son_2_63, son_2_64, son_2_65, son_2_66, son_2_67, son_2_68, son_2_69, son_2_70, son_2_71,
    son_2_72, son_2_73, son_2_74, son_2_75, son_2_76, son_2_77, son_2_78, son_2_79, son_2_80,
    son_2_81, son_2_82, son_2_83, son_2_84, son_2_85, son_2_86, son_2_87, son_2_88, son_2_89,
    son_2_90, son_2_91, son_2_92, son_2_93,
};

// sua_0 (bank 14)
static const MotionStep sua_0_00[] = {
    {CLIP(14, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_01[] = {
    {CLIP(14, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_02[] = {
    {CLIP(14, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_03[] = {
    {CLIP(14, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_04[] = {
    {CLIP(14, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_05[] = {
    {CLIP(14, 4, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_06[] = {
    {CLIP(14, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_07[] = {
    {CLIP(14, 5, Hold, 0, 0), DefaultOptions, RESIDENT(3, 2, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_08[] = {
    {CLIP(14, 6, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(0, -2, 3, 2, 2, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_09[] = {
    {CLIP(14, 7, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_10[] = {
    {CLIP(14, 4, Repeat, 1, Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep sua_0_11[] = {
    {CLIP(14, 0, Timed, 110, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* suaMotionSequences[12] = {
    sua_0_00, sua_0_01, sua_0_02, sua_0_03, sua_0_04, sua_0_05, sua_0_06, sua_0_07, sua_0_08,
    sua_0_09, sua_0_10, sua_0_11,
};

// taka_0 (bank 7)
static const MotionStep taka_0_00[] = {
    {CLIP(7, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep taka_0_01[] = {
    {CLIP(7, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep taka_0_02[] = {
    {CLIP(7, 1, Hold, 0, ScaleSpeed), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep taka_0_03[] = {
    {CLIP(7, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep taka_0_04[] = {
    {CLIP(7, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep taka_0_05[] = {
    {CLIP(7, 4, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep taka_0_06[] = {
    {CLIP(7, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep taka_0_07[] = {
    {CLIP(7, 5, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 3, 2, 1, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep taka_0_08[] = {
    {CLIP(7, 6, Hold, 0, 0), OPTIONS(3, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep taka_0_09[] = {
    {CLIP(7, 7, Hold, 0, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep taka_0_10[] = {
    {CLIP(7, 7, Timed, 300, 0), OPTIONS(-1, 18, -1, -1), RESIDENT(1, 0, 3, 2, 1, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* takaMotionSequences[11] = {
    taka_0_00, taka_0_01, taka_0_02, taka_0_03, taka_0_04, taka_0_05, taka_0_06, taka_0_07,
    taka_0_08, taka_0_09, taka_0_10,
};

// tanu (bank 68)
static const MotionStep tanu_00[] = {
    {CLIP(68, 0, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep tanu_01[] = {
    {CLIP(68, 1, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep tanu_02[] = {
    {CLIP(68, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep tanu_03[] = {
    {CLIP(68, 3, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep tanu_04[] = {
    {CLIP(68, 4, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep tanu_05[] = {
    {CLIP(68, 5, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep tanu_06[] = {
    {CLIP(68, 6, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep tanu_07[] = {
    {CLIP(68, 7, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep tanu_08[] = {
    {CLIP(68, 8, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep tanu_09[] = {
    {CLIP(68, 9, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep tanu_10[] = {
    {CLIP(68, 10, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* tanukiMotionSequences[11] = {
    tanu_00, tanu_01, tanu_02, tanu_03, tanu_04, tanu_05, tanu_06, tanu_07, tanu_08, tanu_09,
    tanu_10,
};

// tei_0 (bank 35)
static const MotionStep tei_0_00[] = {
    {CLIP(46, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep tei_0_01[] = {
    {CLIP(46, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep tei_0_02[] = {
    {CLIP(46, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep tei_0_03[] = {
    {CLIP(46, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep tei_0_04[] = {
    {CLIP(46, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep tei_0_05[] = {
    {CLIP(46, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep tei_0_06[] = {
    {CLIP(46, 1, Hold, 0, ScaleSpeed | Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep tei_0_07[] = {
    {CLIP(46, 4, Repeat, 1, Reverse), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep tei_0_08[] = {
    {CLIP(46, 0, Timed, 100, 0), OPTIONS(-1, 21, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* teiMotionSequences[9] = {
    tei_0_00, tei_0_01, tei_0_02, tei_0_03, tei_0_04, tei_0_05, tei_0_06, tei_0_07, tei_0_08,
};

// uma (bank 60)
static const MotionStep uma_00[] = {
    {CLIP(60, 0, Hold, 0, 0), OPTIONS(1, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_01[] = {
    {CLIP(60, 1, Hold, 0, ScaleSpeed), OPTIONS(2, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_02[] = {
    {CLIP(60, 2, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_03[] = {
    {CLIP(60, 3, Hold, 0, 0), OPTIONS(3, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_04[] = {
    {CLIP(60, 4, Hold, 0, ScaleSpeed), OPTIONS(4, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_05[] = {
    {CLIP(60, 5, Once, 0, 0), OPTIONS(5, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_06[] = {
    {CLIP(60, 6, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_07[] = {
    {CLIP(60, 7, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_08[] = {
    {CLIP(60, 8, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_09[] = {
    {CLIP(60, 9, Once, 0, 0), OPTIONS(-1, -1, 0, -1), 0},
    END_MOTION,
};
static const MotionStep uma_10[] = {
    {CLIP(60, 10, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_11[] = {
    {CLIP(60, 11, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_12[] = {
    {CLIP(60, 12, Once, 0, 0), OPTIONS(6, -1, 1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_13[] = {
    {CLIP(60, 13, Once, 0, 0), OPTIONS(-1, -1, 2, -1), 0},
    END_MOTION,
};
static const MotionStep uma_14[] = {
    {CLIP(60, 14, Once, 0, 0), OPTIONS(-1, -1, 3, -1), 0},
    END_MOTION,
};
static const MotionStep uma_15[] = {
    {CLIP(60, 15, Once, 0, 0), OPTIONS(7, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_16[] = {
    {CLIP(60, 16, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_17[] = {
    {CLIP(60, 17, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_18[] = {
    {CLIP(60, 18, Once, 0, 0), OPTIONS(8, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_19[] = {
    {CLIP(60, 19, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_20[] = {
    {CLIP(60, 20, Hold, 0, 0), OPTIONS(9, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_21[] = {
    {CLIP(60, 21, Hold, 0, 0), OPTIONS(10, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_22[] = {
    {CLIP(60, 22, Once, 0, 0), OPTIONS(-1, -1, 4, -1), 0},
    END_MOTION,
};
static const MotionStep uma_23[] = {
    {CLIP(60, 23, Hold, 0, 0), OPTIONS(11, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_24[] = {
    {CLIP(60, 24, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_25[] = {
    {CLIP(60, 25, Once, 0, 0), OPTIONS(12, -1, 5, -1), 0},
    END_MOTION,
};
static const MotionStep uma_26[] = {
    {CLIP(60, 26, Hold, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_27[] = {
    {CLIP(60, 27, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_28[] = {
    {CLIP(60, 28, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_29[] = {
    {CLIP(60, 29, Once, 0, 0), OPTIONS(13, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_30[] = {
    {CLIP(60, 30, Once, 0, 0), OPTIONS(14, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_31[] = {
    {CLIP(60, 31, Once, 0, 0), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_32[] = {
    {CLIP(60, 32, Once, 0, 0), OPTIONS(15, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_33[] = {
    {CLIP(60, 33, Once, 0, 0), OPTIONS(16, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_34[] = {
    {CLIP(60, 34, Hold, 0, 0), OPTIONS(17, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_35[] = {
    {CLIP(60, 35, Hold, 0, 0), OPTIONS(18, -1, -1, -1), 0},
    END_MOTION,
};
static const MotionStep uma_36[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_37[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_38[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_39[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_40[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
static const MotionStep uma_41[] = {
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    {CLIP(0, 0, Once, 0, ScaleSpeed), DefaultOptions, 0},
    END_MOTION,
};
const MotionStep* horseMotionSequences[42] = {
    uma_00, uma_01, uma_02, uma_03, uma_04, uma_05, uma_06, uma_07, uma_08, uma_09, uma_10, uma_11,
    uma_12, uma_13, uma_14, uma_15, uma_16, uma_17, uma_18, uma_19, uma_20, uma_21, uma_22, uma_23,
    uma_24, uma_25, uma_26, uma_27, uma_28, uma_29, uma_30, uma_31, uma_32, uma_33, uma_34, uma_35,
    uma_36, uma_37, uma_38, uma_39, uma_40, uma_41,
};

// mumu_1 (bank 43)
static const MotionStep mumu_1_00[] = {
    {CLIP(43, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* mumuMotionSequences1[1] = {
    mumu_1_00,
};

// nami_1 (bank 38)
static const MotionStep nami_1_00[] = {
    {CLIP(38, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* namiMotionSequences1[1] = {
    nami_1_00,
};

// sepi_1 (bank 49)
static const MotionStep sepi_1_00[] = {
    {CLIP(49, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 3, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* sepiMotionSequences1[1] = {
    sepi_1_00,
};

// roma_1 (bank 9)
static const MotionStep roma_1_00[] = {
    {CLIP(9, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 5, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_1_01[] = {
    {CLIP(9, 1, Hold, 0, 0), DefaultOptions, RESIDENT(0, 7, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep roma_1_02[] = {
    {CLIP(9, 1, Repeat, 2, 0), DefaultOptions, RESIDENT(0, 7, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
const MotionStep* romaMotionSequences1[3] = {
    roma_1_00, roma_1_01, roma_1_02,
};

// rumi_2 (bank 12)
static const MotionStep rumi_2_00[] = {
    {CLIP(12, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_2_01[] = {
    {CLIP(12, 1, Repeat, 1, Reverse), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 5, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep rumi_2_02[] = {
    {CLIP(12, 1, Hold, 0, 0), DefaultOptions, RESIDENT(2, 5, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
const MotionStep* rumiMotionSequences2[3] = {
    rumi_2_00, rumi_2_01, rumi_2_02,
};

// gusu_1 (bank 28)
static const MotionStep gusu_1_00[] = {
    {CLIP(28, 0, Hold, 0, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_1_01[] = {
    {CLIP(28, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_1_02[] = {
    {CLIP(28, 1, Hold, 0, ScaleSpeed), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_1_03[] = {
    {CLIP(28, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_1_04[] = {
    {CLIP(28, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_1_05[] = {
    {CLIP(28, 4, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_1_06[] = {
    {CLIP(28, 4, Timed, 50, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    {CLIP(28, 4, Timed, 70, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 1, 1, 1, 0, 0, 0)},
    {CLIP(28, 0, Timed, 50, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* gusuMotionSequences1[7] = {
    gusu_1_00, gusu_1_01, gusu_1_02, gusu_1_03, gusu_1_04, gusu_1_05, gusu_1_06,
};

// gusu_2 (bank 29)
static const MotionStep gusu_2_00[] = {
    {CLIP(29, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 6, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_2_01[] = {
    {CLIP(29, 1, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 6, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_2_02[] = {
    {CLIP(29, 2, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(2, 6, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gusu_2_03[] = {
    {CLIP(29, 2, Repeat, 1, Reverse), OPTIONS(-1, 15, -1, -1), RESIDENT(2, 6, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
const MotionStep* gusuMotionSequences2[4] = {
    gusu_2_00, gusu_2_01, gusu_2_02, gusu_2_03,
};

// moi_1 (bank 34)
static const MotionStep moi_1_00[] = {
    {CLIP(34, 0, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_1_01[] = {
    {CLIP(34, 1, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_1_02[] = {
    {CLIP(34, 2, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_1_03[] = {
    {CLIP(34, 2, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_1_04[] = {
    {CLIP(34, 3, Once, 0, 0), DefaultOptions, RESIDENT(1, 0, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_1_05[] = {
    {CLIP(34, 4, Hold, 0, 0), OPTIONS(-1, 12, -1, -1), RESIDENT(1, 0, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep moi_1_06[] = {
    {CLIP(34, 3, Timed, 60, 0), DefaultOptions, RESIDENT(1, 0, 2, 2, 2, CanMove, 0, 0)},
    {CLIP(34, 3, Timed, 90, 0), DefaultOptions, RESIDENT(1, 0, 2, 2, 2, CanMove, 0, 0)},
    {CLIP(34, 0, Timed, 100, 0), OPTIONS(-1, 15, -1, -1), RESIDENT(1, 0, 2, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
const MotionStep* moiMotionSequences1[7] = {
    moi_1_00, moi_1_01, moi_1_02, moi_1_03, moi_1_04, moi_1_05, moi_1_06,
};

// gafa_1 (bank 41)
static const MotionStep gafa_1_00[] = {
    {CLIP(41, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_1_01[] = {
    {CLIP(41, 1, Hold, 0, 0), DefaultOptions, RESIDENT(2, 5, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_1_02[] = {
    {CLIP(41, 2, Hold, 0, 0), DefaultOptions, RESIDENT(2, 7, 3, 3, 3, CanMove, 0, 0)},
    END_MOTION,
};
static const MotionStep gafa_1_03[] = {
    {CLIP(41, 3, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 3, 2, 2, CanMove, 0, 0)},
    END_MOTION,
};
const MotionStep* gafaMotionSequences1[4] = {
    gafa_1_00, gafa_1_01, gafa_1_02, gafa_1_03,
};

// pado_1 (bank 51)
static const MotionStep pado_1_00[] = {
    {CLIP(51, 0, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_1_01[] = {
    {CLIP(51, 2, Hold, 0, 0), OPTIONS(1, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_1_02[] = {
    {CLIP(51, 1, Hold, 0, ScaleSpeed), DefaultOptions, RESIDENT(2, 0, 1, 1, 1, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_1_03[] = {
    {CLIP(51, 3, Once, 0, 0), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_1_04[] = {
    {CLIP(51, 3, Once, 0, Reverse), OPTIONS(2, -1, -1, -1), RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_1_05[] = {
    {CLIP(51, 4, Hold, 0, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
static const MotionStep pado_1_06[] = {
    {CLIP(51, 0, Timed, 100, 0), DefaultOptions, RESIDENT(1, 0, 0, 0, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* padoMotionSequences1[7] = {
    pado_1_00, pado_1_01, pado_1_02, pado_1_03, pado_1_04, pado_1_05, pado_1_06,
};

// son_3 (bank 4)
static const MotionStep son_3_00[] = {
    {CLIP(4, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* childMotionSequences3[1] = {
    son_3_00,
};

// son_4 (bank 5)
static const MotionStep son_4_00[] = {
    {CLIP(5, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* childMotionSequences4[1] = {
    son_4_00,
};

// son_5 (bank 6)
static const MotionStep son_5_00[] = {
    {CLIP(6, 0, Hold, 0, 0), DefaultOptions, RESIDENT(0, 0, 3, 3, 0, 0, 0, 0)},
    END_MOTION,
};
const MotionStep* childMotionSequences5[1] = {
    son_5_00,
};

#undef CLIP
#undef OPTIONS
#undef RESIDENT
#undef END_MOTION

}
