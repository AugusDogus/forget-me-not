#include "dolphin/types.h"
#include "game/DrawModifier.h"

struct Class_802CA0E4 {
    virtual ~Class_802CA0E4();
};

Class_802CA0E4::~Class_802CA0E4() {}

struct Class_802DFBE4 : DrawModifier {
    virtual ~Class_802DFBE4();
    void Apply();
    void Reset();
};

Class_802DFBE4::~Class_802DFBE4() {}

struct Class_802BCDF8 {
    virtual ~Class_802BCDF8();
};

Class_802BCDF8::~Class_802BCDF8() {}
