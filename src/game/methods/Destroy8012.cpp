#include "game/Task.h"

extern "C" {
void Detach_DrawTask(void*);
}

struct Class_802C0D4C {
    virtual ~Class_802C0D4C();
};

Class_802C0D4C::~Class_802C0D4C() {}

struct Class_802979B8 {
    u8 data[0x10];
    virtual ~Class_802979B8() { Detach_DrawTask(this); }
};

struct Class_802979A4 : Class_802979B8 {
    virtual ~Class_802979A4() {}
};

struct DialogueMenuDraw : DrawTask {
    virtual ~DialogueMenuDraw();
    virtual s32 Draw(u32);
};

DialogueMenuDraw::~DialogueMenuDraw() {}

struct Class_802C1100 : Class_802979A4 {
    virtual ~Class_802C1100();
};

Class_802C1100::~Class_802C1100() {}

struct Class_802C1114 : Class_802979A4 {
    virtual ~Class_802C1114();
};

Class_802C1114::~Class_802C1114() {}

struct Class_802C1128 : Class_802979A4 {
    virtual ~Class_802C1128();
};

Class_802C1128::~Class_802C1128() {}

struct Class_802C113C : Class_802979A4 {
    virtual ~Class_802C113C();
};

Class_802C113C::~Class_802C113C() {}

struct Class_802C1150 : Class_802979A4 {
    virtual ~Class_802C1150();
};

Class_802C1150::~Class_802C1150() {}
