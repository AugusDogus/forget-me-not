#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.
extern "C" {
void DetachTaskQueueItem(void*);
void ClearTaskQueueLinks(void*);
}

struct Class_802C9A14 {
    u8 data[0x10];
    virtual ~Class_802C9A14() { DetachTaskQueueItem(this); }
};

struct Class_802C99B8 : Class_802C9A14 {
    virtual ~Class_802C99B8();
};

Class_802C99B8::~Class_802C99B8() {}

struct Class_802C9A20 {
    Class_802C9A14 head, tail;
    virtual ~Class_802C9A20();
};

Class_802C9A20::~Class_802C9A20() { ClearTaskQueueLinks(this); }
