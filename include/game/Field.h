#ifndef GAME_FIELD_H
#define GAME_FIELD_H

#include "dolphin/types.h"

// Members whose enclosing class has not been recovered yet. Offsets are in
// bytes, so fields remain identifiable when a class layout becomes available.
template <class T> inline T& Field(void* object, s32 offset) {
    return *reinterpret_cast<T*>(static_cast<u8*>(object) + offset);
}

template <class T> inline const T& Field(const void* object, s32 offset) {
    return *reinterpret_cast<const T*>(static_cast<const u8*>(object) + offset);
}

#endif
