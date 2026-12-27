#include "game/Field.h"
#include "game/List.h"

extern "C" {
void DrawLeafParticle(void*, void*);

void DrawActiveLeafParticles(void* self) {
    IntrusiveList<void>& list = Field<IntrusiveList<void> >(self, 0x50);
    ListNode<void>* end = &list.tail;
    ListNode<void>* node = list.head.next;
    while (node != end) {
        DrawLeafParticle(self, node->value);
        node = node->next;
    }
}
}
