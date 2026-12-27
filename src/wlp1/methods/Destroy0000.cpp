#include "dolphin/types.h"

// Classes are identified by their virtual tables.
extern "C" {
void DetachConsoleDrawTask(void*);
}

struct Class_2_38 {
    u8 data[0x14];
    virtual ~Class_2_38();
    virtual s32 Leave();
    virtual void BeginFrame(u32);
    virtual void EndFrame(u32);
};

Class_2_38::~Class_2_38() {}

struct Class_2_344 {
    virtual ~Class_2_344() {}
};

struct Class_2_334 : Class_2_344 {
    virtual ~Class_2_334();
};

Class_2_334::~Class_2_334() {}

struct Class_2_46C {
    virtual ~Class_2_46C();
};

Class_2_46C::~Class_2_46C() {}

struct Class_2_65C {
    virtual ~Class_2_65C();
};

Class_2_65C::~Class_2_65C() {}

struct Class_2_618 : Class_2_344 {
    virtual ~Class_2_618();
};

Class_2_618::~Class_2_618() {}

struct Class_2_628 {
    u8 data[0x10];
    virtual ~Class_2_628() { DetachConsoleDrawTask(this); }
};

struct Class_2_634 : Class_2_628 {
    virtual ~Class_2_634();
    virtual void Unlink();
    virtual s32 Draw(u32);
};

Class_2_634::~Class_2_634() {}

struct Class_2_648 : Class_2_634 {
    virtual ~Class_2_648();
    virtual s32 Draw(u32);
};

Class_2_648::~Class_2_648() {}
