#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.
extern "C" {
void DestroyPackedArray(void*, int);
}

struct Class_802ADDE8 {
    virtual ~Class_802ADDE8() { DestroyPackedArray(this, 0); }
};

struct Class_802ADDF4 : Class_802ADDE8 {
    virtual ~Class_802ADDF4() {}
};

struct Class_802ADE00 : Class_802ADDF4 {
    virtual ~Class_802ADE00();
};

Class_802ADE00::~Class_802ADE00() {}

struct Class_80297B38 {
    virtual ~Class_80297B38() { DestroyPackedArray(this, 0); }
};

struct Class_80297B2C : Class_80297B38 {
    virtual ~Class_80297B2C() {}
};

struct Class_80297CD8 : Class_80297B2C {
    virtual ~Class_80297CD8() {}
};

struct Class_802ADDDC : Class_80297CD8 {
    virtual ~Class_802ADDDC();
};

Class_802ADDDC::~Class_802ADDDC() {}

struct Class_802ADE2C : Class_80297B2C {
    virtual ~Class_802ADE2C();
};

Class_802ADE2C::~Class_802ADE2C() {}

struct Class_802ADD34 : Class_80297B2C {
    virtual ~Class_802ADD34();
};

Class_802ADD34::~Class_802ADD34() {}

struct Class_802ADD58 : Class_80297B2C {
    virtual ~Class_802ADD58();
};

Class_802ADD58::~Class_802ADD58() {}
