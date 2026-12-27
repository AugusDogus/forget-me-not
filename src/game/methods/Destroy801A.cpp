#include "dolphin/types.h"
#include "game/DrawModifier.h"
#include "game/LinkProtocol.h"

// Classes are identified by their virtual tables.
extern "C" {
void DeactivateWaterSurface(void*);
}

LinkProtocol::~LinkProtocol() {}

LinkSource::~LinkSource() {}

struct Class_802DFAB4 : DrawModifier {
    virtual ~Class_802DFAB4();
    void Apply();
    void Reset();
};

Class_802DFAB4::~Class_802DFAB4() { DeactivateWaterSurface(this); }

struct Class_802DFB10 {
    virtual ~Class_802DFB10();
    virtual void Update();
    virtual void Begin();
    virtual void End();
    virtual void Apply();
    virtual void Reset();
};

Class_802DFB10::~Class_802DFB10() {}

struct Class_802DFAF0 : Class_802DFB10 {
    virtual ~Class_802DFAF0();
    void Update();
    void Apply();
};

Class_802DFAF0::~Class_802DFAF0() {}

struct Class_802DFB30 : Class_802DFB10 {
    virtual ~Class_802DFB30();
    void Update();
    void Apply();
};

Class_802DFB30::~Class_802DFB30() {}
