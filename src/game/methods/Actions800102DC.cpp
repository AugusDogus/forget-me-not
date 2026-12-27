#include "game/Field.h"
#include "game/FieldActor.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Item.h"

struct Camera;
struct CharacterModel;
struct CharacterModels;
struct GplInstance;
struct GplResource;
struct MapLamp;
struct MapObjects;
struct ObjectTree;
struct ParticleGenerator;
struct ParticleTree;
struct TexturePalette;

struct ParticleHandle {
    ParticleGenerator* generator;
    bool infinite;
    Vec initialVelocity;
};

struct WindParticle {
    ParticleHandle handle;
    s32 frame;
};

struct MapMainPass : DrawTask {
    ObjectTree* tree;
};

struct MapOverlayPass : DrawTask {
    ObjectTree* tree;
};

struct MapParticle : Task {
    s32 bank;
    ParticleTree* tree;
    u32 mask;
};

template <class T, int count> struct GroupTable {
    GroupList<T> groups[count];
    virtual ~GroupTable();
};

struct ItemMessage {
    s32 sender;
    s32 kind;
    void* data;
    s32 item;
    s32 target;
    s32 type;
    s32 area;
    s32 room;
    Vec position;
    f32 radius;
    virtual ~ItemMessage();
};

struct TimerActor : PositionedActor, Task {
    s32 target;
    u32 deadline;
};

extern "C" {
void DetachActorFromArea(ItemGroup59*);
void InsertActorAreaLinkAfter(ListNode<ItemGroup59>*, ListNode<ItemGroup59>*);
void InsertActorTypeLinkAfter(ListNode<ItemGroup14>*, ListNode<ItemGroup14>*);
void InsertActorIdLinkAfter(ListNode<ItemGroup>*, ListNode<ItemGroup>*);
void UnsetGameTime(GameTime*);
void AttachActorToArea(GroupList<ItemGroup59>*, ItemGroup59*);
s32 GetActorArea(s32, const Vec*);
s32 SendMessageToActor(ItemMessage*, s32);
s32 SendMessageToActorType(ItemMessage*, s32);
s32 SendMessageToActorArea(ItemMessage*, s32);
s32 SendMessageToNearbyActors(ItemMessage*, s32, const Vec*, f32);
void DrawMapObstacleTree(MapMainPass*, ObjectTree*);
void DrawMapBillboardTree(MapOverlayPass*, ObjectTree*);
void InsertInteractableActorAfter(ListNode<InteractableActor>*, ListNode<InteractableActor>*);
void UpdateMapParticleWind(MapParticle*);
TexturePalette* GetMapObjectPalette();
void LoadMotionSlot(s32, s32);
void ReleaseMotionSlot(s32);
void LoadAlternateCharacterModel(s32, s32);
void ReleaseAlternateCharacterModels();
CharacterModel* AcquireResidentModelSlot(CharacterModels*, s32, s32);
void ReleaseResidentModelVariants(CharacterModels*);
void SetMapLampPalette(MapLamp*, TexturePalette*);
void ApplyMapLampMaterials(MapLamp*);
u32 ReadFrameCount();
MtxPtr GetCameraView(Camera*);
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32);
ParticleHandle* ConstructParticleHandle(ParticleHandle*, ParticleGenerator*);
void DrawParticleSystem(void*, MtxPtr, u32);
void* PlaceGplInstanceWithTextures(GplInstance**, GplResource*, u16, u32, void*);
u32 GetGplInstanceSize(u32);
void BindGplTexturePalette(GplResource*, TexturePalette*);
extern u32 lbl_803469C8;
extern GplResource* mapObjectGpl;
extern MapLamp* mapLampTask;
extern void* gParticleManager;
extern CharacterModels* gResidentManager;
extern Camera* gCameraAlias;
extern TaskManager* gTasksAlias;

GroupList<ItemGroup14>* GetActorTypeList(GroupTable<ItemGroup14, 14>* self, s32 type) {
    return &self->groups[type];
}

s32 SetActorPosition(ItemGroup59* self, Vec* point) {
    self->position.x = point->x;
    self->position.y = point->y;
    self->position.z = point->z;
    s32 area = GetActorArea(self->room, point);
    if (self->group != area) {
        DetachActorFromArea(self);
        self->group = area;
        AttachActorToArea(self->rooms, self);
        return 1;
    }
    return 0;
}

