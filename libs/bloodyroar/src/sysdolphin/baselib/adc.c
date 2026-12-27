#include "sysdolphin/baselib/controller.h"

extern double atan2(double y, double x);
extern double __frsqrte(double x);

static inline f32 stickLength(f32 x, f32 y)
{
    f32 length = x * x + y * y;
    if (length > 0.0f) {
        volatile f32 result;
        f64 guess = __frsqrte(length);
        guess = 0.5 * guess * (3.0 - length * (guess * guess));
        guess = 0.5 * guess * (3.0 - length * (guess * guess));
        guess = 0.5 * guess * (3.0 - length * (guess * guess));
        result = length * guess;
        return result;
    }
    return length;
}

static inline void HSD_PadADConvertCheck1(HSD_PadStatus* mp, s8 x, s8 y,
                                          u32 up, u32 down, u32 left, u32 right)
{
    PadLibData* p = &HSD_PadLibData;
    f32 length = stickLength(x, y);
    f32 angle;
    f32 halfAngle;

    if (0.0f == (f32) x) {
        if ((f32) y >= 0.0f) {
            angle = 1.5707963267948966f;
        } else {
            angle = -1.5707963267948966f;
        }
    } else {
        angle = (f32) atan2(y, x);
    }

    halfAngle = 0.5f * p->adc_angle;
    if (length < p->adc_th) {
        return;
    }
    if (angle < -2.356194490192345 + halfAngle) {
        mp->button |= left;
    }
    if (angle >= -2.356194490192345 - halfAngle && angle <= -0.7853981633974483 + halfAngle) {
        mp->button |= down;
    }
    if (angle > -0.7853981633974483 - halfAngle && angle < 0.7853981633974483 + halfAngle) {
        mp->button |= right;
    }
    if (angle >= 0.7853981633974483 - halfAngle && angle <= 2.356194490192345 + halfAngle) {
        mp->button |= up;
    }
    if (angle > 2.356194490192345 - halfAngle) {
        mp->button |= left;
    }
}

void HSD_PadADConvert(HSD_PadStatus* mp)
{
    PadLibData* p = &HSD_PadLibData;
    switch (p->adc_type) {
    case 0:
        HSD_PadADConvertCheck1(mp, mp->stickX, mp->stickY, 0x10000, 0x20000,
                               0x40000, 0x80000);
        HSD_PadADConvertCheck1(mp, mp->subStickX, mp->subStickY, 0x100000, 0x200000,
                               0x400000, 0x800000);
        break;
    }
    if (p->adc_th_lr < mp->analogL) {
        mp->button |= 0x1000000;
    }
    if (p->adc_th_lr < mp->analogR) {
        mp->button |= 0x2000000;
    }
}
