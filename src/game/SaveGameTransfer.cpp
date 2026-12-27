#include "game/SaveGame.h"
#include "game/GameTime.h"
#include "game/MapItemActor.h"
#include "game/SaveDataManager.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/StoredMapItem.h"
#include "sdk/save.h"

DogMotionRecord& AwlSavedDogMotion() { return gSaveGame->dogMotion; }
#else
struct StoredMapItem {
    s32 id, room;
    Vec position, rotation;
    GameTime expiry;
};

struct StoredDrop {
    s32 id, room;
    Vec position;
    u32 stamp;
};

#endif

#ifdef AWL_HOST
#include "game/MapItemEntity.h"
#else
struct GplInstance;

struct MapItemEntity : MapItemActor, TaskLinks {
    StoredMapItem* data;
    s32 state;
    s32 blinkFrames;
    u8 motion[0x34];
    GplInstance* model;
    bool hidden;
};

struct StoredItem : MapItemActor, TaskLinks {
    StoredDrop* data;
    s32 state;
    GplInstance* model;
};
#endif

static inline void TransferTime(SaveStream* stream, GameTime& time) {
    stream->TransferInt(reinterpret_cast<s32*>(&time.ticks));
}

extern "C" {
void ReleaseMapItemRecord(MapItemDataManager*, StoredMapItem*);
void ReleaseMapDropRecord(MapItemDataManager*, StoredDrop*);

s32 FinishMapItemRemoval(MapItemEntity* item, const StateEvent* event) {
    if (event->kind != 28) {
        return 3;
    }
    ReleaseMapItemRecord(&gSaveGame->mapItems, item->data);
    delete item;
    return 1;
}

s32 UpdateMapItemBlink(MapItemEntity* item, StateEvent*) {
    --item->blinkFrames;
    if (item->blinkFrames & 1) {
        item->hidden = true;
    } else {
        item->hidden = false;
    }
    if (item->blinkFrames <= 0) {
        ReleaseMapItemRecord(&gSaveGame->mapItems, item->data);
        delete item;
        return 1;
    }
    return 0;
}

s32 FinishMapDropRemoval(StoredItem* drop, const StateEvent* event) {
    if (event->kind != 28) {
        return 3;
    }
    ReleaseMapDropRecord(&gSaveGame->mapItems, drop->data);
    delete drop;
    return 1;
}

void TransferMapItemRecord(StoredMapItem* item, SaveStream* stream) {
    stream->Transfer(&item->id, sizeof(item->id));
    stream->Transfer(&item->room, sizeof(item->room));
    stream->Transfer(&item->position, sizeof(item->position));
    stream->Transfer(&item->rotation, sizeof(item->rotation));
#ifdef AWL_HOST
    AwlTransferGameTime(stream, item->expiry);
#else
    stream->Transfer(&item->expiry, sizeof(item->expiry));
#endif
}

void TransferMapDropRecord(StoredDrop* drop, SaveStream* stream) {
    stream->Transfer(&drop->id, sizeof(drop->id));
    stream->Transfer(&drop->room, sizeof(drop->room));
    stream->Transfer(&drop->position, sizeof(drop->position));
    stream->Transfer(&drop->stamp, sizeof(drop->stamp));
}

}

void SaveGame::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(&field27E40.value, sizeof(field27E40.value));
    stream->Transfer(&field27E46.value, sizeof(field27E46.value));
    stream->Transfer(counts, sizeof(counts));
    stream->Transfer(&spouse, sizeof(spouse));
    stream->Transfer(&facility0, sizeof(facility0));
    stream->Transfer(&facility1, sizeof(facility1));
    stream->Transfer(&facility2, sizeof(facility2));
    stream->Transfer(&facility3, sizeof(facility3));
    stream->Transfer(&flag299A8, sizeof(flag299A8));
    stream->Transfer(&flag299A9, sizeof(flag299A9));
    stream->Transfer(&petFoodAvailable, sizeof(petFoodAvailable));
    stream->Transfer(&flag299AB, sizeof(flag299AB));
    stream->Transfer(&flag299AC, sizeof(flag299AC));
    stream->Transfer(&flag299AD, sizeof(flag299AD));
    stream->Transfer(&flag299AE, sizeof(flag299AE));
    stream->Transfer(&calfAreaActive, sizeof(calfAreaActive));
    stream->Transfer(&calfFeedPending, sizeof(calfFeedPending));

    TransferTime(stream, first);
    TransferTime(stream, second);
    TransferTime(stream, third);
    TransferTime(stream, fourth);
    TransferTime(stream, fifth);
    TransferTime(stream, sixth);
    TransferTime(stream, seventh);

    stream->Transfer(&seed, sizeof(seed));
    stream->Transfer(&linkPeerId, sizeof(linkPeerId));
    stream->Transfer(&claimedLinkFlags, sizeof(claimedLinkFlags));
    stream->Transfer(&linkPoints, sizeof(linkPoints));
    stream->Transfer(&flags, sizeof(flags));
    stream->Transfer(&rumbleEnabled, sizeof(rumbleEnabled));
    stream->Transfer(&flag29A01, sizeof(flag29A01));
    stream->Transfer(&field29A04, sizeof(field29A04));
    stream->Transfer(&dogId, sizeof(dogId));
    stream->Transfer(&catId, sizeof(catId));
    stream->Transfer(&petFoodItem, sizeof(petFoodItem));
    stream->Transfer(&pendingDishes.value, sizeof(pendingDishes.value));
    stream->Transfer(&dialogueCounter.value, sizeof(dialogueCounter.value));
    stream->Transfer(positions, sizeof(positions));
    stream->Transfer(directions, sizeof(directions));
    stream->Transfer(rooms, sizeof(rooms));
}

void SavedFlag::Transfer(void* out) {
    static_cast<SaveStream*>(out)->Transfer(&value, sizeof(value));
}
