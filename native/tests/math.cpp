#include "sdk/libc.h"
#include "sdk/math_estimates.h"
#include "sdk/math_runtime.h"

#include <bit>
#include <iostream>
#include <stdexcept>

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

int active;
void construct(void* slot, s32 mode) {
    check(mode == 1 && !*static_cast<int*>(slot), "Unexpected array constructor call");
    *static_cast<int*>(slot) = ++active;
}

void destroy(void* slot, s32 mode) {
    check(mode == -1 && *static_cast<int*>(slot) == active--, "Wrong array destruction order");
}

void arrays() {
    int values[4]{}, copy[4]{};
    __construct_array(values, construct, destroy, sizeof(int), 4);
    check(__memcpy(copy, values, sizeof(values)) == copy && copy[0] == 1 && copy[3] == 4,
          "Array construction or MSL copy lost an element");
    __destroy_arr(values, destroy, sizeof(int), 4);
    check(active == 0, "Some array elements were not destroyed");
}
} // namespace

int main() try {
    arrays();
    check(std::bit_cast<u32>(floatNaN[0]) == 0x7fffffff && std::isinf(floatInfinity[0]),
          "Incorrect MSL constants");
    check(__frsqrte(1.0) == 0x1.ffe8p-1 && __frsqrte(2.0) == 0x1.69fap-1 &&
              __frsqrte(1234567.89) == 0x1.d7de5p-11 && __frsqrte(-0.0) == -floatInfinity[0] &&
              std::isnan(__frsqrte(-1.0)) && __frsqrte(floatInfinity[0]) == 0,
          "Incorrect Gekko reciprocal square root estimate");
    check(awl::gekko::reciprocalEstimate(-3) == -0x1.555p-2f &&
              awl::gekko::reciprocalEstimate(0x1p126f) == 0,
          "Incorrect Gekko reciprocal estimate");
    check(AwlGameSqrt(2) == 0x1.6a09e667f3bccp+0 && AwlGameSqrtf(2) == std::sqrt(2.0f) &&
              AwlGameSqrtf(-3) == -3 && std::isnan(AwlGameSqrt(-3)),
          "MSL square root rounding or nonpositive handling changed");
    check(AwlGameSin(1) == 0x1.aed548f090ceep-1 && AwlGameCos(1) == 0x1.14a280fb5068cp-1 &&
              AwlGameTan(1) == 0x1.8eb245cbee3a6p+0 && std::signbit(AwlGameSin(-0.0)) &&
              AwlGameSin(1e300) == -0x1.a2c16b010e385p-1,
          "MSL angle reduction or trigonometric rounding changed");
    check(AwlGameAcos(0.5) == 0x1.0c152382d7366p+0 && AwlGameAsin(0.5) == 0x1.0c152382d7366p-1 &&
              AwlGameAtan2(-0.0, -1.0) == -0x1.921fb54442d18p+1 && AwlGamePow(2.0, -3) == 0.125 &&
              std::isnan(AwlGamePow(-2, 0.25)) && AwlGameFloor(-2.01) == -3,
          "MSL inverse trigonometry, exponentiation or flooring changed");
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
