#include "game/Field.h"
#include "game/ResidentDirections.inl"
#include "game/ResidentAction.h"
#include "game/GameTime.h"
#include "game/Task.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"

extern "C" s32 HandleResidentSequenceMotionEvent(ResidentAction* self, const FieldStateEvent& event) {
    return HandleResidentTargetEvent(self, event, true);
}
#else
struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ActionTarget {
    s16 id;
    u8 flags;
    ActionData data;
};

union ActionTargetData {
    ActionTarget target;
    u32 words[5];
};

struct ActionEntry {
    u8 flag;
    u16 id;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;

    union {
        ActionTarget target;
        ActionEntry entry;
    };

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTargetData& data) : type(1) {
        ActionTargetData local = data;
        target = local.target;
    }

    explicit ActionArgs(const ActionEntryData& data) : type(6) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
}

#include "game/RoomActors.h"
#include "game/Random.h"

extern "C" {
extern const ActionData defaultResidentActionData;
extern void* gEventManager;
extern void* gSaveGame;
bool IsChildActionCounterActive(RoomActors*);
bool TryStartMatchingEvent(void*, s32, s32, s32);
extern const ActionTargetData emptyResidentActionTarget;
extern const ActionEntryData emptyResidentActionEntry;
extern const u8 residentTargetRestoreMotionFlag;
extern const u8 residentScheduledTargetFlag;
extern const u8 residentTargetActivationFlag;
extern u32 childTargetChanceMin, childTargetChanceMax, childTargetMoodMin, childTargetMoodMax;
extern u32 childTargetProfileMin, childTargetProfileMax, childTargetSmallLossMin, childTargetSmallLossMax;
extern u32 childTargetLargeLossMin, childTargetLargeLossMax;
s32 ResolveActorSlot(s32);
ResidentSave* GetResidentSave(Resident*);
s32 ResidentProfileValue(ResidentSave*, s32);
void SetResidentMood(ResidentSave*, s32);
void ChangeResidentActivity(Resident*, s32);
bool TryStartChildPlayerInteraction(void*, s32);
}

struct ActionEvent {
    s32 location;
    s32 type;
    s32 option;
};

static inline ActionTargetData MakeActionTargetData(s32 target) {
    ActionTargetData data = emptyResidentActionTarget;
    data.target.id = target;
    u32 flags = 0;
    flags |= residentTargetRestoreMotionFlag;
    flags |= residentScheduledTargetFlag;
    flags |= residentTargetActivationFlag;
    data.target.flags = flags;
    data.target.data = defaultResidentActionData;
    return data;
}

static inline bool TryTarget(void* self, s32 target, const ActionEvent& event) {
    s32 actor = Field<Resident*>(self, 8)->id;
    s32 option = event.option;
    if (target == 0 && TryStartMatchingEvent(gEventManager, 2, actor, 0)) {
        return false;
    }
    RoomActors* actors = roomActors;
    bool blocked = actors->Blocked(actor);
    switch (actor) {
    case 1:
        if (target == 0) {
            if (option == -1) {
                ActionEntryData data = emptyResidentActionEntry;
                data.entry.flag = 0;
                data.entry.id = 0;
                data.entry.data = Field<ActionData>(Field<Resident*>(self, 8), 0x120);
                ActionArgs args(data);
                u8* resident = Field<u8*>(self, 8);
                ReplaceResidentAction(18, resident + 0x2D8, resident, &args);
                return true;
            }
        } else if (IsChildActionCounterActive(actors) || blocked) {
            return false;
        }
        break;
    case 2:
    case 3:
    case 4:
        if (actor == Field<s32>(gSaveGame, 0x27E54)) {
            if (target != 0 && blocked) {
                return false;
            }
            break;
        }
    default:
        if (blocked) {
            return false;
        }
        break;
    }
    u8* storage = Field<u8*>(self, 8) + 0x2D8;
    ActionTargetData data = MakeActionTargetData(target);
    ActionArgs args(data);
    ReplaceResidentAction(7, storage, Field<Resident*>(self, 8), &args);
    return true;
}

static inline u32 RandomRange(const u32& first, const u32& end) {
    return first + NextRandom() % (end - first + 1);
}

