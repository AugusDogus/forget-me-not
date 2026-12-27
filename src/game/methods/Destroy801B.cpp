#include "dolphin/types.h"
#include "game/DrawModifier.h"

// Classes are identified by their virtual tables.

struct Class_802DFC6C : DrawModifier {
    virtual ~Class_802DFC6C();
    void Apply();
    void Reset();
};

Class_802DFC6C::~Class_802DFC6C() {}
