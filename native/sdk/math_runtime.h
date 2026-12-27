#pragma once

#ifdef __cplusplus
extern "C" {
#endif

extern const float floatNaN[];
extern const float floatInfinity[];
double __frsqrte(double x);
double AwlGameSin(double x);
double AwlGameCos(double x);
double AwlGameTan(double x);
double AwlGameAsin(double x);
double AwlGameAcos(double x);
double AwlGameAtan2(double y, double x);
double AwlGamePow(double x, double y);
double AwlGameFloor(double x);
double AwlGameSqrt(double x);
float AwlGameSqrtf(float x);

#ifdef __cplusplus
}
#endif
