#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"
#include "game/Task.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/Horse.h"
#include "game/SaveGame.h"

extern "C" {
bool HasCaughtAllFish(SaveGame*);
u32 ResidentProfileValue(const ResidentSave*, s32);
u32 GetAverageResidentAffinity(RoomActors*);
bool HasFreeBirdSlot(AnimalData*);
bool HasFreeLivestockSlot(AnimalData*);
AnimalRecord* FindHorseRecord(AnimalData*);
}

static void UpdateLinkFlag(SaveGame& save, u32 index, bool active) {
    if (!(save.claimedLinkFlags & (1u << (index - 39)))) {
        save.eventFlags.greetings.Set(index, active);
    }
}

extern "C" void UpdateLinkBonusFlags() {
    SaveGame& save = *gSaveGame;
    UpdateLinkFlag(save, 39, save.money.amount.value >= 1000000);
    UpdateLinkFlag(save, 40, HasCaughtAllFish(&save));
    UpdateLinkFlag(save, 41, save.eventFlags.greetings.Test(2) && gClock->Chapter() >= 1);
    Horse* horse = static_cast<Horse*>(FindHorseRecord(&save.animals));
    UpdateLinkFlag(save, 42, horse && horse->Affection() >= 1800 && horse->training.value >= 10);
    UpdateLinkFlag(save, 43, !HasFreeBirdSlot(&save.animals) && !HasFreeLivestockSlot(&save.animals) &&
                             save.dogId != -1 && save.catId != -1);
    UpdateLinkFlag(save, 44, GetAverageResidentAffinity(roomActors) >= 80);
    UpdateLinkFlag(save, 45, save.flag299AE);
    UpdateLinkFlag(save, 46, save.spouse != -1 && ResidentProfileValue(SavedResident(&save, save.spouse), 0) >= 90);
    UpdateLinkFlag(save, 47, gClock->Chapter() >= 3 && save.facility0 && save.facility1 &&
                             save.facility2 && save.facility3 && save.flag299A9 && save.flag299AC);
    UpdateLinkFlag(save, 48, save.linkPoints * 100u / 40 >= 90);
}

extern "C" void CommitLinkBonusFlags() {
    SaveGame& save = *gSaveGame;
    for (u32 i = 0; i < 49; ++i) {
        if (i >= 39 && save.eventFlags.greetings.Test(i)) {
            save.claimedLinkFlags |= 1u << (i - 39);
        }
        save.eventFlags.greetings.Set(i, false);
    }
}
#else
typedef Method0<0x20, 0x10, s32> LinkHorse;

extern "C" {
extern u8* gSaveGame;
bool HasCaughtAllFish(void*);
u32 ResidentProfileValue(const ResidentSave*, s32);
u32 GetAverageResidentAffinity(RoomActors*);
bool HasFreeBirdSlot(void*);
bool HasFreeLivestockSlot(void*);
LinkHorse* FindHorseRecord(void*);
}

struct LinkFlagPage {
    u8 data[0x2394];
    PriorityMask flags;
};

// PriorityMask returns a writable proxy that commits when the temporary is destroyed.
static inline void ClearLinkBit(const PriorityBit& bit) {
    const_cast<PriorityBit&>(bit).value = 0;
}

static inline bool LinkFlag(u32 index) {
    return Field<PriorityMask>(gSaveGame, 0x12394).Get(index) != 0;
}

static inline void SetLinkFlag(LinkFlagPage& page, u32 index) {
    page.flags[index].Set();
}

static inline void ClearLinkFlag(LinkFlagPage& page, u32 index) {
    ClearLinkBit(page.flags[index]);
}

static inline u32 ClaimedFlags() {
    return Field<u32>(gSaveGame, 0x299F4);
}

// Once a link bonus is claimed, leave its flag alone.
static inline void UpdateLinkFlag(u8* save, u32 claimed, u32 index, bool active) {
    if (!(claimed & (1u << (index - 39)))) {
        LinkFlagPage& page = Field<LinkFlagPage>(save, 0x10000);
        if (active) {
            SetLinkFlag(page, index);
        } else {
            ClearLinkFlag(page, index);
        }
    }
}