s32 SetActorLocation(ItemGroup59* self, s32 room, Vec* point) {
    self->room = room;
    self->position.x = point->x;
    self->position.y = point->y;
    self->position.z = point->z;
    s32 area = GetActorArea(self->room, point);
    if (self->group != area) {
        DetachActorFromArea(self);
        self->group = area;
        AttachActorToArea(self->rooms, self);
        return 1;
    }
    return 0;
}

GroupList<ItemGroup59>* GetActorAreaList(GroupTable<ItemGroup59, 59>* self, s32 area) {
    return &self->groups[area];
}

void AppendActorToAreaList(GroupList<ItemGroup59>* self, ItemGroup59* actor) {
    InsertActorAreaLinkAfter(actor, self->tail.prev);
}

void AppendActorToTypeList(GroupList<ItemGroup14>* self, ItemGroup14* actor) {
    InsertActorTypeLinkAfter(actor, self->tail.prev);
}

void InsertActorAfter(GroupList<ItemGroup>*, ListNode<ItemGroup>* after, ItemGroup* actor) {
    InsertActorIdLinkAfter(actor, after);
}

s32 SendActorMessage(ItemMessage* message) {
    if (message->target != -1) {
        return SendMessageToActor(message, message->target);
    }
    if (message->type != -1) {
        return SendMessageToActorType(message, message->type);
    }
    if (message->area != -1) {
        return SendMessageToActorArea(message, message->area);
    }
    if (message->room != 0) {
        return SendMessageToNearbyActors(message, message->room, &message->position, message->radius);
    }
    return 4;
}

s32 HandleTimerActorMessage(TimerActor* self, ItemMessage* message) {
    if (message->kind == 0x1C) {
        self->target = message->sender;
        self->deadline = ReadFrameCount() + 30;
        return 0;
    }
    return 3;
}

s32 GetAnimalItemReaction(const ItemInfo* const* self, s32 animal) {
    s32 shift = animal * 3;
    return (((*self)->field20 & (7U << shift)) >> shift) & 7;
}

s32 GetToolSkillGainPercent(s32 tool) {
    switch (tool) {
    case 0x4E1:
        return 120;
    case 0x4E2:
        return 150;
    case 0x4E8:
        return 120;
    case 0x4E9:
        return 150;
    default:
        return 100;
    }
}

s32 IsMilkItem(s32 item, u8 includeOtherMilk) {
    if (static_cast<u32>(item - 7) <= 14U || item == 22) {
        return 1;
    }
    if (includeOtherMilk) {
        if (static_cast<u32>(item - 23) <= 1U || item == 6) {
            return 1;
        }
    }
    return 0;
}

s32 GetUpgradedToolId(s32 tool) {
    switch (tool) {
    case 0x4EE:
        return 0x4F1;
    case 0x4FC:
        return 0x4FD;
    case 0x4E6:
        return 0x4EA;
    case 0x4E7:
        return 0x4EB;
    case 0x4DF:
        return 0x4E3;
    case 0x4E0:
        return 0x4E4;
    case 0x4F8:
        return 0x4F9;
    case 0x4F6:
        return 0x4F7;
    case 0x4ED:
        tool = 0x4F0;
        /* fallthrough */
    case 0x4E1:
    case 0x4E2:
    case 0x4E3:
    case 0x4E4:
    case 0x4E5:
    case 0x4E8:
    case 0x4E9:
    case 0x4EA:
    case 0x4EB:
    case 0x4EC:
    case 0x4EF:
    case 0x4F0:
    case 0x4F1:
    case 0x4F2:
    case 0x4F3:
    case 0x4F4:
    case 0x4F5:
    case 0x4F7:
    case 0x4F9:
    case 0x4FA:
    case 0x4FB:
        return tool;
    default:
        return tool;
    }
}

s32 GetBaseToolId(s32 tool) {
    switch (tool) {
    case 0x4F1:
        return 0x4EE;
    case 0x4FD:
        return 0x4FC;
    case 0x4EA:
        return 0x4E6;
    case 0x4EB:
        return 0x4E7;
    case 0x4E3:
        return 0x4DF;
    case 0x4E4:
        return 0x4E0;
    case 0x4F9:
        return 0x4F8;
    case 0x4F7:
        return 0x4F6;
    case 0x4F0:
        tool = 0x4ED;
        /* fallthrough */
    case 0x4E5:
    case 0x4E6:
    case 0x4E7:
    case 0x4E8:
    case 0x4E9:
    case 0x4EC:
    case 0x4ED:
    case 0x4EE:
    case 0x4EF:
    case 0x4F2:
    case 0x4F3:
    case 0x4F4:
    case 0x4F5:
    case 0x4F6:
    case 0x4F8:
    case 0x4FA:
    case 0x4FB:
    case 0x4FC:
        return tool;
    default:
        return tool;
    }
}

