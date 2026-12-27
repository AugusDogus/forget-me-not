#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.

struct Class_2_31EC {
    u8 data[0x4];
    virtual ~Class_2_31EC();
};

Class_2_31EC::~Class_2_31EC() {}
