#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.

struct Class_802971D4 {
    u8 data[0x4];
    virtual ~Class_802971D4() {}
};

struct Class_80297E90 : Class_802971D4 {
    virtual ~Class_80297E90() {}
};

struct Class_802B822C : Class_80297E90 {
    virtual ~Class_802B822C();
};

Class_802B822C::~Class_802B822C() {}
