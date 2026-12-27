#include "dolphin/types.h"

// Classes are identified by their virtual tables.
struct Agc;
struct StateEvent;
template <int Slot> struct ReservedSlot;

extern "C" {
void DetachMinigameUpdateNode(void*);
void DetachMinigameDrawNode(void*);
void DetachMinigameScheduledNode(void*);
void DetachBoardPairNode(void*);
void DetachBoardMoveNode(void*);
void DetachBoardBorderLink(void*);
void DetachBoardEdgeLink(void*);
void ClearBoardPairList(void*);
void ClearBoardMoveList(void*);
void ClearBoardBorderList(void*);
void ClearBoardEdgeList(void*);
}

struct Class_1_2B4 {
    u8 data[0x10];
    virtual ~Class_1_2B4() { DetachMinigameUpdateNode(this); }
};

struct Class_1_2A0 : Class_1_2B4 {
    virtual ~Class_1_2A0();
    virtual void Unlink();
    virtual s32 LateUpdate(u32 events);
};

Class_1_2A0::~Class_1_2A0() {}

struct Class_1_2D4 {
    u8 data[0x10];
    virtual ~Class_1_2D4() { DetachMinigameDrawNode(this); }
};

struct Class_1_2C0 : Class_1_2D4 {
    virtual ~Class_1_2C0();
    virtual void Unlink();
    virtual s32 Draw(u32 events);
};

Class_1_2C0::~Class_1_2C0() {}

struct Class_1_2FC {
    u8 data[0x10];
    virtual ~Class_1_2FC() { DetachMinigameScheduledNode(this); }
};

struct Class_1_2E0 : Class_1_2FC {
    virtual ~Class_1_2E0();
    virtual void Unlink();
    virtual s32 BeginUpdate(u32 events) = 0;
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
};

Class_1_2E0::~Class_1_2E0() {}

struct Class_1_294 {
    virtual ~Class_1_294();
};

Class_1_294::~Class_1_294() {}

struct Class_802CA0E4 {
    virtual ~Class_802CA0E4() {}
    virtual void Draw(Agc* atlas);
};

struct Class_1_328 : Class_802CA0E4 {
    virtual ~Class_1_328();
};

Class_1_328::~Class_1_328() {}

struct Class_1_308 {
    virtual ~Class_1_308();
    virtual void Reserved(ReservedSlot<0xC>*) = 0;
    virtual void Reserved(ReservedSlot<0x10>*) = 0;
    virtual void Reserved(ReservedSlot<0x14>*) = 0;
    virtual void Reserved(ReservedSlot<0x18>*) = 0;
    virtual void fn_1_2384();
};

Class_1_308::~Class_1_308() {}

struct Class_1_668 {
    u8 data[0x14];
    virtual ~Class_1_668();
    virtual s32 Update(StateEvent* event);
    virtual void fn_1_401C();
    virtual void fn_1_4020();
};

Class_1_668::~Class_1_668() {}

struct Class_1_98C {
    u8 data[0x10];
    virtual ~Class_1_98C() { DetachBoardPairNode(this); }
};

struct Class_1_998 {
    Class_1_98C head, tail;
    virtual ~Class_1_998();
};

Class_1_998::~Class_1_998() { ClearBoardPairList(this); }

struct Class_1_9B0 {
    u8 data[0x10];
    virtual ~Class_1_9B0() { DetachBoardMoveNode(this); }
};

struct Class_1_9BC {
    Class_1_9B0 head, tail;
    virtual ~Class_1_9BC();
};

Class_1_9BC::~Class_1_9BC() { ClearBoardMoveList(this); }

struct Class_1_A2C {
    u8 data[0x10];
    virtual ~Class_1_A2C() { DetachBoardBorderLink(this); }
};

struct Class_1_A38 {
    Class_1_A2C head, tail;
    virtual ~Class_1_A38() { ClearBoardBorderList(this); }
};

struct Class_1_A50 {
    u8 data[0x10];
    virtual ~Class_1_A50() { DetachBoardEdgeLink(this); }
};

struct Class_1_A5C {
    Class_1_A50 head, tail;
    virtual ~Class_1_A5C() { ClearBoardEdgeList(this); }
};

struct Class_1_A44 : Class_1_A38 {
    virtual ~Class_1_A44();
};

Class_1_A44::~Class_1_A44() {}

struct Class_1_A20 : Class_1_A2C {
    virtual ~Class_1_A20();
};

Class_1_A20::~Class_1_A20() {}

struct Class_1_A14 : Class_1_A50 {
    virtual ~Class_1_A14();
};

Class_1_A14::~Class_1_A14() {}

struct Class_1_A68 : Class_1_A5C {
    virtual ~Class_1_A68();
};

Class_1_A68::~Class_1_A68() {}
