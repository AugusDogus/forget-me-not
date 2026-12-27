#include "math_runtime.h"
#include "math_estimates.h"
#include "dolphin/types.h"

#include <bit>
#include <limits>
#include <math.h>

// The game also reads the MSL constants directly in its inlined sqrt paths.
const float floatNaN[] = {std::bit_cast<float>(0x7fffffffu)};
const float floatInfinity[] = {std::numeric_limits<float>::infinity()};

// The MSL objects selected by config/GYWEE9/libraries have file-local
// coefficients with overlapping names. Keep them private, including MSL's
// errno, so SDL and the rest of the native application retain the host libm.
namespace {
namespace msl {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wsign-compare"
#pragma clang diagnostic ignored "-Wunused-but-set-variable"
// e_asin.c returns on the tiny-argument branch (1e300 + x > 1).
#pragma clang diagnostic ignored "-Wsometimes-uninitialized"
#endif
#undef NAN
#undef INFINITY
#undef errno
#define __fabs __builtin_fabs
#include "math/fdlibm.h"
#include "msl/errno.h"

float __float_nan[] = {floatNaN[0]};
float __float_huge[] = {floatInfinity[0]};
int errno;

namespace rounding {
#include "../../libs/pikmin2/src/Dolphin/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_floor.c"
}
using rounding::floor;
namespace reduction {
#include "../../libs/pikmin2/src/Dolphin/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_rem_pio2.c"
}
using reduction::__kernel_rem_pio2;
namespace angles {
#include "../../libs/pikmin2/src/Dolphin/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_rem_pio2.c"
}
using angles::__ieee754_rem_pio2;
namespace sine {
#include "../../libs/pikmin2/src/Dolphin/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_sin.c"
}
namespace cosine {
#include "../../libs/pikmin2/src/Dolphin/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_cos.c"
}
namespace tangent {
#include "../../libs/pikmin2/src/Dolphin/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_tan.c"
}
using sine::__kernel_sin;
using cosine::__kernel_cos;
using tangent::__kernel_tan;
#include "../../libs/pikmin2/src/Dolphin/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_sin.c"
#include "../../libs/pikmin2/src/Dolphin/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_cos.c"
#include "../../libs/pikmin2/src/Dolphin/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_tan.c"
namespace arc {
#include "../../libs/bfbb/src/s_atan.c"
#include "../../libs/pikmin2/src/Dolphin/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_atan2.c"
}
namespace arcsine {
#include "../../libs/bfbb/src/e_asin.c"
}
namespace arccosine {
#include "../../libs/fzero/src/e_acos.c"
}
namespace power {
double ldexp(double x, int n) { return std::ldexp(x, n); }
#include "../../libs/fzero/src/e_pow.c"
}
#ifdef __clang__
#pragma clang diagnostic pop
#endif
} // namespace msl
} // namespace

double AwlGameSin(double x) { return msl::sin(x); }
double AwlGameCos(double x) { return msl::cos(x); }
double AwlGameTan(double x) { return msl::tan(x); }
double AwlGameAsin(double x) { return msl::arcsine::__ieee754_asin(x); }
double AwlGameAcos(double x) { return msl::arccosine::__ieee754_acos(x); }
double AwlGameAtan2(double y, double x) { return msl::arc::__ieee754_atan2(y, x); }
double AwlGamePow(double x, double y) { return msl::power::__ieee754_pow(x, y); }
double AwlGameFloor(double x) { return msl::floor(x); }
double AwlGameSqrt(double x) { return msl::sqrt(x); }

float AwlGameSqrtf(float x) {
    if (!(x > 0.0f)) return x;
    double guess = __frsqrte(x);
    for (int i = 0; i < 3; ++i) guess = 0.5 * guess * (3.0 - (guess * guess) * x);
    return static_cast<float>(x * guess);
}

double __frsqrte(double x) {
    return awl::gekko::inverseRootEstimate(x);
}
