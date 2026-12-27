#include "game/SaveGame.h"
#include "game/SaveDataManager.h"
#include "game/Wind.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/RoomActors.h"
#include "wlp1/SaveSlot.h"

static inline SaveStream* Stream(SaveDataManager* manager) {
    return manager;
}

extern "C" {
extern const s8 lbl_2_rodata_17BC[];
GrassRecord* GetGrassPatchRecord(SaveGame*, u32);
CropSave* GetSavedCropRecord(SaveGame*, u32);
void TransferSavedReportTotal(SaveDataManager*);

void TransferGameSaveSections(SaveDataManager* manager, SaveStream::Mode mode) {
    SaveGame* save = gSaveGame;
    manager->mode = mode;
    if (mode == SaveStream::Measure) {
        manager->size = sizeof(SaveSlot::Header);
    }

    save->Transfer(Stream(manager));
    save->player.Transfer(Stream(manager));
    save->barn.Transfer(Stream(manager));
#ifdef AWL_HOST
    if (manager->mode == SaveStream::Rejected) return;
#endif
    save->coopFeed.Transfer(Stream(manager));
    save->incubator.Transfer(Stream(manager));
    for (u32 i = 0; i < 572; ++i) {
        GetGrassPatchRecord(save, i)->Transfer(Stream(manager));
    }
    for (u32 i = 0; i < 210; ++i) {
        GetSavedCropRecord(save, i)->Transfer(Stream(manager));
    }
    for (u32 i = 0; i < 33; ++i) {
        reinterpret_cast<ResidentRecord*>(SavedResident(save, lbl_2_rodata_17BC[i]))
            ->Transfer(Stream(manager));
    }
    save->childStats.Transfer(Stream(manager));
    for (u32 i = 0; i < 3; ++i) {
        SerializePartnerAffection(&save->partnerAffection[i], Stream(manager));
    }
    save->mapItems.Transfer(Stream(manager));
#ifdef AWL_HOST
    if (manager->mode == SaveStream::Rejected) return;
#endif
    save->animals.Transfer(Stream(manager));
#ifdef AWL_HOST
    if (manager->mode == SaveStream::Rejected) return;
#endif
    save->queue.Transfer(Stream(manager));
    for (u32 i = 0; i < 64; ++i) {
        save->savedFlags[i].Transfer(Stream(manager));
    }
    save->eventFlags.Serialize(Stream(manager));
    save->schedule.Serialize(Stream(manager));

    save->names.Transfer(Stream(manager));
    save->money.Serialize(Stream(manager));
    save->field11A30.Serialize(Stream(manager));
    save->field11A4C.Serialize(Stream(manager));
    save->rucksack.Serialize(Stream(manager));
    save->refrigerator.Serialize(Stream(manager));
    save->foodStock.Serialize(Stream(manager));
    save->shelf.Serialize(Stream(manager));
    save->seedMaker.Serialize(Stream(manager));
    save->toolRack.Serialize(Stream(manager));
    save->ledger.Serialize(Stream(manager));
    save->productStorage.Serialize(Stream(manager));
    save->cropStorage.Serialize(Stream(manager));
    save->orderSelection.Serialize(Stream(manager));
    save->statement.Serialize(Stream(manager));
    save->activeStatement.Serialize(Stream(manager));
    save->digFindBox.Serialize(Stream(manager));
    save->supplies.Serialize(Stream(manager));
    save->collectionBox.Serialize(Stream(manager));
    save->storage.Serialize(Stream(manager));
    save->upgradeOrder.Serialize(Stream(manager));
    save->animalOrders.Serialize(Stream(manager));
    save->orderSchedule.Serialize(Stream(manager));
    save->pendingOrder.Serialize(Stream(manager));
    save->cropLedger.Serialize(Stream(manager));
    save->report.Serialize(Stream(manager));
    save->dishes.Serialize(Stream(manager));
    save->dogMotion.Transfer(Stream(manager));
    save->pet.Serialize(Stream(manager));
    save->calendar.Transfer(Stream(manager));
    save->recordPlayer.Transfer(Stream(manager));
    gWeather->Transfer(Stream(manager));
    Wind::Manager::Instance()->Transfer(Stream(manager));
    TransferSavedReportTotal(manager);
}
}
