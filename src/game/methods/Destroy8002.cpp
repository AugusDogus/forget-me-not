#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.
extern "C" {
void DetachRoomObject(void*);
void ClearRoomObjectLinks(void*);
void DestroyPackedArray(void*, int);
}

struct Class_80297B38 {
    virtual ~Class_80297B38() { DestroyPackedArray(this, 0); }
};

struct Class_80297B2C : Class_80297B38 {
    virtual ~Class_80297B2C() {}
};

struct Class_8029BE28 : Class_80297B2C {
    virtual ~Class_8029BE28();
};

Class_8029BE28::~Class_8029BE28() {}

struct Class_8029BE34 {
    u8 data[0x10];
    virtual ~Class_8029BE34() { DetachRoomObject(this); }
};

struct Class_8029BDBC {
    Class_8029BE34 head, tail;
    virtual ~Class_8029BDBC();
};

Class_8029BDBC::~Class_8029BDBC() { ClearRoomObjectLinks(this); }

struct Class_8029EA6C {
    virtual ~Class_8029EA6C();
};

Class_8029EA6C::~Class_8029EA6C() {}
