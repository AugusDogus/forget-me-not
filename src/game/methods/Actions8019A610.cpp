#include "game/Field.h"
#include "game/Screen.h"
#include "game/SkyTasks.h"

extern "C" {
void AppendScreenRequest(IntrusiveList<SkySample>*, ListNode<SkySample>*);

void QueueScreenSyncWork(Screen::Queue* queue, SkySample* sample) {
    AppendScreenRequest(&Field<IntrusiveList<SkySample> >(queue, 4), sample);
}
}
