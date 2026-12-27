#include "game/FileManager.h"

struct EffectArchive;
struct IdResource;

extern "C" {
const char* roomPathFiles[55] = {
    "path_WorldMap.pth",
    "path_Meadow.pth",
    "path_BoyHouseLiving.pth",
    "path_BoyHouseKitchen.pth",
    "path_BoyHouseChildsRoom.pth",
    "path_BoyHouseBedRoom.pth",
    "path_LivestockHouse.pth",
    "path_MilkingParlor.pth",
    "path_PoultryHouse.pth",
    "path_FoodStockRoom.pth",
    "path_FoodProcessRoom.pth",
    "path_ToolHouse.pth",
    "path_Takakura.pth",
    "path_Pyrotechnist.pth",
    "path_Artist.pth",
    "path_Scientist.pth",
    "path_Gleeman.pth",
    "path_BarBar.pth",
    "path_BarLivingSpace.pth",
    "path_InnEntrance.pth",
    "path_InnConjugalChamber.pth",
    "path_InnKitchen.pth",
    "path_InnCabin1.pth",
    "path_InnCabin2.pth",
    "path_InnCorridor.pth",
    "path_GraveKeeper.pth",
    "path_BigHouseRoom1.pth",
    "path_BigHouseRoom2.pth",
    "path_BigHouseRoom3.pth",
    "path_BigHouseRoom4.pth",
    "path_BigHouseEntrance.pth",
    "path_BigHouseCorridor.pth",
    "path_House11f.pth",
    "path_House12f.pth",
    "path_House21f.pth",
    "path_House22f.pth",
    "path_House3Elderly.pth",
    "path_Tent.pth",
    "path_Digsite1.pth",
    "path_Koro.pth",
    "path_FarmHouseShop.pth",
    "path_FarmHouseLivingSpace.pth",
    "path_FarmHouseLoft.pth",
    "path_BoyHouseLiving1.pth",
    "path_BoyHouseLiving2.pth",
    "path_BoyHouseLiving3.pth",
    "path_BoyHouseKitchen1.pth",
    "path_BoyHouseChildsRoom1.pth",
    "path_Takakura1.pth",
    "path_House3Badog.pth",
    "path_Digsite2.pth",
    "path_Digsite3.pth",
    "path_Digsite4.pth",
    "path_Digsite5.pth",
    "path_Digsite6.pth",
};

const IdResource* LoadRoomPathResource(EffectArchive*, s32 room) {
    if (room != -1) {
        return static_cast<const IdResource*>(gFiles->Load(roomPathFiles[room]));
    }
    return NULL;
}
}

#include "game/ResidentLocations.h"
#include "game/ResidentMotion.h"
#include "game/ResidentTargetActions.h"
#include "game/ResidentTraits.h"
#include "game/RoomActors.h"
#include "game/SaveGame.h"
#include "game/ScheduleController.h"

struct MotionSchedule {
    virtual ~MotionSchedule();
    const ResidentMotion::Schedule* schedule;
};

struct TargetActions {
    virtual ~TargetActions();
    const ResidentTargetActions::Actions* actions;
};

struct EventTrack;

extern "C" {
u32 ResidentProfileValue(ResidentSave*, s32);
s32 GetResidentHomeIndex(s32);
s32 GetResidentLocationListIndex(s32);
extern EventTrack* lbl_802C4DB8[];

void UpdateScheduleEvents(ScheduleEvents* self, const GameTime& time) {
    s32 event = ResolveActiveScheduleEvent(self, time);
    if (event != -1) {
        if (self->previous != event) {
            self->previous = event;
        }
    } else if (!(time < self->nextHalfSeason)) {
        ChooseHalfSeasonEvent(self, time);
    }
}
}

s32 ScheduleEvents::SelectSpouseScheduleRange(const GameTime& time) {
    u32 threshold;
    SaveGame* save = gSaveGame;
    s32 range = NoRange;
    threshold = chapterThresholds[time.Chapter()].spouseFriendship;
    if (ResidentProfileValue(SavedResident(save, 1), 0) <= threshold) {
        switch (save->spouse) {
        case 2:
            range = 11;
            break;
        case 3:
            range = 12;
            break;
        case 4:
            range = 10;
            break;
        }
    }
    return range;
}

extern "C" {
void SelectResidentSchedule(ScheduleList* self, s32 actor) {
    s32 slot;
    if ((static_cast<u32>(actor - 2) <= 1 || actor == 4) && actor == gSaveGame->spouse) {
        if (actor != 2) {
            slot = 35;
            if (actor != 3) {
                slot = 36;
            }
        } else {
            slot = 34;
        }
    } else {
        slot = RoomActors::Slot(actor);
    }
    self->schedule = &residentSchedules[slot];
}

void SelectResidentLocations(Residence* self, s32 actor) {
    self->home = &residentHomes[GetResidentHomeIndex(actor)];
    self->locations = &residentLocationLists[GetResidentLocationListIndex(actor)];
}

void SelectResidentMotionSchedule(MotionSchedule* self, s32 actor) {
    self->schedule = &residentMotion[RoomActors::Slot(actor)];
}

void SelectResidentTargetActions(TargetActions* self, s32 actor) {
    self->actions = &residentTargetActions[RoomActors::Slot(actor)];
}

EventTrack* GetAnimationEventTrack(s32 index) {
    if (index == 38) {
        return NULL;
    }
    return lbl_802C4DB8[index];
}
}
