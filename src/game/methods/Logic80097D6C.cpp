#include "game/CropItem.h"
#include "game/CropSave.h"
#include "game/Random.h"
#include "game/states/ObjectFarm.h"

struct CropEvent {
    s32 field00;
    s32 kind;
    CropPayload* payload;
    s32 item;
};

extern "C" {
CropSave* GetCropActorSave(ObjectFarm*);
#ifdef AWL_HOST
s32 EnterCropActorState(ObjectFarm*, s32, StateEvent*);
#else
void EnterCropActorState(ObjectFarm*, s32, s32);
#endif
s32 HandleCommonFarmRequest(ObjectFarm*, CropEvent*);
void BeginFarmAction(ObjectFarm*, s32);
void ClearFarmAction(ObjectFarm*);
void DropCropProduce(ObjectFarm*);
void ResetCropGraphic(CropVisual*);
void CreateWorldEffect(void*, s32, Vec*, Vec*, Vec*, Vec*, f32);
extern void* gEffectManager;
#ifdef AWL_HOST
struct EventManager;
bool TryStartEventById(EventManager*, s32, s32, s32);
extern EventManager* gEventManager;
#else
void TryStartEventById(void*, s32, u8, s32);
extern void* gEventManager;
#endif
}

extern "C" s32 HandleTreeGrowthStage3Request(ObjectFarm* self, CropEvent* event) {
    switch (event->kind) {
    case 1:
        switch (itemTable[event->item].category) {
        case 1:
            BeginFarmAction(self, 3);
            return 0;
        case 2:
            BeginFarmAction(self, 5);
            return 0;
        }
        break;
    }
    return HandleCommonFarmRequest(self, event);
}

static inline s32 OnCropEvent(ObjectFarm* self, CropEvent* event) {
    switch (event->kind) {
    case 1:
        switch (itemTable[event->item].category) {
        case 1:
            BeginFarmAction(self, 3);
            return 0;
        case 2:
            BeginFarmAction(self, 5);
            return 0;
        }
        break;
    case 5: {
        BeginFarmAction(self, 6);
        const CropPayload* data = event->payload;
        self->payload.position = data->position;
        self->payload.level = data->level;
        return 0;
    }
    }
    return HandleCommonFarmRequest(self, event);
}

extern "C" s32 HandleOutOfSeasonTreeRequest(ObjectFarm* self, CropEvent* event) {
    return OnCropEvent(self, event);
}

extern "C" s32 HandleFruitingTreeRequest(ObjectFarm* self, CropEvent* event) {
    return OnCropEvent(self, event);
}

extern "C" s32 FinishCropPlanting(ObjectFarm* self) {
    switch (CropItem(GetCropActorSave(self)->Seed()).Kind()) {
    case 0:
        ClearFarmAction(self);
        EnterCropActorState(self, 3, 0);
        return 1;
    case 1:
        ClearFarmAction(self);
        EnterCropActorState(self, 12, 0);
        return 1;
    case 2:
    case 3:
        ClearFarmAction(self);
        EnterCropActorState(self, 19, 0);
        return 1;
    default:
        return 3;
    }
}

static inline s32 ResetCrop(ObjectFarm* self) {
    ClearFarmAction(self);
    CropSave* save = GetCropActorSave(self);
    if (save->flags.Get(2)) {
        DropCropProduce(self);
        save->Assign(2, false);
    }
    EnterCropActorState(self, 2, 0);
    return 1;
}

extern "C" s32 FinishFoliageCropHoeAction(ObjectFarm* self) {
    return ResetCrop(self);
}

extern "C" s32 FinishFoliageCropSickleAction(ObjectFarm* self) {
    return ResetCrop(self);
}

extern "C" s32 FinishRootCropHoeAction(ObjectFarm* self) {
    return ResetCrop(self);
}

extern "C" s32 FinishRootCropSickleAction(ObjectFarm* self) {
    ClearFarmAction(self);
    GetCropActorSave(self)->Assign(3, false);
    ResetCropGraphic(&self->visual);
    return 1;
}

extern "C" s32 FinishRootCropHarvest(ObjectFarm* self) {
    ClearFarmAction(self);
    GetCropActorSave(self)->Assign(0, true);
    EnterCropActorState(self, 2, 0);
    return 1;
}

extern "C" s32 FinishTreeHoeAction(ObjectFarm* self, CropEvent* event) {
    if (event->kind == 28) {
        Vec position = self->position;
        Vec direction = self->direction;
        position.y += 0.4f;
        CreateWorldEffect(gEffectManager, 15, &position, &direction, 0, 0, 1.0f);
        TryStartEventById(gEventManager, 405, self->index, 0);
        ClearFarmAction(self);
        return 1;
    }
    return 3;
}

extern "C" s32 FinishTreeSickleAction(ObjectFarm* self, CropEvent* event) {
    if (event->kind == 28) {
        Vec position = self->position;
        Vec direction = self->direction;
        position.y += 0.4f;
        CreateWorldEffect(gEffectManager, 15, &position, &direction, 0, 0, 1.0f);
        ClearFarmAction(self);
        return 1;
    }
    return 3;
}

