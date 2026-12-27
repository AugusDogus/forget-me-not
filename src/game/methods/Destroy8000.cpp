#include "dolphin/types.h"

// Classes are identified by their virtual tables.
extern "C" {
void DetachMapItemActorLink(void*);
void Detach_ItemGroup59(void*);
void Detach_ItemGroup14(void*);
void Detach_ItemGroup(void*);
void ClearLinks_ItemGroup59(void*);
void ClearLinks_ItemGroup14(void*);
void ClearLinks_ItemGroup(void*);
void ReleaseRingBufferStorage(void*);
void DestroyPackedArray(void*, int);
}

struct Class_802971E0 {
    virtual ~Class_802971E0() {}
};

struct Class_80297218 {
    u8 data[0x20];
    virtual ~Class_80297218();
};

Class_80297218::~Class_80297218() { ReleaseRingBufferStorage(this); }

struct Class_80297A30 {
    u8 data[0x10];
    virtual ~Class_80297A30();
};

Class_80297A30::~Class_80297A30() { DetachMapItemActorLink(this); }

struct Class_8029784C {
    u8 data[0x10];
    virtual ~Class_8029784C() { Detach_ItemGroup(this); }
};

struct Class_80297878 {
    u8 data[0x10];
    virtual ~Class_80297878() { Detach_ItemGroup14(this); }
};

struct Class_802978A4 {
    u8 data[0x10];
    virtual ~Class_802978A4() { Detach_ItemGroup59(this); }
};

struct ItemMessage;
struct TargetId;

struct Class_80297A50 {
    virtual ~Class_80297A50();
    virtual s32 Receive(ItemMessage*);
};

Class_80297A50::~Class_80297A50() {}

struct Class_80297A3C : Class_80297A50 {
    virtual ~Class_80297A3C();
    virtual void GetTarget(TargetId*);
};

Class_80297A3C::~Class_80297A3C() {}

struct Class_80297B38 {
    virtual ~Class_80297B38() { DestroyPackedArray(this, 0); }
};

struct Class_80297B2C : Class_80297B38 {
    virtual ~Class_80297B2C() {}
};

struct Class_80297B78 {
    Class_802978A4 head, tail;
    virtual ~Class_80297B78() { ClearLinks_ItemGroup59(this); }
};

struct Class_80297B60 {
    Class_80297878 head, tail;
    virtual ~Class_80297B60() { ClearLinks_ItemGroup14(this); }
};

struct Class_80297C1C {
    Class_8029784C head, tail;
    virtual ~Class_80297C1C() { ClearLinks_ItemGroup(this); }
};

struct Class_80297B84 : Class_80297B78 {
    virtual ~Class_80297B84();
};

Class_80297B84::~Class_80297B84() {}

struct Class_80297B6C : Class_80297B60 {
    virtual ~Class_80297B6C();
};

Class_80297B6C::~Class_80297B6C() {}

struct Class_80297C10 : Class_80297C1C {
    virtual ~Class_80297C10();
};

Class_80297C10::~Class_80297C10() {}

struct Class_80297A8C {
    virtual ~Class_80297A8C();
};

Class_80297A8C::~Class_80297A8C() {}

struct Class_80297A6C {
    virtual ~Class_80297A6C();
    virtual void Begin() = 0;
    virtual bool Next(const u8** text) = 0;
    virtual bool HasBreak(const u8* text) = 0;
    virtual bool AtEnd(const u8* text) = 0;
    virtual void NewLine();
};

Class_80297A6C::~Class_80297A6C() {}

struct Class_802CA288 : Class_80297A6C {
    virtual ~Class_802CA288();
    virtual void Begin();
    virtual bool Next(const u8** text);
    virtual bool HasBreak(const u8* text);
    virtual bool AtEnd(const u8* text);
    virtual void NewLine();
};

Class_802CA288::~Class_802CA288() {}

struct Class_80297CE4 : Class_802971E0 {
    virtual ~Class_80297CE4();
    virtual void Transfer(void*);
};

Class_80297CE4::~Class_80297CE4() {}

struct Class_802971D4 {
    u8 data[0x4];
    virtual ~Class_802971D4() {}
};

struct Class_80297E90 : Class_802971D4 {
    virtual ~Class_80297E90();
    virtual s32 DaysUntil(const Class_802971D4*);
};

Class_80297E90::~Class_80297E90() {}

struct Class_802ABF78 : Class_802971E0 {
    virtual ~Class_802ABF78();
};

Class_802ABF78::~Class_802ABF78() {}

struct Class_802ABF58 : Class_802971E0 {
    virtual ~Class_802ABF58();
};

Class_802ABF58::~Class_802ABF58() {}

struct Class_802B9E68 : Class_802971E0 {
    virtual ~Class_802B9E68();
};

Class_802B9E68::~Class_802B9E68() {}

struct Class_802C4194 : Class_802971E0 {
    virtual ~Class_802C4194();
};

Class_802C4194::~Class_802C4194() {}

struct Class_80297EA0 : Class_802971E0 {
    virtual ~Class_80297EA0();
    virtual void Transfer(void*);
};

Class_80297EA0::~Class_80297EA0() {}

struct Class_80297CCC {
    u8 data[0x4];
    virtual ~Class_80297CCC();
};

Class_80297CCC::~Class_80297CCC() {}

struct Class_80297CC0 : Class_80297B2C {
    virtual ~Class_80297CC0();
};

Class_80297CC0::~Class_80297CC0() {}

struct Class_80297CD8 : Class_80297B2C {
    virtual ~Class_80297CD8();
};

Class_80297CD8::~Class_80297CD8() {}
