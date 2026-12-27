#include "dolphin/types.h"

// Classes are identified by their virtual tables. Only their destructors are linked.
extern "C" {
void Detach_DrawTask(void*);
void DetachStreamGroupNode(void*);
void DetachMonoStreamNode(void*);
void DetachSequenceVoiceNode(void*);
void DetachEffectVoiceNode(void*);
void ClearStreamGroupLinks(void*);
void ClearMonoStreamLinks(void*);
void ClearSequenceVoiceLinks(void*);
void ClearSoundEffectVoiceLinks(void*);
}

struct Class_802979B8 {
    u8 data[0x10];
    virtual ~Class_802979B8() { Detach_DrawTask(this); }
};

struct Class_802979A4 : Class_802979B8 {
    virtual ~Class_802979A4() {}
};

struct Class_802CA028 : Class_802979A4 {
    virtual ~Class_802CA028();
};

Class_802CA028::~Class_802CA028() {}

struct Class_802CA05C : Class_802979A4 {
    virtual ~Class_802CA05C();
};

Class_802CA05C::~Class_802CA05C() {}

struct Class_802CA070 : Class_802979A4 {
    virtual ~Class_802CA070();
};

Class_802CA070::~Class_802CA070() {}

struct Class_802CA084 : Class_802979A4 {
    virtual ~Class_802CA084();
};

Class_802CA084::~Class_802CA084() {}

struct Class_802CA098 : Class_802979A4 {
    virtual ~Class_802CA098();
};

Class_802CA098::~Class_802CA098() {}

struct Class_802CA0AC : Class_802979A4 {
    virtual ~Class_802CA0AC();
};

Class_802CA0AC::~Class_802CA0AC() {}

struct Class_802BCC68 {
    virtual ~Class_802BCC68() {}
};

struct Class_802CA1C0 : Class_802BCC68 {
    virtual ~Class_802CA1C0();
};

Class_802CA1C0::~Class_802CA1C0() {}

struct Class_802CA0F8 : Class_802BCC68 {
    virtual ~Class_802CA0F8();
};

Class_802CA0F8::~Class_802CA0F8() {}

struct Class_802CA3A8 {
    virtual ~Class_802CA3A8();
};

Class_802CA3A8::~Class_802CA3A8() {}

struct Class_802CAF3C {
    u8 data[0x10];
    virtual ~Class_802CAF3C() { DetachEffectVoiceNode(this); }
};

struct Class_802CAF24 {
    u8 data[0x10];
    virtual ~Class_802CAF24() { DetachSequenceVoiceNode(this); }
};

struct Class_802CAEF4 {
    u8 data[0x10];
    virtual ~Class_802CAEF4() { DetachMonoStreamNode(this); }
};

struct Class_802CAF00 {
    Class_802CAEF4 head, tail;
    virtual ~Class_802CAF00();
};

Class_802CAF00::~Class_802CAF00() { ClearMonoStreamLinks(this); }

struct Class_802CAF0C {
    u8 data[0x10];
    virtual ~Class_802CAF0C() { DetachStreamGroupNode(this); }
};

struct Class_802CAE88 {
    Class_802CAF0C head, tail;
    virtual ~Class_802CAE88();
};

Class_802CAE88::~Class_802CAE88() { ClearStreamGroupLinks(this); }

struct Class_802CAE94 {
    Class_802CAF24 head, tail;
    virtual ~Class_802CAE94();
};

Class_802CAE94::~Class_802CAE94() { ClearSequenceVoiceLinks(this); }

struct Class_802CAEA0 {
    Class_802CAF3C head, tail;
    virtual ~Class_802CAEA0();
};

Class_802CAEA0::~Class_802CAEA0() { ClearSoundEffectVoiceLinks(this); }

struct Class_802CAFC0 {
    virtual ~Class_802CAFC0();
};

Class_802CAFC0::~Class_802CAFC0() {}
