#ifdef AWL_HOST
#include "game/ItemGroups.h"
#else
#include "game/FieldActor.h"
#endif

extern "C" {
ItemGroup* FindActorLinkById(IntrusiveList<ItemGroup>*, s32);
extern IntrusiveList<ItemGroup>* lbl_80349230;

s32 SendMessageToActor(ItemMessage* message, s32 actorId) {
#ifdef AWL_HOST
    ItemGroup* actor = FindActorLinkById(&gItemGroups->root.all, actorId);
#else
    ItemGroup* actor = FindActorLinkById(lbl_80349230, actorId);
#endif
    return actor->Receive(message);
}
}
