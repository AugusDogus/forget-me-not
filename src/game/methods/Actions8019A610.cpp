#include "game/Field.h"
#include "game/Screen.h"
#include "game/SkyTasks.h"

extern "C" {
void AppendScreenRequest(IntrusiveList<SkySample>*, ListNode<SkySample>*);

void QueueScreenSyncWork(Screen::Queue* queue, SkySample* sample) {
#ifdef AWL_HOST
    queue->requests.Append(sample);
#else
    AppendScreenRequest(&Field<IntrusiveList<SkySample> >(queue, 4), sample);
#endif
}
}
