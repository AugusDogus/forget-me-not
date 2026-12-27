#include "game/PackedArray.h"
#include "dolphin/types.h"

struct Class_1_DC0 : PackedValue {
    Class_1_DC0(const PackedValue& entry) : PackedValue(entry) {}

    virtual ~Class_1_DC0() {}
};

extern "C" Class_1_DC0 GetRoomPieceFlag(PackedArray* array, u32 index) {
    return Class_1_DC0((*array)[index]);
}

extern "C" {
void DetachMiniActorAreaLink(void*);
void DetachMiniActorTypeLink(void*);
void DetachMiniActorIdLink(void*);
}

struct Class_1_1290 {
    virtual ~Class_1_1290() {}

    virtual void Slot0C();
};

struct Class_1_127C : Class_1_1290 {
    virtual ~Class_1_127C() {}

    virtual void Slot10();
    u8 data[0xC];
};

struct Class_1_1188 {
    u8 data[0x10];

    virtual ~Class_1_1188() {
        DetachMiniActorIdLink(this);
    }
};

struct Class_1_11B4 {
    u8 data[0x10];

    virtual ~Class_1_11B4() {
        DetachMiniActorTypeLink(this);
    }
};

struct Class_1_11E0 {
    u8 data[0x10];

    virtual ~Class_1_11E0() {
        DetachMiniActorAreaLink(this);
    }
};

struct Class_1_1194 : Class_1_1188, virtual Class_1_127C {
    virtual ~Class_1_1194();
};

struct Class_1_11C0 : Class_1_11B4, virtual Class_1_127C {
    virtual ~Class_1_11C0();
};

struct Class_1_11EC : Class_1_11E0, virtual Class_1_127C {
    u8 extra[0x28];
    virtual ~Class_1_11EC();
};

struct Class_1_120C : Class_1_1194, Class_1_11C0, Class_1_11EC {
    virtual ~Class_1_120C();
};

struct Class_1_1244 : Class_1_120C {
    virtual ~Class_1_1244();
};

Class_1_1194::~Class_1_1194() {}

Class_1_11C0::~Class_1_11C0() {}

Class_1_11EC::~Class_1_11EC() {}

Class_1_120C::~Class_1_120C() {}

Class_1_1244::~Class_1_1244() {}
