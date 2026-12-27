#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.

struct Class_1_7AB8 {
    u8 data[0x30];
    virtual ~Class_1_7AB8();
};

Class_1_7AB8::~Class_1_7AB8() {}

struct Class_1_7AAC {
    virtual ~Class_1_7AAC();
};

Class_1_7AAC::~Class_1_7AAC() {}
