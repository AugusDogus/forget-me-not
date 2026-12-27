#include "dolphin/types.h"

// Classes are identified by their virtual tables.
extern "C" {
void DetachConsoleUpdateTask(void*);
void DetachConsoleDrawTask(void*);
void DetachConsoleScheduledTask(void*);
}

struct Class_2_D14 {
    u8 data[0x10];
    virtual ~Class_2_D14() { DetachConsoleUpdateTask(this); }
};

struct Class_2_D00 : Class_2_D14 {
    virtual ~Class_2_D00();
    virtual void Unlink();
    virtual s32 LateUpdate(u32);
};

Class_2_D00::~Class_2_D00() {}

struct Class_2_D3C {
    u8 data[0x10];
    virtual ~Class_2_D3C() { DetachConsoleScheduledTask(this); }
};

struct Class_2_D20 : Class_2_D3C {
    virtual ~Class_2_D20();
    virtual void Unlink();
    virtual s32 BeginUpdate(u32) = 0;
    virtual s32 EndUpdate(u32);
    virtual s32 Tick(u32);
};

Class_2_D20::~Class_2_D20() {}

struct Class_2_628 {
    u8 data[0x10];
    virtual ~Class_2_628() { DetachConsoleDrawTask(this); }
};

struct Class_2_634 : Class_2_628 {
    virtual ~Class_2_634() {}
    virtual void Unlink();
    virtual s32 Draw(u32);
};

struct Class_2_C90 : Class_2_634 {
    virtual ~Class_2_C90();
    virtual s32 Draw(u32);
};

Class_2_C90::~Class_2_C90() {}

struct Class_2_CF4 {
    virtual ~Class_2_CF4();
};

Class_2_CF4::~Class_2_CF4() {}

struct Class_2_1BC8 : Class_2_634 {
    virtual ~Class_2_1BC8();
    virtual s32 Draw(u32);
};

Class_2_1BC8::~Class_2_1BC8() {}

struct Class_2_1BA8 {
    virtual ~Class_2_1BA8();
    virtual void Begin() = 0;
    virtual bool Next(const u8** text) = 0;
    virtual bool HasBreak(const u8* text) = 0;
    virtual bool AtEnd(const u8* text) = 0;
    virtual void NewLine();
};

Class_2_1BA8::~Class_2_1BA8() {}
