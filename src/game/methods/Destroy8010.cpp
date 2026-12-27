#include "dolphin/types.h"
#include "game/DrawModifier.h"

// Classes are identified by their virtual tables.
extern "C" {
void DetachEventActorNode(void*);
void ClearEventActorLinks(void*);
void DestroyPackedArray(void*, int);
}

struct Class_802DFC20 : DrawModifier {
    virtual ~Class_802DFC20();
    void Apply();
    void Reset();
};

Class_802DFC20::~Class_802DFC20() {}

struct Class_802DFAD0 : DrawModifier {
    virtual ~Class_802DFAD0();
    void Apply();
    void Reset();
};

Class_802DFAD0::~Class_802DFAD0() {}

struct Class_802CA0E4 {
    virtual ~Class_802CA0E4() {}
};

struct Class_802BCC68 {
    virtual ~Class_802BCC68() {}
};

struct Class_802BD504 : Class_802CA0E4 {
    virtual ~Class_802BD504() {}
};

struct Class_802BD514 : Class_802BD504 {
    virtual ~Class_802BD514();
};

Class_802BD514::~Class_802BD514() {}

struct Class_802BD4F4 : Class_802BD504 {
    virtual ~Class_802BD4F4();
};

Class_802BD4F4::~Class_802BD4F4() {}

struct Class_80297B38 {
    virtual ~Class_80297B38() { DestroyPackedArray(this, 0); }
};

struct Class_80297B2C : Class_80297B38 {
    virtual ~Class_80297B2C() {}
};

struct Class_802BDDFC : Class_80297B2C {
    virtual ~Class_802BDDFC();
};

Class_802BDDFC::~Class_802BDDFC() {}

struct Class_802AB6E0 {
    u8 data[0x10];
    virtual ~Class_802AB6E0() { DetachEventActorNode(this); }
};

struct Class_802BDE2C {
    Class_802AB6E0 head, tail;
    virtual ~Class_802BDE2C();
};

Class_802BDE2C::~Class_802BDE2C() { ClearEventActorLinks(this); }

struct Class_802BDE90 : Class_80297B2C {
    virtual ~Class_802BDE90();
};

Class_802BDE90::~Class_802BDE90() {}

struct Class_802BDE9C : Class_80297B2C {
    virtual ~Class_802BDE9C();
};

Class_802BDE9C::~Class_802BDE9C() {}

struct Class_802BDEA8 : Class_80297B2C {
    virtual ~Class_802BDEA8();
};

Class_802BDEA8::~Class_802BDEA8() {}

struct Class_802BDEB4 : Class_80297B2C {
    virtual ~Class_802BDEB4();
};

Class_802BDEB4::~Class_802BDEB4() {}

struct Class_802BDEC0 : Class_80297B2C {
    virtual ~Class_802BDEC0();
};

Class_802BDEC0::~Class_802BDEC0() {}
