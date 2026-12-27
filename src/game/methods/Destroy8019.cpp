#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.
extern "C" {
void DetachScreenRequest(void*);
void ClearScreenRequestLinks(void*);
}

struct Class_802CB308 {
    u8 data[0x10];
    virtual ~Class_802CB308() { DetachScreenRequest(this); }
};

struct Class_802CB2EC {
    Class_802CB308 head, tail;
    virtual ~Class_802CB2EC();
};

Class_802CB2EC::~Class_802CB2EC() { ClearScreenRequestLinks(this); }
