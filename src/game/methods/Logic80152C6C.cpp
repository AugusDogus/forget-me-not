#include "game/Camera.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/WildPlant.h"

#ifdef AWL_HOST
#include "game/FieldActor.inl"
#include "game/FieldEvent.h"
#include "game/MessagePlayer.h"
#include "game/ObjectPool.h"

struct ItemMessage : FieldEvent {
    ItemMessage(s32 target, s32 kind, s32 sender, const void* value)
        : FieldEvent(target, kind, sender, value) {}
};

struct PlantMessage : ItemMessage {
    PlantMessage(s32 target, s32 kind, s32 sender, s32 reward)
        : ItemMessage(target, kind, sender, NULL) {
        item = reward;
    }
};
typedef ConversationWindow PlantDialog;
extern ObjectPool wildPlantPool;
#else
struct PlantMessage {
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

    PlantMessage(s32 target, s32 kind, s32 sender, s32 item)
        : sender(sender), kind(kind), data(NULL), item(item), target(target), type(-1),
          area(-1), room(0), position(origin), radius(0.0f) {}

    virtual ~PlantMessage() {}
};

struct PlantDialog {
    u8 data[0x48];
    s32 status;
};
#endif

extern "C" {
#ifndef AWL_HOST
extern u8 lbl_802FC618[];
#endif
extern PlantDialog* gDialogTask;

// Item awarded and days until regrowth, indexed by wild plant type.
extern const s32 wildPlantItems[WildPlantManager::ModelCount] = {
    1075, 1076, 1077, 1078, 1079, 1080, 1081, 1082,
    1083, 1084, 1085, 1086, 1087, 1088, 1089, 1315,
};
extern const s8 wildPlantDays[WildPlantManager::ModelCount] = {
    1, 1, 2, 3, 1, 2, 3, 2, 2, 2, 2, 2, 4, 4, 2, 1,
};

#ifdef AWL_HOST
void SetDialogueArgument(PlantDialog*, s32, u32);
s32 SendActorMessage(ItemMessage*);
#else
void FreeRingBufferSlot(void*, void*);
void* SetDialogueArgument(PlantDialog*, s32, s32);
s32 SendActorMessage(PlantMessage*);
#endif
void PSMTXTrans(Mtx, f32, f32, f32);
MtxPtr GetCameraView(Camera*);
bool TryOpenDialogueWindow(PlantDialog*, s32, s32, u32, s32, s32, u8, void (*)(u32));
}

#ifdef AWL_HOST
inline void WildPlant::operator delete(void* ptr) {
    FreeRingBufferSlot(&wildPlantPool, static_cast<u8*>(ptr));
}
#else
inline EventTarget::~EventTarget() {}
inline ActorId::ActorId() : id(-1), type(-1), group(-1) {}
inline ActorId::~ActorId() {}

inline void WildPlant::operator delete(void* ptr) {
    FreeRingBufferSlot(lbl_802FC618, ptr);
}
#endif

WildPlant::WildPlant(s32 plantType, s32 actor, WildPlantData* data)
    : PositionedActor(actor, 2, 0), ListNode<WildPlant>(this), plantType(plantType), model(NULL),
      matrix(NULL), data(data) {
#ifdef AWL_HOST
    state = 0;
    SetLocation(data->value <= 0 ? 1 : 0, &position);
#else
    RoomLink& link = *this;
    Vec* current = &link.position;
    link.SetLocation(this->data->regrowthDays <= 0 ? 1 : 0, current);
#endif
}

WildPlant::~WildPlant() {}

s32 WildPlant::EndUpdate(u32) {
    switch (state) {
    case 2:
#ifdef AWL_HOST
        if (gDialogTask->dialog.status == DialogContents::Idle) {
#else
        if (gDialogTask->status == 0) {
#endif
            {
                PlantMessage event(1, 28, id, 0);
                SendActorMessage(&event);
            }
            state = 0;
        }
        break;
    }
    return 0;
}

s32 WildPlant::Draw(u32) {
    if (model != NULL) {
        Mtx translation;
        MtxPtr transform;
        if (matrix == NULL) {
            Vec point = position;
            PSMTXTrans(translation, point.x, point.y, point.z);
            transform = translation;
        } else {
            transform = matrix;
        }
        model->SetMatrix(transform);
        model->Draw(GetCameraView(gCamera), 0);
    }
    return 0;
}

#ifdef AWL_HOST
s32 WildPlant::Receive(ItemMessage* event) {
    const ItemMessage& message = *event;
#else
s32 WildPlant::Handle(const PlantMessage& message) {
#endif
    switch (message.kind) {
    case 10: {
        state = 1;
        PlantDialog* dialog = gDialogTask;
        s32 line;
        switch (plantType) {
        case 7:
        case 8:
        case 9:
        case 10:
            line = 0x1D4;
            break;
        default:
            line = 0x1D5;
            break;
        }
        SetDialogueArgument(dialog, 0, wildPlantItems[plantType]);
        TryOpenDialogueWindow(dialog, 1, 0x33, line, -1, 0x70, 0, NULL);
        return 0;
    }
    case 3: {
        state = 3;
        PlantMessage reply(message.sender, 29, id, wildPlantItems[plantType]);
        SendActorMessage(&reply);
        return 0;
    }
    case 28:
        switch (state) {
        case 1:
            state = 2;
            return 0;
        case 3:
            state = 0;
            SetLocation(0, &position);
#ifdef AWL_HOST
            data->value = wildPlantDays[plantType];
#else
            data->regrowthDays = wildPlantDays[plantType];
#endif
            return 1;
        }
        break;
    }
    return 3;
}

WildPlantManager::WildPlantManager()
    : Singleton<WildPlantManager, &gWildPlantManager>(this), nextId(FirstId), resource(NULL) {
    for (s32 i = 0; i < ModelCount; ++i) {
        models[i] = NULL;
    }
}
