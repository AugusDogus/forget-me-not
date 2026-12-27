#include "game/InventorySave.h"
#include "dolphin/mtx.h"
#include "game/OrderList.h"
#include "game/SaveDataManager.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
extern "C" {
#else
struct MapMarkerSave {
    u8 data[0x29C78];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};

extern "C" {
extern MapMarkerSave* gSaveGame;
#endif
extern const Vec indoorMapMarkerPositions[];

void GetMapMarkerWorldPosition(Vec* marker, s32 id) {
    switch (gSaveGame->rooms[id]) {
    case 3:
    case 4:
    case 5:
    case 6:
        *marker = indoorMapMarkerPositions[0];
        break;
    case 7:
        *marker = indoorMapMarkerPositions[1];
        break;
    case 8:
        *marker = indoorMapMarkerPositions[2];
        break;
    case 9:
        *marker = indoorMapMarkerPositions[3];
        break;
    case 10:
        *marker = indoorMapMarkerPositions[4];
        break;
    case 11:
        *marker = indoorMapMarkerPositions[5];
        break;
    case 12:
        *marker = indoorMapMarkerPositions[6];
        break;
    case 13:
        *marker = indoorMapMarkerPositions[7];
        break;
    case 14:
        *marker = indoorMapMarkerPositions[8];
        break;
    case 15:
        *marker = indoorMapMarkerPositions[9];
        break;
    case 16:
        *marker = indoorMapMarkerPositions[10];
        break;
    case 17:
        *marker = indoorMapMarkerPositions[11];
        break;
    case 18:
    case 19:
        *marker = indoorMapMarkerPositions[12];
        break;
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
        *marker = indoorMapMarkerPositions[13];
        break;
    case 26:
        *marker = indoorMapMarkerPositions[14];
        break;
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
        *marker = indoorMapMarkerPositions[15];
        break;
    case 33:
    case 34:
        *marker = indoorMapMarkerPositions[16];
        break;
    case 35:
    case 36:
        *marker = indoorMapMarkerPositions[17];
        break;
    case 37:
    case 38:
        *marker = indoorMapMarkerPositions[18];
        break;
    case 39:
        *marker = indoorMapMarkerPositions[19];
        break;
    case 40:
        *marker = indoorMapMarkerPositions[20];
        break;
    case 41:
        *marker = indoorMapMarkerPositions[21];
        break;
    case 42:
        *marker = indoorMapMarkerPositions[22];
        break;
    case 43:
    case 44:
        *marker = indoorMapMarkerPositions[23];
        break;
    case 0:
    case 1:
    case 2:
    default:
        const Vec* position = &gSaveGame->positions[id];
        *marker = *position;
        break;
    }
}
}

SavedDishes::SavedDishes() {
    Clear();
}

SavedDishes::~SavedDishes() {}

void OrderSelection::Serialize(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(slots, sizeof(slots));
    stream->Transfer(&data, sizeof(data));
}

static inline void TransferBulkOrders(BulkOrders* orders, SaveStream* stream) {
    SaveStream::Mode mode = stream->mode;
    stream->Transfer(&orders->purchaseCapacity, sizeof(orders->purchaseCapacity));
    stream->Transfer(&orders->serviceCapacity, sizeof(orders->serviceCapacity));
    stream->Transfer(&orders->saleCapacity, sizeof(orders->saleCapacity));
    if (mode == SaveStream::Read) {
        AllocateBulkOrderStorage(orders, orders->purchaseCapacity, orders->serviceCapacity, orders->saleCapacity);
    }
    stream->Transfer(orders->purchases, orders->purchaseCapacity);
    stream->Transfer(orders->services, orders->serviceCapacity * sizeof(*orders->services));
    stream->Transfer(orders->supplies, sizeof(orders->supplies));
    stream->Transfer(&orders->tools, sizeof(orders->tools));
    stream->Transfer(&orders->flags, sizeof(orders->flags));
    stream->Transfer(orders->sales, orders->saleCapacity * sizeof(*orders->sales));
    stream->Transfer(&orders->purchaseCount, sizeof(orders->purchaseCount));
    stream->Transfer(&orders->serviceCount, sizeof(orders->serviceCount));
    stream->Transfer(&orders->saleCount, sizeof(orders->saleCount));
}

void BulkOrders::Serialize(void* out) {
    TransferBulkOrders(this, static_cast<SaveStream*>(out));
}
