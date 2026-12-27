#ifndef GAME_SAVE_GAME_H
#define GAME_SAVE_GAME_H

#include "game/Affection.h"
#include "game/AnimalCare.h"
#include "game/AnimalData.h"
#include "game/BroadcastSchedule.h"
#include "game/ChildStats.h"
#include "game/CropLedger.h"
#include "game/CropSave.h"
#include "game/Directions.h"
#include "game/DogMotionRecord.h"
#include "game/EventFlags.h"
#include "game/FarmOrders.h"
#include "game/GrassRecord.h"
#include "game/InventorySave.h"
#include "game/ItemBox.h"
#include "game/Ledger.h"
#include "game/LivestockQueue.h"
#include "game/MapItemData.h"
#include "game/Money.h"
#include "game/OrderList.h"
#include "game/PetSave.h"
#include "game/PlayerStatus.h"
#include "game/ProductQueue.h"
#include "game/RecordPlayerSelection.h"
#include "game/ReportRecord.h"
#include "game/ResidentRecord.h"
#include "game/Rucksack.h"
#include "game/SavedNames.h"
#include "game/ScheduleController.h"
#include "game/SeedMaker.h"

struct CalendarState : SaveRecord {
    u8 hour;
    u8 minute;
    u8 second;

    CalendarState() : hour(6), minute(0), second(0) {}

    virtual void Transfer(void*);
};

struct SavedFlag : SaveRecord {
#ifdef AWL_HOST
    s8 value; // Wild plants store signed days until regrowth.
#else
    bool value;
#endif
    SavedFlag();
    virtual ~SavedFlag();
    virtual void Transfer(void*);
};

struct SaveGame;
extern SaveGame* gSaveGame;

struct SaveGame : Task, SaveRecord, Singleton<SaveGame, &gSaveGame> {
    Rucksack rucksack;
    RefrigeratorStorage refrigerator;
    FoodStockBox foodStock;
    ShelfStorage shelf;
    SeedMaker seedMaker;
    SavedTools toolRack;
    Ledger ledger;
    ProductStorage productStorage;
    CropStorage cropStorage;
    OrderSelection orderSelection;
    DailyStatement statement;
    DailyStatement activeStatement;
    DigFindBox digFindBox;
    SupplyStock supplies;
    CollectionBox collectionBox;
    LivestockQueue queue;
    ProductQueue storage;
    Money money;
    Money field11A30;
    Money field11A4C;
    SavedDishes dishes;
    UpgradeOrder upgradeOrder;
    AnimalOrders animalOrders;
    OrderSchedule orderSchedule;
    PendingOrder pendingOrder;
    PlayerStatus player;
    SavedNames names;
    EventFlags eventFlags;
    FeedBarn barn;
    CoopFeed coopFeed;
    EggIncubator incubator;
    ResidentRecord residents[33];
    ChildStats childStats;
    Affection partnerAffection[3];
    CropLedger cropLedger;
    ReportRecord report;
    PetSave pet;
    DogMotionRecord dogMotion;
    GrassRecord grass[572];
    CropSave crops[210];
    CalendarState calendar;
    BroadcastSchedule broadcast;
    RecordPlayerSelection recordPlayer;
    LimitedValue<s16> field27E40;
    LimitedValue<s16> field27E46;
    s16 counts[4];
    s32 spouse;
    MapItemDataManager mapItems;
    AnimalData animals;
    bool facility0;
    bool facility1;
    bool facility2;
    bool facility3;
    bool flag299A8;
    bool flag299A9;
    bool petFoodAvailable;
    bool flag299AB;
    bool flag299AC;
    bool flag299AD;
    bool flag299AE;
    bool calfAreaActive;
    bool calfFeedPending;
    Timestamp first;
    Timestamp second;
    Timestamp third;
    Timestamp fourth;
    Timestamp fifth;
    Timestamp sixth;
    Timestamp seventh;
    u32 seed;
    s32 linkPeerId;
    u32 claimedLinkFlags;
    s32 linkPoints;
    u32 flags;
    bool rumbleEnabled;
    bool flag29A01;
    s32 field29A04;
    ScheduleController schedule;
    s32 dogId;
    s32 catId;
    s32 petFoodItem;
    SavedFlag savedFlags[64];
    LimitedValue<s16> pendingDishes;
    LimitedValue<s16> dialogueCounter;
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];

    SaveGame();
    virtual ~SaveGame();
    virtual s32 BeginUpdate(u32 events);
    virtual void Transfer(void*);
};

#endif
