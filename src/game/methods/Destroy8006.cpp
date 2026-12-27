#include "dolphin/types.h"
#include "game/ResidentAction.h"

// Classes are identified by their virtual tables.
extern "C" {
void DestroyPackedArray(void*, int);
}

struct Class_802A9064 {
    virtual ~Class_802A9064();
};

Class_802A9064::~Class_802A9064() {}

struct Class_802A9A8C : ResidentAction {
    virtual ~Class_802A9A8C();
    bool Handle(u32 flags);
    bool Advance(bool option);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A9A8C::~Class_802A9A8C() {}

struct Class_802A9A54 : ResidentAction {
    virtual ~Class_802A9A54();
    bool Handle(u32 flags);
    bool Test();
    void Query(void* result);
};

Class_802A9A54::~Class_802A9A54() {}

struct Class_802A9A1C : ResidentAction {
    virtual ~Class_802A9A1C();
    bool Handle(u32 flags);
    bool Test();
    bool Ready();
    void Query(void* result);
};

Class_802A9A1C::~Class_802A9A1C() {}

struct Class_802A99E4 : ResidentAction {
    virtual ~Class_802A99E4();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    void Query(void* result);
};

Class_802A99E4::~Class_802A99E4() {}

struct Class_802A99AC : ResidentAction {
    virtual ~Class_802A99AC();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    void Query(void* result);
};

Class_802A99AC::~Class_802A99AC() {}

struct Class_802A9974 : ResidentAction {
    virtual ~Class_802A9974();
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    void Query(void* result);
};

Class_802A9974::~Class_802A9974() {}

struct Class_802A9788 : ResidentAction {
    virtual ~Class_802A9788();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Advance(bool option);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A9788::~Class_802A9788() {}

struct Class_80297B38 {
    virtual ~Class_80297B38() { DestroyPackedArray(this, 0); }
};

struct Class_80297B2C : Class_80297B38 {
    virtual ~Class_80297B2C() {}
};

struct Class_802A9730 : Class_80297B2C {
    virtual ~Class_802A9730();
};

Class_802A9730::~Class_802A9730() {}

struct Class_802A973C : Class_80297B2C {
    virtual ~Class_802A973C();
};

Class_802A973C::~Class_802A973C() {}

struct Class_802A9528 : ResidentAction {
    virtual ~Class_802A9528();
    bool Change(u32 flags);
    void Query(void* result);
};

Class_802A9528::~Class_802A9528() {}

struct Class_802A94F0 : ResidentAction {
    virtual ~Class_802A94F0();
    bool Change(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A94F0::~Class_802A94F0() {}

struct Class_802A9448 : ResidentAction {
    virtual ~Class_802A9448();
    bool Change(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A9448::~Class_802A9448() {}

struct Class_802A93D8 : ResidentAction {
    virtual ~Class_802A93D8();
    bool Change(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A93D8::~Class_802A93D8() {}

struct Class_802A9368 : ResidentAction {
    virtual ~Class_802A9368();
    bool Change(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A9368::~Class_802A9368() {}

struct Class_802A9330 : ResidentAction {
    virtual ~Class_802A9330();
    bool Handle(u32 flags);
    bool Interrupt(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A9330::~Class_802A9330() {}
