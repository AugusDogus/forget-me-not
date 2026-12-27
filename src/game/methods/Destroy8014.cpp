#include "dolphin/types.h"
#include "game/DrawModifier.h"

// Classes are identified by their virtual tables.
extern "C" {
void DestroyPackedArray(void*, int);
}

#ifdef AWL_HOST
#include "game/EraseManager.h"
#else
struct Class_802DFC00 : DrawModifier {
    virtual ~Class_802DFC00();
    void Apply();
    void Reset();
};
#endif

Class_802DFC00::~Class_802DFC00() {}

struct Class_802971E0 {
    virtual ~Class_802971E0() {}
};

struct Class_802C4888 : Class_802971E0 {
    virtual ~Class_802C4888();
    virtual void Transfer(void* stream);
};

Class_802C4888::~Class_802C4888() {}

struct Class_802C4898 : Class_802971E0 {
    virtual ~Class_802C4898();
    virtual void Transfer(void* stream);
};

Class_802C4898::~Class_802C4898() {}

struct Class_802C4918 {
    virtual ~Class_802C4918() {}
};

struct Class_802C4908 : Class_802C4918 {
    virtual ~Class_802C4908() {}
};

struct Class_802C48C8 : Class_802C4908 {
    virtual ~Class_802C48C8();
};

Class_802C48C8::~Class_802C48C8() {}

struct Class_802C48D8 : Class_802C4908 {
    virtual ~Class_802C48D8();
};

Class_802C48D8::~Class_802C48D8() {}

struct Class_802C48E8 : Class_802C4908 {
    virtual ~Class_802C48E8();
};

Class_802C48E8::~Class_802C48E8() {}

struct Class_802C48F8 : Class_802C4908 {
    virtual ~Class_802C48F8();
};

Class_802C48F8::~Class_802C48F8() {}

struct Class_802C4998 {
    virtual ~Class_802C4998() {}
};

struct Class_802C4988 : Class_802C4998 {
    virtual ~Class_802C4988() {}
};

struct Class_802C4928 : Class_802C4988 {
    virtual ~Class_802C4928();
};

Class_802C4928::~Class_802C4928() {}

struct Class_802C4938 : Class_802C4988 {
    virtual ~Class_802C4938();
};

Class_802C4938::~Class_802C4938() {}

struct Class_802C4948 : Class_802C4988 {
    virtual ~Class_802C4948();
};

Class_802C4948::~Class_802C4948() {}

struct Class_802C4958 : Class_802C4988 {
    virtual ~Class_802C4958();
};

Class_802C4958::~Class_802C4958() {}

struct Class_802C4968 : Class_802C4988 {
    virtual ~Class_802C4968();
};

Class_802C4968::~Class_802C4968() {}

struct Class_802C4978 : Class_802C4988 {
    virtual ~Class_802C4978();
};

Class_802C4978::~Class_802C4978() {}

struct Class_80297B38 {
    virtual ~Class_80297B38() { DestroyPackedArray(this, 0); }
};

struct Class_80297B2C : Class_80297B38 {
    virtual ~Class_80297B2C() {}
};

struct Class_802C49A8 : Class_80297B2C {
    virtual ~Class_802C49A8();
};

Class_802C49A8::~Class_802C49A8() {}

struct Class_802C49B4 {
    virtual ~Class_802C49B4();
};

Class_802C49B4::~Class_802C49B4() {}
