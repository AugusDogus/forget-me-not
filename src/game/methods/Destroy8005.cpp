#include "dolphin/types.h"

// Classes are identified by their virtual tables.
extern "C" {
void DestroyPackedArray(void*, int);
}

struct Class_802A8160 {
    virtual ~Class_802A8160() { DestroyPackedArray(this, 0); }
};

struct Class_802A8154 : Class_802A8160 {
    virtual ~Class_802A8154();
};

Class_802A8154::~Class_802A8154() {}

struct Class_802A8E3C {
    virtual ~Class_802A8E3C() {}
};

struct Class_802A8E30 : Class_802A8E3C {
    virtual ~Class_802A8E30();
};

Class_802A8E30::~Class_802A8E30() {}

struct Class_802A8EB4 {
    virtual ~Class_802A8EB4() {}
};

struct Class_802A8EA8 : Class_802A8EB4 {
    virtual ~Class_802A8EA8();
};

Class_802A8EA8::~Class_802A8EA8() {}

struct Class_802A8E9C {
    virtual ~Class_802A8E9C();
};

Class_802A8E9C::~Class_802A8E9C() {}

struct Class_802A8E6C {
    virtual ~Class_802A8E6C();
};

Class_802A8E6C::~Class_802A8E6C() {}

struct Class_802A8E60 {
    virtual ~Class_802A8E60();
};

Class_802A8E60::~Class_802A8E60() {}

struct Class_802A8E54 {
    virtual ~Class_802A8E54();
};

Class_802A8E54::~Class_802A8E54() {}

struct Class_802A8E78 {
    virtual ~Class_802A8E78();
};

Class_802A8E78::~Class_802A8E78() {}

struct Class_802A8E90 {
    virtual ~Class_802A8E90();
};

Class_802A8E90::~Class_802A8E90() {}

struct Class_802A8E84 {
    virtual ~Class_802A8E84();
};

Class_802A8E84::~Class_802A8E84() {}

struct Class_802A8E24 {
    virtual ~Class_802A8E24() {}
};

struct Class_802A8E0C {
    virtual ~Class_802A8E0C();
};

Class_802A8E0C::~Class_802A8E0C() {}

struct Class_802A8E18 : Class_802A8E24 {
    virtual ~Class_802A8E18();
};

Class_802A8E18::~Class_802A8E18() {}
