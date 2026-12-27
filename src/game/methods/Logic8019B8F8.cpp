#include "game/List.h"
#include "game/Screen.h"

#ifdef AWL_HOST
#include "game/SkyTasks.h"
#include "sdk/gx_display.h"
typedef SkySample ScreenRequest;
typedef Screen::Queue ScreenQueue;
#else
struct ScreenRequest : ListNode<ScreenRequest> {
    ScreenRequest();
    virtual ~ScreenRequest();
    virtual void Process() = 0;
    u16 x;
    u16 y;
    bool processed;
};

struct ScreenQueue {
    virtual ~ScreenQueue();
    IntrusiveList<ScreenRequest> requests;
};
#endif

struct RequestCursor {
    ListNode<ScreenRequest>* link;
};

extern "C" void ProcessScreenQueue(Screen::Queue* storage) {
    ScreenQueue* queue = reinterpret_cast<ScreenQueue*>(storage);
    ScreenRequest* request;
    GXRenderModeObj* mode = gScreen->mode;
#ifdef AWL_HOST
    u16 width = awl::gx::display().width;
#else
    u16 width = mode->fbWidth;
#endif
    u16 height = mode->efbHeight;
    IntrusiveList<ScreenRequest>& list = queue->requests;
    RequestCursor it = {list.head.next};
    while (it.link != &list.tail) {
        request = it.link->value;
#ifdef AWL_HOST
        bool visible = request->x < width && request->y < height;
        if (visible) request->Read();
        request->ready = visible;
#else
        if (request->x < width && request->y < height) {
            request->Process();
            request->processed = true;
        } else {
            request->processed = false;
        }
#endif
        it.link = it.link->next;
    }
    queue->requests.ClearLinks();
}
