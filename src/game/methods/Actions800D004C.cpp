#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/LivestockRecord.h"
#else
#include "game/AnimalAction.h"
#endif
#include "game/AnimalData.h"
#include "game/ReportRecord.h"
#include "game/State.h"
#include "game/SaveDataManager.h"
#include "game/WeatherParticles.h"

#ifdef AWL_HOST
typedef CowController LargeAnimal;
typedef FieldEvent Signal;
#else
struct LargeAnimalData {
    u8 field00[0x68];
    bool arrived;
};

struct LargeAnimal {
    u8 field00[0xD0];
    LargeAnimalData* data;
    u8 fieldD4[0x114 - 0xD4];
    s32 previous;
    s32 recipient;
    s32 feedTarget;
    s32 item;
    AnimalAction action;
    s32 result;
    LivestockGuide guide;
    u32 timer;
};
typedef StateEvent Signal;
#endif

struct AnimalActors;
struct CropLedger;
struct DayTimer;

struct AnimalActorLink {
    s32 actor;
    s32 animal;
};

struct ItemMotion {
    Vec position;
    Vec velocity;
    Vec offset;
    f32 speed;
    bool active;
};

extern "C" {
void SetLargeAnimalState(LargeAnimal*, s32);
void AdvanceLargeAnimalState(LargeAnimal*);
void PlayLargeAnimalAction(LargeAnimal*, const AnimalAction*);
s32 GetBirdSlotType(AnimalData*, s32);
s32 GetLivestockSlotType(AnimalData*, s32);
bool HasSickAnimalInRange(AnimalData*, s32, s32);
void LoadAnimalRecords(AnimalData*, SaveStream*);
void SaveAnimalRecords(AnimalData*, SaveStream*);
void DecayCropLedgerScoreAtMidnight(CropLedger*, u32);
void UpdateSeasonalHybridPoints(CropLedger*, u32);
void EaseCropDialoguePoints(CropLedger*, u32);
void DecayCropAppraisalGauge(CropLedger*, u32);
void TickCropLedgerCooldown(CropLedger*, u32);
void ClearReportCounts(ReportRecord*);
void InsertWeatherParticleNodeAfter(ListNode<Particle>*, ListNode<Particle>*);
s32 RandomizeDayTimerStart(DayTimer*, s32, f32);
extern DayTimer* lbl_80349214;
extern u8* dropDisplayList;
extern u8 dropDisplayListUsed;

void PlayCowCareResponse(LargeAnimal* self) {
    PlayLargeAnimalAction(self, &self->action);
}

void CheckCowGuideTurnDelay(LargeAnimal* self) {
    if (self->timer >= 30) {
        AdvanceLargeAnimalState(self);
    }
}

void AdvanceCalfOfferOnArrival(LargeAnimal* self) {
#ifdef AWL_HOST
    if (self->animal->movement.arrived) {
#else
    if (self->data->arrived) {
#endif
        AdvanceLargeAnimalState(self);
    }
}

s32 EndCowMilkingOnCue(LargeAnimal* self, const Signal* event) {
    if (event->kind != 28) {
        return 3;
    }
    SetLargeAnimalState(self, self->previous);
    return 1;
}

bool HasFreeBirdSlot(AnimalData* self) {
    return CountBirds(self) != 8;
}

bool HasFreeLivestockSlot(AnimalData* self) {
    return CountLivestock(self) != 8;
}

bool HasRooster(AnimalData* self) {
    for (u32 i = 0; i < 8; ++i) {
        AnimalRecord* bird = FindAnimalRecord(self, i + 0x39);
        if (bird && bird->variant == 0) {
            return true;
        }
    }
    return false;
}

AnimalRecord* FindBirdRecordById(AnimalData* self, s32 kind, s32 id) {
    AnimalSlot* slot = FindAnimalSlotByTypeAndId(self, self->birds, 8, GetBirdSlotType(self, kind), id);
    return !slot ? NULL : slot->Record();
}

AnimalRecord* FindLivestockRecordById(AnimalData* self, s32 kind, s32 id) {
    AnimalSlot* slot = FindAnimalSlotByTypeAndId(self, self->livestock, 8, GetLivestockSlotType(self, kind), id);
    return !slot ? NULL : slot->Record();
}

AnimalRecord* FindHorseRecord(AnimalData* self) {
    AnimalSlot* slot = FindNthAnimalSlotOfType(self, self->livestock, 8, 5, 0);
    return !slot ? NULL : slot->Record();
}

AnimalRecord* FindHorseRecordById(AnimalData* self, s32 id) {
    AnimalSlot* slot = FindAnimalSlotByTypeAndId(self, self->livestock, 8, 5, id);
    return !slot ? NULL : slot->Record();
}

AnimalRecord* GetCowRecordByIndex(AnimalData* self, u32 index) {
    AnimalSlot* slot = FindNthAnimalSlotOfType(self, self->livestock, 8, 4, index);
    return !slot ? NULL : slot->Record();
}

AnimalRecord* FindCowRecordById(AnimalData* self, s32 id) {
    AnimalSlot* slot = FindAnimalSlotByTypeAndId(self, self->livestock, 8, 4, id);
    return !slot ? NULL : slot->Record();
}

bool HasSickLivestock(AnimalData* self) {
    return HasSickAnimalInRange(self, 0x31, 0x38);
}

bool HasSickBird(AnimalData* self) {
    return HasSickAnimalInRange(self, 0x39, 0x40);
}

void ResetDailyDigTileCounts(ReportRecord* self) {
    ClearReportCounts(self);
}

ReportRecord* ClearDigItemResult(ReportRecord* self) {
    self->value = 0;
    self->first = 0;
    self->second = 0;
    self->field12C = 0;
    self->field12D = 0;
    self->field12E = 0;
    return self;
}

f32 GetCloudBaseSize(CloudTask*, s32 level) {
    switch (level) {
    default:
        return 500.0f;
    case 1:
        return 500.0f;
    case 2:
        return 1600.0f;
    case 3:
        return 1600.0f;
    case 4:
        return 1600.0f;
    case 5:
        return 2400.0f;
    }
}

void AppendWeatherParticleNode(IntrusiveList<Particle>* list, ListNode<Particle>* node) {
    InsertWeatherParticleNodeAfter(node, list->tail.prev);
}

u8* TryAcquireDropDisplayList(ObjectDrop*) {
    if (!dropDisplayListUsed) {
        dropDisplayListUsed = 1;
        return dropDisplayList;
    }
    return NULL;
}

s32 SetWeatherParticlePhase(ParticleList*, Particle* particle, s32 duration, u8 phase, f32 offset) {
    s32 start = RandomizeDayTimerStart(lbl_80349214, duration, offset);
    particle->start = start;
    particle->phase = phase;
    return start;
}

s32 BindAnimalToActorLink(AnimalActors*, AnimalActorLink* link, s32 animal) {
    link->animal = animal;
    return link->actor;
}

s32 BeginCropLedgerUpdate(CropLedger* self, u32 events) {
    DecayCropLedgerScoreAtMidnight(self, events);
    UpdateSeasonalHybridPoints(self, events);
    EaseCropDialoguePoints(self, events);
    DecayCropAppraisalGauge(self, events);
    TickCropLedgerCooldown(self, events);
    return 0;
}

ItemMotion* StartItemMotion(ItemMotion* motion, Vec* position) {
    motion->position.x = position->x;
    motion->position.y = position->y;
    motion->position.z = position->z;
    motion->offset.y = -0.05f;
    motion->active = false;
    return motion;
}
}

void AnimalData::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    if (stream->mode != SaveStream::Read) {
        SaveAnimalRecords(this, stream);
        return;
    }
    LoadAnimalRecords(this, stream);
}
