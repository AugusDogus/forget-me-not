#include "dolphin/types.h"
#include "game/DrawModifier.h"

// Classes are identified by their virtual tables.
extern "C" {
void Detach_DrawTask(void*);
void DetachInteractableActor(void*);
void ClearInteractableActorLinks(void*);
}

struct Class_80298124 {
    u8 data[0x14];
    virtual ~Class_80298124();
    virtual s32 Update();
    virtual void Draw();
    virtual void Reset();
};

Class_80298124::~Class_80298124() {}

struct Class_80298150 : Class_80298124 {
    virtual ~Class_80298150();
    virtual s32 Update();
};

Class_80298150::~Class_80298150() {}

struct Class_80298168 : Class_80298124 {
    virtual ~Class_80298168();
    virtual s32 Update();
};

Class_80298168::~Class_80298168() {}

struct Class_80298198 : Class_80298124 {
    virtual ~Class_80298198();
    virtual s32 Update();
};

Class_80298198::~Class_80298198() {}

struct Class_802982A4 {
    u8 data[0x10];
    virtual ~Class_802982A4() { DetachInteractableActor(this); }
};

struct Class_802979B8 {
    u8 data[0x10];
    virtual ~Class_802979B8() { Detach_DrawTask(this); }
};

struct Class_802979A4 : Class_802979B8 {
    virtual ~Class_802979A4() {}
};

struct Class_80299178 : Class_802979A4 {
    virtual ~Class_80299178();
};

Class_80299178::~Class_80299178() {}

struct Class_802992FC {
    virtual ~Class_802992FC();
};

Class_802992FC::~Class_802992FC() {}

struct Class_802991AC : Class_802979A4 {
    virtual ~Class_802991AC();
};

Class_802991AC::~Class_802991AC() {}

struct Class_802992E4 {
    Class_802982A4 head, tail;
    virtual ~Class_802992E4() { ClearInteractableActorLinks(this); }
};

struct Class_802992F0 : Class_802992E4 {
    virtual ~Class_802992F0();
};

Class_802992F0::~Class_802992F0() {}

struct Class_802DFC3C : DrawModifier {
    virtual ~Class_802DFC3C();
    void Apply();
    void Reset();
};

Class_802DFC3C::~Class_802DFC3C() {}
