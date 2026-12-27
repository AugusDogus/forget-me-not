#include "dolphin/types.h"
#include "game/ResidentAction.h"
#ifdef AWL_HOST
#include <new>
#endif

// Classes are identified by their virtual tables.
extern "C" {
void Detach_DrawTask(void*);
void ClearPathNodeOffsetBlocks(void*);
void ClearPathRecordBlocks(void*);
void ReleaseResidentHeldItemModel(void*);
void DestroyOrbitCamera(void*, int);
void DestroyPackedArray(void*, int);
}

struct Class_802A92C0 : ResidentAction {
#ifdef AWL_HOST
    explicit Class_802A92C0(Resident* actor) : ResidentAction(0, actor) {}
#endif
    virtual ~Class_802A92C0();
    bool Finished();
    bool Change(u32 flags);
    void Query(void* result);
};

Class_802A92C0::~Class_802A92C0() {}

#ifdef AWL_HOST
// Keep the native virtual table in the unit that binds the default actions.
ResidentAction::~ResidentAction() {}

extern "C" ResidentAction* ConstructEmptyResidentAction(void* storage, Resident* resident) {
    return storage ? new (storage) Class_802A92C0(resident) : NULL;
}
#endif

struct Class_802A9B30 {
    virtual ~Class_802A9B30();
};

Class_802A9B30::~Class_802A9B30() {}

struct Class_802A9B18 {
    virtual ~Class_802A9B18();
};

Class_802A9B18::~Class_802A9B18() {}

struct Class_802A9854 {
    virtual ~Class_802A9854();
};

Class_802A9854::~Class_802A9854() {}

struct Class_802A9810 {
    virtual ~Class_802A9810();
};

Class_802A9810::~Class_802A9810() {}

struct Class_802A977C {
    virtual ~Class_802A977C();
};

Class_802A977C::~Class_802A977C() {}

struct Class_802A9B3C {
    virtual ~Class_802A9B3C();
};

Class_802A9B3C::~Class_802A9B3C() {}

struct Class_802A990C {
    virtual ~Class_802A990C();
};

Class_802A990C::~Class_802A990C() {}

struct Class_802A96D4 {
    virtual ~Class_802A96D4();
};

Class_802A96D4::~Class_802A96D4() { ClearPathRecordBlocks(this); }

struct Class_802A96E0 {
    virtual ~Class_802A96E0();
};

Class_802A96E0::~Class_802A96E0() { ClearPathNodeOffsetBlocks(this); }

struct Class_802A9900 {
    virtual ~Class_802A9900();
};

Class_802A9900::~Class_802A9900() {}

struct Class_802A98F4 {
    virtual ~Class_802A98F4();
};

Class_802A98F4::~Class_802A98F4() {}

struct Class_802A9898 {
    virtual ~Class_802A9898();
};

Class_802A9898::~Class_802A9898() {}

struct Class_802A98A4 {
    virtual ~Class_802A98A4();
};

Class_802A98A4::~Class_802A98A4() {}

struct Class_802A96C8 {
    virtual ~Class_802A96C8();
};

Class_802A96C8::~Class_802A96C8() {}

struct Class_802A9684 {
    virtual ~Class_802A9684();
};

Class_802A9684::~Class_802A9684() {}

struct Class_802AABA0 {
    virtual ~Class_802AABA0();
};

Class_802AABA0::~Class_802AABA0() { ReleaseResidentHeldItemModel(this); }

struct Class_80297B38 {
    virtual ~Class_80297B38() { DestroyPackedArray(this, 0); }
};

struct Class_80297B2C : Class_80297B38 {
    virtual ~Class_80297B2C() {}
};

struct Class_802AABC4 : Class_80297B2C {
    virtual ~Class_802AABC4();
};

Class_802AABC4::~Class_802AABC4() {}

struct Class_802AABD0 : Class_80297B2C {
    virtual ~Class_802AABD0();
};

Class_802AABD0::~Class_802AABD0() {}

struct Class_802979B8 {
    u8 data[0x10];
    virtual ~Class_802979B8() { Detach_DrawTask(this); }
};

struct Class_802979A4 : Class_802979B8 {
    virtual ~Class_802979A4() {}
};

struct Class_802C6278 : Class_802979A4 {
    virtual ~Class_802C6278();
};

Class_802C6278::~Class_802C6278() {}

struct Class_802AAC40 : Class_80297B2C {
    virtual ~Class_802AAC40();
};

Class_802AAC40::~Class_802AAC40() {}

struct Class_802AB6D4 {
    u8 data[0x40];
    virtual ~Class_802AB6D4();
};

Class_802AB6D4::~Class_802AB6D4() { DestroyOrbitCamera(this, 0); }
