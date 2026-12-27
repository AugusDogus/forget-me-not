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

struct RequestCursor {
    ListNode<ScreenRequest>* link;
};

struct ScreenQueue {
    virtual ~ScreenQueue();
    IntrusiveList<ScreenRequest> requests;
};

extern "C" void ProcessScreenQueue(Screen::Queue* storage) {
    ScreenQueue* queue = reinterpret_cast<ScreenQueue*>(storage);
    ScreenRequest* request;
    GXRenderModeObj* mode = gScreen->mode;
    u16 width = mode->fbWidth;
    u16 height = mode->efbHeight;
    IntrusiveList<ScreenRequest>& list = queue->requests;
    RequestCursor it = {list.head.next};
    while (it.link != &list.tail) {
        request = it.link->value;
        if (request->x < width && request->y < height) {
            request->Process();
            request->processed = true;
        } else {
            request->processed = false;
        }
        it.link = it.link->next;
    }
    queue->requests.ClearLinks();
}
