#include "game/Task.h"

PriorityBit PriorityMask::operator[](u32 index) {
    return PriorityBit(PackedArray::operator[](index));
}