extern "C" {
extern s32 lbl_80346F00, lbl_80346F04, lbl_80346F10, lbl_80346F14;
extern s32 lbl_80346F18, lbl_80346F1C;
extern const u16 lbl_8034A7D8, lbl_8034A7DA, lbl_8034A7DC;
extern const u16 lbl_8034A7DE, lbl_8034A7E0, lbl_8034A7E2;
CropSlot* SetTreeFruitStage(CropSlot*, s8);
u32 CountOtherVisibleFruit(const CropSave*, u32);

// These accessors return sign-extended values in the caller's register.
CropItemShort GetCropSpecies(const CropItem&);
CropItemShort GetCropFertilizerRequirement(const CropItem&);
CropItemShort GetCropDrynessLimit(const CropItem&);

bool TrySetCropSeed(CropSave* self, s32 id) {
    if (!CropItem(id).Empty()) {
        self->seed = id;
        return true;
    }
    return false;
}

void SetCropGrowthStage(CropSave* self, s32 stage) {
    CropItem crop(self->seed);
    self->stage = stage;
    s32 value = crop.Stage(self->stage);
    self->flags[5].value = value >= 0 ? 1 : 0;
    self->stageProgress = 0;
    switch (stage) {
    case 0:
        value = GetCropFertilizerRequirement(crop);
        self->flags[6].value = value >= 0 ? 1 : 0;
        self->growth = 0;
        value = GetCropDrynessLimit(crop);
        self->flags[7].value = value >= 0 ? 1 : 0;
        self->progress7 = 0;
        self->flags[8].value = 0;
        self->timer8 = 0;
        self->flags[9].value = 0;
        self->timer9 = 0;
        break;
    case 8:
        self->flags[7].value = 0;
        self->progress7 = 0;
        self->flags[8].value = 0;
        self->timer8 = 0;
        self->flags[9].value = 0;
        self->timer9 = 0;
        break;
    }
}

void ResetCropGrowth(CropSave* self) {
    TrySetCropSeed(self, 0);
    self->stageProgress = 0;
    self->flags[6].value = 0;
    self->flags[7].value = 0;
    self->flags[8].value = 0;
    self->flags[9].value = 0;
    self->growth = 0;
    self->progress7 = 0;
    self->timer8 = 0;
    self->timer9 = 0;
}

void AddCropStageProgress(CropSave* self, u32 amount) {
    if (self->flags[5].value != 0) {
        self->stageProgress += amount;
        u32 maximum = CropItem(self->seed).Stage(self->stage) * 9900;
        if (self->stageProgress > maximum) {
            self->stageProgress = maximum;
        }
    }
}

bool RollCropStageAdvance(const CropSave* self) {
    if (self->flags.Get(5)) {
        s32 minimum;
        s32 base = CropItem(self->seed).Stage(self->stage) * 9000;
        minimum = lbl_80346F00;
        s32 factor = minimum + NextRandom() % (lbl_80346F04 - minimum + 1);
        return self->stageProgress >= static_cast<u32>(base * factor / 1000);
    }
    return false;
}

void AddCropFertilizerProgress(CropSave* self, u32 amount) {
    if (amount) {
        self->flags[6].value = 1;
    }
    if (self->flags[6].value != 0) {
        self->growth += amount;
        u32 maximum = GetCropFertilizerRequirement(CropItem(self->seed)) * 9900;
        if (self->growth > maximum) {
            self->growth = maximum;
        }
    }
}

void ResetCropFertilizerProgress(CropSave* self) {
    self->flags[6].value = 0;
    self->growth = 0;
}

void AddCropDryness(CropSave* self, u32 amount) {
    if (amount) {
        self->flags[7].value = 1;
    }
    if (self->flags[7].value != 0) {
        self->progress7 += amount;
        u32 maximum = GetCropDrynessLimit(CropItem(self->seed)) * 9000;
        if (self->progress7 > maximum) {
            self->progress7 = maximum;
        }
    }
}

void ResetCropDryness(CropSave* self) {
    if (self->flags[7].value != 0) {
        self->progress7 = 0;
    }
}

bool IsCropWilting(const CropSave* self) {
    if (self->flags.Get(7)) {
        s32 base = GetCropDrynessLimit(CropItem(self->seed)) * 9000;
        return self->progress7 >= static_cast<u32>(base * 80 / 100);
    }
    return false;
}

void StartCropCrowdingTimer(CropSave* self) {
    self->flags[8].value = 1;
}

void AdvanceCropCrowdingTimer(CropSave* self) {
    if (self->flags[8].value != 0) {
        ++self->timer8;
        if (self->timer8 > 1200) {
            self->timer8 = 1200;
        }
    }
}

void StartUnsuitableCropTimer(CropSave* self) {
    self->flags[9].value = 1;
}

void AdvanceUnsuitableCropTimer(CropSave* self) {
    if (self->flags[9].value != 0) {
        ++self->timer9;
        if (self->timer9 > 1500) {
            self->timer9 = 1500;
        }
    }
}

void AdvanceTreeLayerCycle(CropSave* self) {
    switch (self->tick++) {
    case 0:
    case 1:
    case 2:
    case 3:
        for (s32 i = 0; i < 4; ++i) {
            self->previous[NextRandom() % (lbl_80346F10 + 1)].value = 1;
        }
        break;
    case 5:
        for (u32 i = 0; i < 10; ++i) {
            self->previous[i].value = 1;
        }
        break;
    case 15:
    case 16:
    case 17:
    case 18:
        for (s32 i = 0; i < 4; ++i) {
            self->previous[NextRandom() % (lbl_80346F14 + 1)].value = 0;
        }
        break;
    case 19:
        for (u32 i = 0; i < 10; ++i) {
            self->previous[i].value = 0;
        }
        break;
    }
}

static const u8 slotColumns[7][8] = {
    {0, 1, 2, 3, 4, 5, 6, 7},
    {1, 5, 2, 6, 3, 7, 4, 0},
    {2, 6, 3, 7, 4, 0, 5, 1},
    {3, 7, 4, 0, 5, 1, 6, 2},
    {4, 0, 5, 1, 6, 2, 7, 3},
    {5, 1, 6, 2, 7, 3, 0, 4},
    {6, 2, 7, 3, 0, 4, 1, 5},
};

static const u8 slotRows[7][4] = {
    {0, 1, 2, 3}, {1, 3, 2, 0}, {2, 0, 3, 1}, {3, 1, 0, 2},
    {1, 2, 0, 3}, {2, 1, 0, 3}, {3, 2, 1, 0},
};

static const u16 maximumAge[6] = {0, 14399, 1000, 2500, 3500, 0};

void InitializeTreeFruitSlots(CropSave* self) {
    const u8* columns = slotColumns[NextRandom() % (lbl_80346F18 + 1)];
    const u8* rows = slotRows[NextRandom() % (lbl_80346F1C + 1)];
    for (u32 i = 0; i < 32; ++i) {
        self->slots[i].location = columns[i % 8] + rows[i / 8] * 8;
        SetTreeFruitStage(&self->slots[i], 1);
    }
}

void AgeTreeFruitSlots(CropSave* self) {
    for (u32 i = 0; i < 32; ++i) {
        CropSlot& slot = self->slots[i];
        s32 type = slot.type;
        if (type) {
            ++slot.age;
            u32 maximum = maximumAge[type];
            if (slot.age > maximum) {
                slot.age = maximum;
            }
        }
    }
}

static inline u16 Threshold(u16 minimum, const u16& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

void AdvanceTreeFruitStages(CropSave* self) {
    for (u32 i = 0; i < 32; ++i) {
        CropSlot* slot = &self->slots[i];
        switch (slot->type) {
        case 1:
            if (slot->age >= 14399) {
                SetTreeFruitStage(slot, 2);
            }
            break;
        case 2:
            if (CountOtherVisibleFruit(self, i) < 8 && slot->age >= Threshold(lbl_8034A7D8, lbl_8034A7DA)) {
                SetTreeFruitStage(slot, 3);
            }
            break;
        case 3:
            if (slot->age >= Threshold(lbl_8034A7DC, lbl_8034A7DE)) {
                SetTreeFruitStage(slot, 4);
            }
            break;
        case 4:
            if (slot->age >= Threshold(lbl_8034A7E0, lbl_8034A7E2)) {
                SetTreeFruitStage(slot, 5);
            }
            break;
        }
    }
}

u32 CountOtherVisibleFruit(const CropSave* self, u32 except) {
    u32 count = 0;
    for (u32 i = 0; i < 32; ++i) {
        if (i != except) {
            s32 type = self->slots[i].type;
            if (type == 3 || type == 4 || type == 5) {
                ++count;
            }
        }
    }
    return count;
}

s32 GetCropActorState(ObjectFarm*);
void RefillCropWater(CropSave*);
}

extern "C" s32 FinishCropWatering(ObjectFarm* self, CropEvent* event) {
    if (event->kind == 28) {
        if (self->flags[3].value != 0) {
            CropSave* save = GetCropActorSave(self);
            RefillCropWater(save);
            self->flags[3].value = 0;
            CropItem item(save->seed);
            if (GetCropSpecies(item) == 22) {
                s32 stage = GetCropActorState(self);
                bool ripe = stage == 7 || stage == 8 || stage == 9;
                bool growing = ripe || stage == 5 || stage == 6;
                switch (item.Quality()) {
                case 1:
                    if (ripe) {
                        self->result = 8;
                    }
                    break;
                case 2:
                    if (growing) {
                        self->result = 8;
                    }
                    break;
                default:
                    if (ripe) {
                        self->result = 4;
                    }
                    break;
                }
            }
        }
        ClearFarmAction(self);
        return 1;
    }
    return 3;
}