u8 IsGameTimeUnset(const GameTime* self) {
    return self->ticks == 0xFFFFFFFFU;
}

GameTime* CopyCurrentGameTime(GameTime* self) {
    self->ticks = gClock->ticks;
    return self;
}

void SetWeatherImmediately(Weather* self, s32 state) {
    self->previous = state;
    self->state = state;
    UnsetGameTime(&self->firstChangeTime);
    UnsetGameTime(&self->secondChangeTime);
    UnsetGameTime(&self->transitionEnd);
}

s32 GetRegionalWeatherForecast(const Weather* self, s32 region) {
    if (region == 0) {
        return self->firstForecast;
    }
    return self->secondForecast;
}

Weather* MarkWeatherForecastViewed(Weather* self, s32 region) {
    if (region == 0) {
        self->firstViewed = true;
        return self;
    }
    self->secondViewed = true;
    return self;
}

s32 GetFirstForecastState(const Weather*, u32 forecast) {
    switch (forecast) {
    default:
        return 0;
    case 1:
    case 7:
    case 8:
        return 1;
    case 2:
    case 9:
    case 10:
    case 11:
        return 2;
    case 3:
    case 12:
    case 13:
    case 16:
        return 3;
    case 4:
    case 14:
    case 15:
        return 4;
    case 5:
    case 17:
        return 5;
    }
}

s32 GetSecondForecastState(const Weather*, u32 forecast) {
    switch (forecast) {
    default:
        return 0;
    case 1:
    case 6:
    case 9:
        return 1;
    case 2:
    case 8:
    case 12:
    case 15:
        return 2;
    case 3:
    case 10:
    case 14:
    case 17:
        return 3;
    case 4:
    case 11:
    case 13:
        return 4;
    case 5:
    case 16:
        return 5;
    }
}

s32 GetItemModelSize() {
    return GetGplInstanceSize(lbl_803469C8);
}

void PlaceItemModel(GplInstance** out, void* storage) {
    PlaceGplInstanceWithTextures(out, NULL, 0, lbl_803469C8, storage);
}

void BindMapObjectPalette(MapObjects* self) {
    TexturePalette*& palette = Field<TexturePalette*>(self, 0x68);
    palette = GetMapObjectPalette();
    BindGplTexturePalette(mapObjectGpl, palette);
    SetMapLampPalette(mapLampTask, palette);
    ApplyMapLampMaterials(mapLampTask);
}

s32 DrawMapObstaclePass(MapMainPass* self) {
    DrawMapObstacleTree(self, self->tree);
    return 0;
}

s32 DrawMapBillboardPass(MapOverlayPass* self) {
    DrawMapBillboardTree(self, self->tree);
    return 0;
}

void LoadWorldMapCharacterVariants() {
    LoadAlternateCharacterModel(5, 0xA);
    LoadAlternateCharacterModel(0x14, 9);
    LoadMotionSlot(0x22, 0);
    LoadMotionSlot(0x1D, 0);
    AcquireResidentModelSlot(gResidentManager, 5, 0xA);
    AcquireResidentModelSlot(gResidentManager, 0x14, 9);
}

void ReleaseWorldMapCharacterVariants() {
    ReleaseResidentModelVariants(gResidentManager);
    ReleaseMotionSlot(0x22);
    ReleaseMotionSlot(0x1D);
    ReleaseAlternateCharacterModels();
}

void AppendInteractableActor(IntrusiveList<InteractableActor>* self, ListNode<InteractableActor>* actor) {
    InsertInteractableActorAfter(actor, self->tail.prev);
}

s32 BeginMapParticleUpdate(MapParticle* self) {
    UpdateMapParticleWind(self);
    RegisterUpdateTask(*gTasksAlias, self, 0x1000);
    return 0;
}

s32 DrawMapParticles(MapParticle* self) {
    void* manager = gParticleManager;
    DrawParticleSystem(manager, GetCameraView(gCameraAlias), self->mask);
    return 0;
}

WindParticle* ConstructWindParticle(WindParticle* self) {
    ConstructParticleHandle(&self->handle, NULL);
    return self;
}
}