static inline bool LinkCompleted(const u8* save) {
    return Field<bool>(save, 0x299AE);
}

#ifdef __MWERKS__
#pragma push
#pragma opt_propagation off
#endif

extern "C" void UpdateLinkBonusFlags() {
    GameClock* clock = gClock;
    u8* save = gSaveGame;
    s32 balanceThreshold = 1000000;
    u8* account = save + 0x10000;
    UpdateLinkFlag(save, Field<u32>(save, 0x299F4), 39,
                   Field<s32>(account, 0x1A18) >= balanceThreshold);
    UpdateLinkFlag(gSaveGame, ClaimedFlags(), 40, HasCaughtAllFish(save));
    UpdateLinkFlag(gSaveGame, ClaimedFlags(), 41, LinkFlag(2) != 0 && clock->Chapter() >= 1);

    LinkHorse* horse = FindHorseRecord(save + 0x27E60);
    UpdateLinkFlag(gSaveGame, ClaimedFlags(), 42,
                   (horse && horse->Invoke() >= 1800) != 0 && Field<s32>(horse, 0x78) >= 10);

    bool ready = false;
    if (!HasFreeBirdSlot(save + 0x27E60) && !HasFreeLivestockSlot(save + 0x27E60) &&
        Field<s32>(save, 0x29A60) != -1 && Field<s32>(save, 0x29A64) != -1) {
        ready = true;
    }
    UpdateLinkFlag(gSaveGame, ClaimedFlags(), 43, ready);

    u32 affinity = GetAverageResidentAffinity(roomActors);
    bool active = affinity >= 80;
    u32 claimed;
    u8* current = gSaveGame;
    claimed = Field<u32>(current, 0x299F4);
    UpdateLinkFlag(current, claimed, 44, active);

    bool completed = LinkCompleted(save);
    current = gSaveGame;
    claimed = *reinterpret_cast<u32*>(current + 0x299F4);
    UpdateLinkFlag(current, claimed, 45, completed);

    s32 spouse = Field<s32>(save, 0x27E54);
    bool spouseReady = false;
    if (spouse != -1 && ResidentProfileValue(SavedResident(save, spouse), 0) >= 90) {
        spouseReady = true;
    }
    UpdateLinkFlag(gSaveGame, ClaimedFlags(), 46, spouseReady);

    ready = false;
    if ((clock->Chapter() >= 3 && save[0x299A4] && save[0x299A5] && save[0x299A6] &&
         save[0x299A7] && save[0x299A9]) != 0 &&
        save[0x299AC]) {
        ready = true;
    }
    UpdateLinkFlag(gSaveGame, ClaimedFlags(), 47, ready);
    UpdateLinkFlag(gSaveGame, ClaimedFlags(), 48, Field<s32>(save, 0x299F8) * 100 / 40u >= 90);
}

#ifdef __MWERKS__
#pragma pop
#endif

static inline void RememberLinkFlag(u32 index) {
    u8* save = gSaveGame;
    if (Field<PriorityMask>(save, 0x12394).Get(index)) {
        Field<u32>(save, 0x299F4) |= 1u << (index - 39);
    }
}

extern "C" void CommitLinkBonusFlags() {
    RememberLinkFlag(39);
    RememberLinkFlag(40);
    RememberLinkFlag(41);
    RememberLinkFlag(42);
    RememberLinkFlag(43);
    RememberLinkFlag(44);
    RememberLinkFlag(45);
    RememberLinkFlag(46);
    RememberLinkFlag(47);
    RememberLinkFlag(48);

    LinkFlagPage& save = Field<LinkFlagPage>(gSaveGame, 0x10000);
    for (u32 i = 0; i < 49; ++i) {
        ClearLinkBit(save.flags[i]);
    }
}
#endif
