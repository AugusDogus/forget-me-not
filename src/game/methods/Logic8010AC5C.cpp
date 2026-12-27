#include "game/Field.h"
#include "game/Task.h"

extern "C" {
extern u8* gSaveGame;
extern void* gOrderManager;
void QueuePendingFacilityUpgrade(void*);
void StageDeferredFarmOrders(void*);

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

struct EventOverlay {
    EventOverlay();
    ~EventOverlay();
    u8 data[0x5C];
};

struct EventDraw : DrawTask {
    virtual ~EventDraw();
    virtual s32 Draw(u32);
};

EventDraw::~EventDraw() {}

static EventOverlay overlay;
static EventDraw draw;
