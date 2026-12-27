#include "game/RoomActors.h"
#include "game/RoomGroup.h"
#include "game/Field.h"
#include "game/Location.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif
extern "C" {
bool CheckResidentActivityCondition(s32 condition, s32 id, s32 variant, s32 value);
s32 GetResidentModelVariant(Resident*);
#ifdef AWL_HOST
ResidentSave* GetResidentSave(Resident*);
#else
const s8* GetResidentSave(Resident*);
const s32* GetResidentMainAction(Resident*);
#endif
const s32* GetResidentActivity(Resident*);
const s32* GetResidentMainActionType(Resident*);
}

struct Condition {
    s8 test;
    s8 result;
};

const Condition firstConditions[8] = {
    {1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}, {6, 6}, {7, 7}
};

static inline bool Test(Resident* resident, s32 test) {
    bool ignoreVariant = resident->mode == 1 || resident->mode == 3;
    s32 variant = !ignoreVariant ? resident->variant : -1;
    return CheckResidentActivityCondition(test, resident->id, variant, GetResidentModelVariant(resident));
}

static inline s32 LocationRoom(s32 location) {
    return RoomForMap(MapForLocation(location));
}

bool RoomActors::FirstMode7() const {
    if (residents[1]) {
#ifdef AWL_HOST
        return GetResidentSave(residents[1])->taskType == 7;
#else
        return GetResidentSave(residents[1])[6] == 7;
#endif
    }
    return false;
}

bool RoomActors::FirstMode8() const {
    if (residents[1]) {
#ifdef AWL_HOST
        return GetResidentSave(residents[1])->taskType == 8;
#else
        return GetResidentSave(residents[1])[6] == 8;
#endif
    }
    return false;
}

bool RoomActors::Check13_13() const {
    Resident* resident = residents[13];
    if (resident) {
        return Test(resident, 13);
    }
    return false;
}

bool RoomActors::Check13_19() const {
    Resident* resident = residents[13];
    if (resident) {
        return Test(resident, 19);
    }
    return false;
}

bool RoomActors::Actor14State() const {
    if (residents[14]) {
        return residents[14]->state == 1;
    }
    return false;
}

bool RoomActors::Check14_14() const {
    Resident* resident = residents[14];
    if (resident) {
        return Test(resident, 14);
    }
    return false;
}

bool RoomActors::Check17_14() const {
    Resident* resident = residents[17];
    if (resident) {
        return Test(resident, 14);
    }
    return false;
}

bool RoomActors::Check17_13() const {
    Resident* resident = residents[17];
    if (resident) {
        return Test(resident, 13);
    }
    return false;
}

bool RoomActors::Check20_12() const {
    Resident* resident = residents[20];
    if (resident) {
        return Test(resident, 12);
    }
    return false;
}

bool RoomActors::Check21_11() const {
    Resident* resident = residents[21];
    if (resident) {
        return Test(resident, 11);
    }
    return false;
}

bool RoomActors::Check5_11() const {
    Resident* resident = residents[5];
    if (resident) {
        return Test(resident, 11);
    }
    return false;
}

bool RoomActors::Check26_15() const {
    Resident* resident = residents[26];
    if (resident) {
        return Test(resident, 15);
    }
    return false;
}

bool RoomActors::Check6_16() const {
    Resident* resident = residents[6];
    if (resident) {
        return Test(resident, 16);
    }
    return false;
}

bool RoomActors::Check30_17() const {
    Resident* resident = residents[30];
    if (resident) {
        return Test(resident, 17);
    }
    return false;
}

bool RoomActors::CheckSpouse() const {
    Resident* resident = residents[4];
#ifdef AWL_HOST
    if (resident && gSaveGame->spouse == 4 && resident->room == 4) {
#else
    if (resident && Field<s32>(gSaveGame, 0x27E54) == 4 && resident->room == 4) {
#endif
        return Test(resident, 11);
    }
    return false;
}

bool RoomActors::InState8(s32 actor) const {
    Resident* resident = residents[Slot(actor)];
    if (resident) {
#ifdef AWL_HOST
        return *GetResidentMainActionType(resident) == 8;
#else
        return *GetResidentMainAction(resident) == 8;
#endif
    }
    return false;
}

bool RoomActors::Check22_11() const {
    Resident* resident = residents[22];
    if (resident) {
        return Test(resident, 11);
    }
    return false;
}

bool RoomActors::Check23_11() const {
    Resident* resident = residents[23];
    if (resident) {
        return Test(resident, 11);
    }
    return false;
}

bool RoomActors::Check8_14() const {
    Resident* resident = residents[8];
    if (resident) {
        return Test(resident, 14);
    }
    return false;
}

bool RoomActors::Blocked(s32 actor) const {
    s32 slot = Slot(actor);
    Resident* resident = residents[slot];
    if (resident) {
        if (slot == 1) {
            return Test(resident, 15);
        }
        return *GetResidentActivity(resident) == 1;
    }
    return false;
}

bool RoomActors::AtLocation(s32 actor, s32 location) const {
    Resident* resident = residents[Slot(actor)];
    if (resident) {
        ResidentSave* saved = SavedResident(gSaveGame, actor);
        s32 state = *GetResidentActivity(resident);
        GetResidentMainActionType(resident);
        bool matches = location == saved->location;
        switch (state) {
        case 1:
        case 2:
        case 5:
            return matches;
        }
    }
    return false;
}

bool RoomActors::InRoom(s32 actor, s32 room) const {
    Resident* resident = residents[Slot(actor)];
    if (resident && room == resident->room) {
        switch (*GetResidentActivity(resident)) {
        case 0:
            break;
        case 2:
        case 5:
            switch (*GetResidentMainActionType(resident)) {
            case 14:
            case 15:
            case 29:
            case 30:
                return false;
            }
            return true;
        case 3:
        case 6:
            return room == LocationRoom(SavedResident(gSaveGame, actor)->location);
        default:
            return true;
        }
    }
    return false;
}

bool RoomActors::InGroup(s32 actor, s32 group) const {
    s32 slot = Slot(actor);
    if (residents[slot]) {
        RoomGroup rooms(group);
        Resident* resident = residents[slot];
        if (rooms.Contains(resident->room)) {
            switch (*GetResidentActivity(resident)) {
            case 0:
                break;
            case 2:
            case 5:
                switch (*GetResidentMainActionType(resident)) {
                case 14:
                case 15:
                case 29:
                case 30:
                    return rooms.Contains(LocationRoom(resident->location));
                }
                return true;
            case 3:
            case 6:
                return rooms.Contains(LocationRoom(SavedResident(gSaveGame, actor)->location));
            default:
                return true;
            }
        }
    }
    return false;
}

s32 RoomActors::FirstCondition() const {
    if (residents[1]) {
        Resident* resident = residents[1];
        for (u32 i = 0; i < 7; ++i) {
            if (Test(resident, firstConditions[i].test)) {
                return firstConditions[i].result;
            }
        }
    }
    return 0;
}
