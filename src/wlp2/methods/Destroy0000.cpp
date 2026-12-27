#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.
extern "C" {
void DetachRoomModuleEntry(void*);
void DetachRoomActorAreaLink(void*);
void DetachRoomActorTypeLink(void*);
void DetachRoomActorIdLink(void*);
void DetachRoomUpdateTask(void*);
void DetachRoomDrawTask(void*);
void DetachRoomScheduledTask(void*);
void ClearRoomEntryLinks(void*);
void DestroyPackedValue(void*, int);
}

struct Class_3_A2C {
    u8 data[0x14];
    virtual ~Class_3_A2C();
};

Class_3_A2C::~Class_3_A2C() {}

struct Class_3_92C {
    virtual ~Class_3_92C() {}
};

struct Class_3_93C : Class_3_92C {
    virtual ~Class_3_93C();
};

Class_3_93C::~Class_3_93C() {}

struct Class_3_7E8 {
    u8 data[0x10];
    virtual ~Class_3_7E8() { DetachRoomModuleEntry(this); }
};

struct Class_3_838 {
    u8 data[0x10];
    virtual ~Class_3_838();
};

Class_3_838::~Class_3_838() { DetachRoomActorIdLink(this); }

struct Class_3_864 {
    u8 data[0x10];
    virtual ~Class_3_864();
};

Class_3_864::~Class_3_864() { DetachRoomActorTypeLink(this); }

struct Class_3_890 {
    u8 data[0x10];
    virtual ~Class_3_890();
};

Class_3_890::~Class_3_890() { DetachRoomActorAreaLink(this); }

struct Class_3_950 {
    u8 data[0x10];
    virtual ~Class_3_950() { DetachRoomScheduledTask(this); }
};

struct Class_3_978 {
    u8 data[0x10];
    virtual ~Class_3_978() { DetachRoomDrawTask(this); }
};

struct Class_3_998 {
    u8 data[0x10];
    virtual ~Class_3_998() { DetachRoomUpdateTask(this); }
};

struct Class_3_95C : Class_3_950 {
    virtual ~Class_3_95C();
};

Class_3_95C::~Class_3_95C() {}

struct Class_3_984 : Class_3_978 {
    virtual ~Class_3_984();
};

Class_3_984::~Class_3_984() {}

struct Class_3_9A4 : Class_3_998 {
    virtual ~Class_3_9A4();
};

Class_3_9A4::~Class_3_9A4() {}

struct Class_3_9B8 {
    virtual ~Class_3_9B8();
};

Class_3_9B8::~Class_3_9B8() {}

struct Class_3_3508 {
    virtual ~Class_3_3508();
};

Class_3_3508::~Class_3_3508() { DestroyPackedValue(this, 0); }

struct Class_3_34FC {
    Class_3_7E8 head, tail;
    virtual ~Class_3_34FC() { ClearRoomEntryLinks(this); }
};

struct Class_3_34F0 : Class_3_34FC {
    virtual ~Class_3_34F0();
};

Class_3_34F0::~Class_3_34F0() {}

struct Class_3_3490 {
    virtual ~Class_3_3490();
};

Class_3_3490::~Class_3_3490() {}
