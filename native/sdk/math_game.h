#pragma once

// Forced into game translation units only. Link MSL calls to their own
// symbols without renaming unrelated identifiers such as LeafEffect::floor.
#ifdef __cplusplus
extern "C" {
#endif

double sin(double) __asm__("AwlGameSin");
double cos(double) __asm__("AwlGameCos");
double tan(double) __asm__("AwlGameTan");
double acos(double) __asm__("AwlGameAcos");
double asin(double) __asm__("AwlGameAsin");
double atan2(double, double) __asm__("AwlGameAtan2");
double pow(double, double) __asm__("AwlGamePow");
double floor(double) __asm__("AwlGameFloor");
double sqrt(double) __asm__("AwlGameSqrt");
float sqrtf(float) __asm__("AwlGameSqrtf");

#ifdef __cplusplus
}
#endif
