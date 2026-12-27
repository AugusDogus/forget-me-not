#include "game/Field.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern void* gOrderManager;
void QueuePendingFacilityUpgrade(void*);
void StageDeferredFarmOrders(void*);

#ifdef AWL_HOST
bool RequestChapterStartEvent(EventManager* event) {
    if (event->state == 2 || event->state == 5) {
        event->state = 0;
        return true;
    }
    return false;
}

bool RequestChapterEndEvent(EventManager* event) {
    if (event->state == 2) {
        QueuePendingFacilityUpgrade(&gSaveGame->upgradeOrder);
        StageDeferredFarmOrders(gOrderManager);
        event->state = 3;
        return true;
    }
    return false;
}
#else
bool RequestChapterStartEvent(void* event) {
    switch (Field<s32>(event, 0x4574)) {
    case 2:
    case 5:
        Field<s32>(event, 0x4574) = 0;
        return true;
    }
    return false;
}

bool RequestChapterEndEvent(void* event) {
    switch (Field<s32>(event, 0x4574)) {
    case 2:
        QueuePendingFacilityUpgrade(gSaveGame + 0x11A84);
        StageDeferredFarmOrders(gOrderManager);
        Field<s32>(event, 0x4574) = 3;
        return true;
    }
    return false;
}
#endif
}

template <> inline void ListNode<DrawTask>::Detach() {
    ListNode* left = prev;
    ListNode* right = next;
    if (left) {
        left->next = right;
    }
    if (right) {
        right->prev = left;
    }
    prev = NULL;
    next = NULL;
    owner = NULL;
}

#include "game/TaskCallbacks.inl"

#ifdef AWL_HOST
#include "game/MoneyPanel.h"
typedef MoneyPanel EventOverlay;
#else
struct EventOverlay {
    EventOverlay();
    ~EventOverlay();
    u8 data[0x5C];
};
#endif

struct EventDraw : DrawTask {
    virtual ~EventDraw();
    virtual s32 Draw(u32);
};

EventDraw::~EventDraw() {}

static EventOverlay overlay;
static EventDraw draw;
