#ifndef GAME_VIRTUAL_H
#define GAME_VIRTUAL_H

#include "dolphin/types.h"

// Unidentified interfaces. Offsets use the CodeWarrior 32-bit ABI. A class
// gets its first virtual pointer after the data that precedes it.
template <int Offset> struct VirtualPrefix {
    u8 data[Offset];
};
template <> struct VirtualPrefix<0> {};

template <int Offset> struct Polymorphic : VirtualPrefix<Offset> {
    virtual ~Polymorphic();
};

template <int Slot> struct ReservedSlot;
template <int Offset, int Slot> struct VirtualSlots : VirtualSlots<Offset, Slot - 4> {
    using VirtualSlots<Offset, Slot - 4>::Reserved;
    virtual void Reserved(ReservedSlot<Slot>*) = 0;
};

template <int Offset> struct VirtualSlots<Offset, 8> : VirtualPrefix<Offset> {};

template <int Offset> struct VirtualSlots<Offset, 12> : VirtualSlots<Offset, 8> {
    virtual void Reserved(ReservedSlot<12>*) = 0;
};

template <int Offset, int Slot, class Result>
struct Method0 : VirtualSlots<Offset, Slot> {
    virtual Result Invoke() = 0;
};

template <int Offset, int Slot, class Result, class A>
struct Method1 : VirtualSlots<Offset, Slot> {
    virtual Result Invoke(A) = 0;
};

template <int Offset, int Slot, class Result, class A, class B>
struct Method2 : VirtualSlots<Offset, Slot> {
    virtual Result Invoke(A, B) = 0;
};

template <int Offset, int Slot, class Result, class A, class B, class C>
struct Method3 : VirtualSlots<Offset, Slot> {
    virtual Result Invoke(A, B, C) = 0;
};

#endif
