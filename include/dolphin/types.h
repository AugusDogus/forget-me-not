#ifndef DOLPHIN_TYPES_H
#define DOLPHIN_TYPES_H

typedef signed char s8;
typedef signed short s16;
typedef signed long long s64;
typedef unsigned char u8;
typedef unsigned short u16;
// CodeWarrior uses long for these types, which affects C++ name mangling.
#if defined(AWL_HOST) || defined(__LP64__) || defined(_LP64)
typedef signed int s32;
typedef unsigned int u32;
#else
typedef signed long s32;
typedef unsigned long u32;
#endif
typedef unsigned long long u64;

// Some command operands carry either an integer or an address. CodeWarrior
// uses a 32-bit long. Host pointers can be wider than long on Windows.
#ifdef AWL_HOST
typedef __INTPTR_TYPE__ saddr;
typedef __UINTPTR_TYPE__ uaddr;
#else
typedef signed long saddr;
typedef unsigned long uaddr;
#endif

#ifdef AWL_HOST
#ifdef __cplusplus
extern "C" {
#endif
extern u32 __OSBusClock;
#ifdef __cplusplus
}
#endif
#endif

typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;
typedef volatile u64 vu64;
typedef volatile s8 vs8;
typedef volatile s16 vs16;
typedef volatile s32 vs32;
typedef volatile s64 vs64;

typedef float f32;
typedef double f64;
typedef volatile f32 vf32;
typedef volatile f64 vf64;

typedef int BOOL;
typedef char* Ptr;

#ifndef TRUE
#define TRUE 1
#endif // TRUE

#ifndef FALSE
#define FALSE 0
#endif // FALSE

#ifndef NULL
#ifdef __cplusplus
#define NULL 0
#else // __cplusplus
#define NULL ((void *)0)
#endif // __cplusplus
#endif // NULL

#endif