static inline bool HandleFirst(void* self, s32 target) {
    Resident* resident = Field<Resident*>(self, 8);
    if (resident->id == 1 && target == 0) {
        u32 value;
        ResidentSave* save;
        s32 chance;
        save = GetResidentSave(resident);
        chance = ResidentProfileValue(save, 0) * 90 / 100 + 10;
        if (chance >= static_cast<s32>(RandomRange(childTargetChanceMin, childTargetChanceMax))) {
            u32 threshold = RandomRange(childTargetMoodMin, childTargetMoodMax);
            value = Field<u8>(save, 7);
            if (value >= threshold) {
                s32 amount;
                if (chance >= static_cast<s32>(RandomRange(childTargetProfileMin, childTargetProfileMax))) {
                    amount = RandomRange(childTargetSmallLossMin, childTargetSmallLossMax);
                } else {
                    amount = RandomRange(childTargetLargeLossMin, childTargetLargeLossMax);
                }
                s32 next = value - amount;
                if (next < 0) {
                    next = 0;
                }
                SetResidentMood(save, next);
            }
        }
        ChangeResidentActivity(Field<Resident*>(self, 8), 8);
        return true;
    }
    return false;
}

extern "C" s32 HandleResidentSequenceMotionEvent(void* self, const ActionEvent& event) {
    s32 target = ResolveActorSlot(event.location);
    switch (event.type) {
    case 6:
        if (TryTarget(self, target, event)) {
            return 0;
        }
        break;
    case 12:
        if (HandleFirst(self, target)) {
            return 0;
        }
        break;
    case 13:
        if (TryStartChildPlayerInteraction(self, target)) {
            return 0;
        }
        break;
    }
    return 3;
}

#endif

struct SaveStream;

struct Class_802971E0 {
    virtual ~Class_802971E0() {}
    virtual void Serialize(SaveStream*) = 0;
};

struct Class_80297B2C : PackedBits {
    Class_80297B2C(u32 size, u8* buffer) : PackedBits(size, buffer) {}

    virtual ~Class_80297B2C() {}
};

struct Class_802A973C : Class_80297B2C {
    u8 storage[0x9A];

    Class_802A973C(const Class_802A973C& other) : Class_80297B2C(sizeof(storage), storage) {
        Copy(other);
    }

    virtual ~Class_802A973C();
};

struct Class_802A9730 : Class_80297B2C {
    u8 storage[1];

    Class_802A9730(const Class_802A9730& other) : Class_80297B2C(sizeof(storage), storage) {
        Copy(other);
    }

    virtual ~Class_802A9730();
};

struct Class_802AAAF4 : Class_802971E0 {
    Class_802AAAF4(const Class_802AAAF4& other);
    virtual ~Class_802AAAF4();
    void Serialize(SaveStream*);

    s16 field04;
    u8 field06;
    u8 field07;
    s32 field08;
    u8 field0C;
    u8 field0D;
    u8 field0E;
    u8 field0F;
    u8 field10;
    u8 field11;
    u8 field12;
    u8 field13;
    s16 field14;
    s16 field16;
    s32 field18;
    s32 field1C;
    s32 field20;
    u8 field24;
    u8 field25;
    u8 schedule;
    u8 entry;
    s16 location;
    s16 field2A;
    s32 field2C;
    u16 field30;
    GameTime time34;
    GameTime time3C;
    GameTime time44;
    GameTime time4C;
    Class_802A973C flags;
    Class_802A9730 options;
};

Class_802AAAF4::Class_802AAAF4(const Class_802AAAF4& other)
    : field04(other.field04), field06(other.field06), field07(other.field07),
      field08(other.field08), field0C(other.field0C), field0D(other.field0D),
      field0E(other.field0E), field0F(other.field0F), field10(other.field10),
      field11(other.field11), field12(other.field12), field13(other.field13),
      field14(other.field14), field16(other.field16), field18(other.field18),
      field1C(other.field1C), field20(other.field20), field24(other.field24),
      field25(other.field25), schedule(other.schedule), entry(other.entry),
      location(other.location), field2A(other.field2A), field2C(other.field2C),
      field30(other.field30), time34(other.time34), time3C(other.time3C), time44(other.time44),
      time4C(other.time4C), flags(other.flags), options(other.options) {}

inline Class_802A973C::~Class_802A973C() {}
inline Class_802A9730::~Class_802A9730() {}

#ifdef AWL_HOST
#include "game/RuntimeState.h"

Class_802A96F8::~Class_802A96F8() {
    if (leaving && resident->id == 36 && GetResidentSave(resident)->location == 0x81)
        gRuntimeState->field3F3 = false;
}
#else
extern "C" {
extern void* gRuntimeState;
}

struct Class_802A96F8 : ResidentAction {
    virtual ~Class_802A96F8();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Query(void* result);
    bool active;
};

Class_802A96F8::~Class_802A96F8() {
    if (active && resident->id == 36 && GetResidentSave(resident)->location == 0x81 &&
        Field<u8>(gRuntimeState, 0x3F3)) {
        Field<u8>(gRuntimeState, 0x3F3) = 0;
    }
}
#endif
