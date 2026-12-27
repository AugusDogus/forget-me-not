#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.
extern "C" {
void DetachConsoleDrawTask(void*);
}

struct Class_2_344 {
    virtual ~Class_2_344() {}
};

struct Class_2_1D04 : Class_2_344 {
    virtual ~Class_2_1D04() {}
};

struct Class_2_1D14 : Class_2_1D04 {
    virtual ~Class_2_1D14();
};

Class_2_1D14::~Class_2_1D14() {}

struct Class_2_1C6C {
    virtual ~Class_2_1C6C();
};

Class_2_1C6C::~Class_2_1C6C() {}

struct Class_2_628 {
    u8 data[0x10];
    virtual ~Class_2_628() { DetachConsoleDrawTask(this); }
};

struct Class_2_634 : Class_2_628 {
    virtual ~Class_2_634() {}
};

struct Class_2_1D24 : Class_2_634 {
    virtual ~Class_2_1D24();
};

Class_2_1D24::~Class_2_1D24() {}

struct Class_2_1D38 : Class_2_634 {
    virtual ~Class_2_1D38();
};

Class_2_1D38::~Class_2_1D38() {}
