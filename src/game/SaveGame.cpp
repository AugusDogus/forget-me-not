#include "game/SaveGame.h"
#include "game/RoomActors.h"
#include "dolphin/os.h"

SaveGame::SaveGame()
    : Singleton<SaveGame, &gSaveGame>(this), field27E40(1000), field27E46(1000), spouse(-1),
      facility0(false), facility1(false), facility2(false), facility3(false), flag299A8(false),
      flag299A9(false), petFoodAvailable(false), flag299AB(false), flag299AC(true), flag299AD(false),
      flag299AE(false), calfAreaActive(false), calfFeedPending(false), linkPeerId(0), claimedLinkFlags(0),
      linkPoints(0), flags(0), rumbleEnabled(false), flag29A01(true), field29A04(1), dogId(-1),
      catId(-1), pendingDishes(10), dialogueCounter(10) {
#ifdef AWL_HOST
    petFoodItem = NoItem;
#endif
    for (u32 i = 0; i < 4; ++i) {
        counts[i] = 0;
    }
    for (u32 i = 0; i < 65; ++i) {
        positions[i].x = origin.x;
        positions[i].y = origin.y;
        positions[i].z = origin.z;
        directions[i].x = unitZ.x;
        directions[i].y = unitZ.y;
        directions[i].z = unitZ.z;
        rooms[i] = 0;
    }
    for (u32 i = 0; i < 33; ++i) {
        residents[i].AssignProfile(RoomActors::ActorId(i + 1));
    }
    for (u32 i = 0; i < 64; ++i) {
        savedFlags[i].value = false;
    }
    for (u32 i = 0; i < 3; ++i) {
        SetPartnerAffectionSlot(&partnerAffection[i], i);
    }
    seed = (OSGetTick() & ~1u) + 1;
}

s32 SaveGame::BeginUpdate(u32 events) {
    if (!(events & 0x600) && (events & 0x800)) {
        return 0;
    }
    if (events & 8) {
        AdvanceSeedMaker(&seedMaker);
    }
    queue.Update();
    if (events & 4) {
        ConsumeCoopFeed(&coopFeed);
    }
    if (IsEggIncubationDue(&incubator)) {
        EventFlags& flags = eventFlags;
        flags.story[0x24].Set();
    }
    return 0;
}
