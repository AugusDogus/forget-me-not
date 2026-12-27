#ifndef GAME_ROOM_ACTORS_H
#define GAME_ROOM_ACTORS_H

#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/ResidentActor.h"

struct IdHistory;
struct GplInstance;

struct ResidentHeldItem {
    ResidentHeldItem() : actor(-1), item(0), instance(NULL) {}
    virtual ~ResidentHeldItem() {}
    s32 actor, item;
    GplInstance* instance;
};

IdHistory& AwlResidentMapHistory();
#else
struct Resident {
    u8 field00[0x64];
    s32 room;
    u8 field68[0xBC - 0x68];
    s32 id;
    u8 fieldC0[0x120 - 0xC0];
    s32 mode;
    s32 variant;
    u8 field128[8];
    s32 state;
    u8 field134[0x150 - 0x134];
    s32 location;
};
#endif

#ifdef AWL_HOST
#include "game/ResidentRecordData.h"
typedef ResidentRecord ResidentSave;
#else
struct ResidentSave {
    u8 field00[0x28];
    s16 location;
    u8 field2A[0x124 - 0x2A];
};
#endif

struct RoomActors {
    static s32 Slot(s32 actor);
    static s32 ActorId(s32 slot);
    static s32 LookupSlot(s32 actor);
    static s32 LookupId(s32 slot);
    bool FirstMode7() const;
    bool FirstMode8() const;
    bool Check13_13() const;
    bool Check13_19() const;
    bool Actor14State() const;
    bool Check14_14() const;
    bool Check17_14() const;
    bool Check17_13() const;
    bool Check20_12() const;
    bool Check21_11() const;
    bool Check5_11() const;
    bool Check26_15() const;
    bool Check6_16() const;
    bool Check30_17() const;
    bool CheckSpouse() const;
    bool InState8(s32 actor) const;
    bool Check22_11() const;
    bool Check23_11() const;
    bool Check8_14() const;
    bool Blocked(s32 actor) const;
    bool AtLocation(s32 actor, s32 location) const;
    bool InRoom(s32 actor, s32 room) const;
    bool InGroup(s32 actor, s32 group) const;
    s32 FirstCondition() const;

    Resident* residents[34];
#ifdef AWL_HOST
    u32 childInterestFlags, childActionTicks, childHoldTicks;
    u32 stickUpCount, yButtonCount, xButtonCount, childCarryTicks;
    BitMask<5> mask;
    BitMask<1> groups;
    ResidentHeldItem items[2];
#endif
};

ResidentSave* SavedResident(void* data, s32 actor);
extern RoomActors* roomActors;

#endif
