#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.
extern "C" {
void DetachMapSoundNode(void*);
void ClearMapSoundLinks(void*);
void DetachWildPlantNode(void*);
void ClearWildPlantLinks(void*);
void DestroyPackedArray(void*, int);
}

struct Class_802C54C0 {
    u8 data[0x10];
    virtual ~Class_802C54C0() { DetachMapSoundNode(this); }
};

struct Class_802C54A8 {
    Class_802C54C0 head, tail;
    virtual ~Class_802C54A8();
};

Class_802C54A8::~Class_802C54A8() { ClearMapSoundLinks(this); }

struct Class_802C54D0 {
    virtual ~Class_802C54D0();
};

Class_802C54D0::~Class_802C54D0() {}

struct Class_80297B38 {
    virtual ~Class_80297B38() { DestroyPackedArray(this, 0); }
};

struct Class_80297B2C : Class_80297B38 {
    virtual ~Class_80297B2C() {}
};

struct Class_802C55E0 : Class_80297B2C {
    virtual ~Class_802C55E0();
};

Class_802C55E0::~Class_802C55E0() {}

struct Class_802C58C8 {
    u8 data[0x10];
    virtual ~Class_802C58C8() { DetachWildPlantNode(this); }
};

struct Class_802C5810 {
    Class_802C58C8 head, tail;
    virtual ~Class_802C5810();
};

Class_802C5810::~Class_802C5810() { ClearWildPlantLinks(this); }
