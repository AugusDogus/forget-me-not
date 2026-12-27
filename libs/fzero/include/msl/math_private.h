#ifndef MSL_MATH_PRIVATE_H
#define MSL_MATH_PRIVATE_H

#include "msl/double_words.h"
#include "msl/float_limits.h"

#define __HI(x) DOUBLE_HI(int, x)
#define __LO(x) DOUBLE_LO(int, x)
#define NAN MSL_FLOAT_NAN
#define INFINITY MSL_FLOAT_HUGE
#define fabs(x) __fabs(x)

static inline double sqrt(double x) {
    if (x > 0.0) {
        double guess = __frsqrte(x);
        guess = .5 * guess * (3.0 - guess * guess * x);
        guess = .5 * guess * (3.0 - guess * guess * x);
        guess = .5 * guess * (3.0 - guess * guess * x);
        guess = .5 * guess * (3.0 - guess * guess * x);
        return x * guess;
    } else if (x == 0) {
        return 0;
    } else if (x) {
        return NAN;
    }
    return INFINITY;
}

#endif
