#include "dolphin/types.h"

enum RumbleOp { End, MotorOn, MotorOff, Brake, Loop, Repeat };

struct RumbleCommand {
    u16 op : 3;
    u16 frames : 13;
};

extern const RumbleCommand longPulse[] = {
    {Loop, 5}, {MotorOn, 2}, {MotorOff, 1}, {Repeat, 0}, {End, 0},
};

extern const RumbleCommand shortPulse[] = {
    {Loop, 2}, {MotorOn, 2}, {MotorOff, 1}, {Repeat, 0}, {End, 0},
};

extern const RumbleCommand quickPulse[] = {
    {Loop, 4}, {MotorOn, 1}, {MotorOff, 1}, {Repeat, 0}, {End, 0},
};

extern const RumbleCommand biteRumble[] = {{MotorOn, 15}, {End, 0}};
