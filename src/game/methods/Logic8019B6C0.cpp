#include "game/List.h"
#include "game/Screen.h"

#ifdef AWL_HOST
#include "game/SkyTasks.h"

SkySample::SkySample() : ListNode<SkySample>(this), ready(false) {}

SkySample::~SkySample() {
    Detach();
}
#else
struct ScreenRequest : ListNode<ScreenRequest> {
    ScreenRequest();
    virtual ~ScreenRequest();
    virtual void Process() = 0;
    u16 x;
    u16 y;
    bool processed;
};

ScreenRequest::ScreenRequest() : ListNode<ScreenRequest>(this), processed(false) {}

ScreenRequest::~ScreenRequest() {
    Detach();
}

struct ScreenQueue {
    virtual ~ScreenQueue();
    IntrusiveList<ScreenRequest> requests;
};

ScreenQueue::~ScreenQueue() {}
#endif
