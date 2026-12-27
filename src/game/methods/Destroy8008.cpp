#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.
extern "C" {
void Detach_DrawTask(void*);
void DetachEventActorNode(void*);
}

struct Class_802AB6E0 {
    u8 data[0x10];
    virtual ~Class_802AB6E0();
};

Class_802AB6E0::~Class_802AB6E0() { DetachEventActorNode(this); }

struct Class_802979B8 {
    u8 data[0x10];
    virtual ~Class_802979B8() { Detach_DrawTask(this); }
};

struct Class_802979A4 : Class_802979B8 {
    virtual ~Class_802979A4() {}
};

struct Class_802AB92C : Class_802979A4 {
    virtual ~Class_802AB92C();
};

Class_802AB92C::~Class_802AB92C() {}

struct Class_802ADC6C {
    virtual ~Class_802ADC6C();
};

Class_802ADC6C::~Class_802ADC6C() {}
