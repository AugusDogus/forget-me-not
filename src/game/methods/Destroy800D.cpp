#include "dolphin/types.h"

extern "C" {
void DestroyPackedArray(void*, int);
}

struct Class_80297B38 {
    virtual ~Class_80297B38() { DestroyPackedArray(this, 0); }
};

struct Class_80297B2C : Class_80297B38 {
    virtual ~Class_80297B2C() {}
};

struct Class_802B9F54 : Class_80297B2C {
    virtual ~Class_802B9F54();
};

Class_802B9F54::~Class_802B9F54() {}
