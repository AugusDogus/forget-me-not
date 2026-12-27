// Forced include for the recovered game translation units only.
#pragma once

// Section placement is handled by the host linker. Module startup still
// walks the constructor list in the game's order.
#undef __declspec
#define __declspec(section)
#define __fabs __builtin_fabs

#ifdef __cplusplus
extern "C"
#endif
double __frsqrte(double);
#define __assert AwlGameAssert
