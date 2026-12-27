#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.
extern "C" {
void DetachRoomEntry(void*);
void ClearRoomEntryList(void*);
}

struct Class_1_4D94 {
    u8 data[0x10];
    virtual ~Class_1_4D94() { DetachRoomEntry(this); }
};

struct Class_1_4DA0 {
    Class_1_4D94 head, tail;
    virtual ~Class_1_4DA0() { ClearRoomEntryList(this); }
};

struct Class_1_4D88 : Class_1_4DA0 {
    virtual ~Class_1_4D88();
};

Class_1_4D88::~Class_1_4D88() {}

struct Class_1_4D28 {
    virtual ~Class_1_4D28();
};

Class_1_4D28::~Class_1_4D28() {}
