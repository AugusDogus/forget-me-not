#include "game/List.h"
#include "game/Screen.h"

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
