#pragma once

// Forced into game translation units only. Link MSL calls to their own
// symbols without renaming unrelated identifiers such as LeafEffect::floor.
#ifdef __cplusplus
extern "C" {
#endif

// An asm label suppresses the C symbol prefix that Mach-O needs.
#define AWL_QUOTE_PREFIX_IMPL(prefix) #prefix
#define AWL_QUOTE_PREFIX(prefix) AWL_QUOTE_PREFIX_IMPL(prefix)
#define AWL_MATH_SYMBOL(name) __asm__(AWL_QUOTE_PREFIX(__USER_LABEL_PREFIX__) #name)

double sin(double) AWL_MATH_SYMBOL(AwlGameSin);
double cos(double) AWL_MATH_SYMBOL(AwlGameCos);
double tan(double) AWL_MATH_SYMBOL(AwlGameTan);
double acos(double) AWL_MATH_SYMBOL(AwlGameAcos);
double asin(double) AWL_MATH_SYMBOL(AwlGameAsin);
double atan2(double, double) AWL_MATH_SYMBOL(AwlGameAtan2);
double pow(double, double) AWL_MATH_SYMBOL(AwlGamePow);
double floor(double) AWL_MATH_SYMBOL(AwlGameFloor);
double sqrt(double) AWL_MATH_SYMBOL(AwlGameSqrt);
float sqrtf(float) AWL_MATH_SYMBOL(AwlGameSqrtf);

#undef AWL_MATH_SYMBOL
#undef AWL_QUOTE_PREFIX
#undef AWL_QUOTE_PREFIX_IMPL

#ifdef __cplusplus
}
#endif
