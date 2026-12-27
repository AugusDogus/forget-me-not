#include "game/states/MapItemStates.h"
#include "game/Directions.h"
#ifdef AWL_HOST
#include "game/MapItemEntity.h"
#endif

typedef MapItemStates Owner;

StateEntry<MapItemStates, 5> mapItemStatesTable0[] = {
    {&Owner::fn_80008500, {&Owner::fn_80008504, &Owner::CheckMapItemExpiry, &Owner::fn_80009274, &Owner::HandleMapItemInteraction}},
    {&Owner::fn_8000847C, {&Owner::UpdateMapItemMotion, &Owner::CheckMapItemLanding, &Owner::fn_80009274, &Owner::fn_800083A4}},
    {&Owner::BeginMapItemBlink, {&Owner::UpdateMapItemBlink, &Owner::fn_80008618, &Owner::fn_80009274, &Owner::HandleMapItemInteraction}},
    {&Owner::fn_8000861C, {&Owner::fn_80008620, &Owner::fn_80008628, &Owner::fn_80009274, &Owner::FinishMapItemRemoval}},
    {&Owner::fn_8000862C, {&Owner::fn_80008630, &Owner::fn_80008638, &Owner::fn_8000863C, &Owner::AwaitMapItemDialogueTrigger}},
    {&Owner::OpenMapItemDialogue, {&Owner::fn_800086A0, &Owner::fn_800086A8, &Owner::FinishMapItemDialogue, &Owner::HandleMapItemInteraction}},
};

StateEntry<MapItemStates, 5> mapItemStatesTable1[] = {
    {&Owner::fn_80008F88, {&Owner::fn_80008F8C, &Owner::fn_80008F90, &Owner::fn_80009278, &Owner::HandleMapDropInteraction}},
    {&Owner::fn_80008F94, {&Owner::fn_80008F98, &Owner::fn_80008F9C, &Owner::fn_80009278, &Owner::FinishMapDropRemoval}},
    {&Owner::fn_80008FA0, {&Owner::fn_80008FA4, &Owner::fn_80008FA8, &Owner::fn_80008FAC, &Owner::AwaitMapDropDialogueTrigger}},
    {&Owner::OpenMapDropDialogue, {&Owner::fn_80009010, &Owner::fn_80009014, &Owner::FinishMapDropDialogue, &Owner::HandleMapDropInteraction}},
};

struct ItemMessage {
    s32 sender;
    s32 kind;
    void* data;
    s32 item;
    s32 target;
    s32 group;
    s32 field18;
    s32 field1C;
    Vec position;
    f32 radius;

    ItemMessage(s32 target, s32 kind, s32 item, s32 sender)
        : sender(sender), kind(kind), data(NULL), item(item), target(target), group(-1),
          field18(-1), field1C(0), position(origin), radius(0.0f) {}

    virtual ~ItemMessage() {}
};

extern "C" s32 SendActorMessage(ItemMessage*);

s32 MapItemStates::HandleMapItemInteraction(StateEvent* __restrict event) {
    switch (event->kind) {
    case 3:
        {
#ifdef AWL_HOST
            ItemMessage reply(event->field00, 29, static_cast<MapItemEntity*>(this)->data->id, id);
#else
            s32 item = data->id;
            ItemMessage reply(event->field00, 29, item, handle->id);
#endif
            SendActorMessage(&reply);
        }
        state = 3;
        (this->*mapItemStatesTable0[3].enter)();
        return 0;
    case 10:
        state = 4;
        (this->*mapItemStatesTable0[4].enter)();
        return 0;
    }
    return 3;
}

s32 MapItemStates::HandleMapDropInteraction(StateEvent* __restrict event) {
    switch (event->kind) {
    case 3:
        {
#ifdef AWL_HOST
            ItemMessage reply(event->field00, 29, static_cast<StoredItem*>(this)->data->id, id);
#else
            s32 item = data->id;
            ItemMessage reply(event->field00, 29, item, handle->id);
#endif
            SendActorMessage(&reply);
        }
        state = 1;
        (this->*mapItemStatesTable1[1].enter)();
        return 0;
    case 10:
        state = 2;
        (this->*mapItemStatesTable1[2].enter)();
        return 0;
    }
    return 3;
}
