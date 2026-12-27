#include "game/FieldActor.h"

extern "C" {
ItemGroup* FindActorLinkById(IntrusiveList<ItemGroup>*, s32);
extern IntrusiveList<ItemGroup>* lbl_80349230;

s32 SendMessageToActor(ItemMessage* message, s32 actorId) {
    ItemGroup* actor = FindActorLinkById(lbl_80349230, actorId);
    return actor->Receive(message);
}
}
