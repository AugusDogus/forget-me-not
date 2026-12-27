#include "dolphin/types.h"

// Classes are identified by their virtual tables.
extern "C" {
void DetachBoardPairNode(void*);
void DetachBoardMoveNode(void*);
void ClearBoardPairList(void*);
void ClearBoardMoveList(void*);
void DetachMiniActorAreaLink(void*);
void DetachMiniActorTypeLink(void*);
void DetachMiniActorIdLink(void*);
void DestroyPackedValue(void*, int);
}

struct Class_1_98C {
    u8 data[0x10];
    virtual ~Class_1_98C() { DetachBoardPairNode(this); }
};

struct Class_1_980 : Class_1_98C {
    virtual ~Class_1_980();
};

Class_1_980::~Class_1_980() {}

struct Class_1_9B0 {
    u8 data[0x10];
    virtual ~Class_1_9B0() { DetachBoardMoveNode(this); }
};

struct Class_1_974 : Class_1_9B0 {
    virtual ~Class_1_974();
};

Class_1_974::~Class_1_974() {}

struct Class_1_998 {
    Class_1_98C head, tail;
    virtual ~Class_1_998() { ClearBoardPairList(this); }
};

struct Class_1_9A4 : Class_1_998 {
    virtual ~Class_1_9A4();
};

Class_1_9A4::~Class_1_9A4() {}

struct Class_1_9BC {
    Class_1_9B0 head, tail;
    virtual ~Class_1_9BC() { ClearBoardMoveList(this); }
};

struct Class_1_9C8 : Class_1_9BC {
    virtual ~Class_1_9C8();
};

Class_1_9C8::~Class_1_9C8() {}

struct Class_1_9E4 {
    virtual ~Class_1_9E4() {}
};

struct Class_1_9D4 : Class_1_9E4 {
    virtual ~Class_1_9D4();
};

Class_1_9D4::~Class_1_9D4() {}

struct Class_1_9F4 : Class_1_9E4 {
    virtual ~Class_1_9F4() {}
};

struct Class_1_A04 : Class_1_9F4 {
    virtual ~Class_1_A04();
};

Class_1_A04::~Class_1_A04() {}

struct Class_1_DC0 {
    virtual ~Class_1_DC0();
};

Class_1_DC0::~Class_1_DC0() { DestroyPackedValue(this, 0); }

struct Class_1_1188 {
    u8 data[0x10];
    virtual ~Class_1_1188();
};

Class_1_1188::~Class_1_1188() { DetachMiniActorIdLink(this); }

struct Class_1_11B4 {
    u8 data[0x10];
    virtual ~Class_1_11B4();
};

Class_1_11B4::~Class_1_11B4() { DetachMiniActorTypeLink(this); }

struct Class_1_11E0 {
    u8 data[0x10];
    virtual ~Class_1_11E0();
};

Class_1_11E0::~Class_1_11E0() { DetachMiniActorAreaLink(this); }

struct Class_1_1290 {
    virtual ~Class_1_1290() {}
    virtual s32 Handle(void*) { return 0; }
};

struct Class_1_127C : Class_1_1290 {
    virtual ~Class_1_127C();
    virtual void Describe(void*);
};

Class_1_127C::~Class_1_127C() {}
