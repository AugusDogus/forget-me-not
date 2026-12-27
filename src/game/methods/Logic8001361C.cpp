#include "game/SaveGame.h"

static inline Rucksack& Bag(SaveGame* save) {
    return save->rucksack;
}

static inline ItemBox& Shelf(SaveGame* save) {
    return save->shelf;
}

static inline EventFlags& Events(SaveGame* save) {
    return save->eventFlags;
}

static inline void ClearGreeting(EventFlags& flags, u32 index) {
    flags.greetings.Set(index, false);
}

static inline void MarkChapterGreeting(EventFlags& flags) {
    flags.greetings.Set(2);
}

extern "C" {
extern s32 lbl_803469DC;
AnimalRecord* CreateCowRecord(AnimalData*, s32, s32, s32);
void InitializeStarterCowMilk(AnimalRecord*);
void AssignBarnStall(FeedBarn*, u32 slot, s32 animal);
#ifndef AWL_HOST
void ActivateToolRackItem(SavedTools*, s32 item);
#endif
const Vec* GetBarnStallPlacement(FeedBarn*, u32);
const Vec* GetBarnStallFacing(FeedBarn*, u32);

void InitializeFirstChapterSave() {
    SaveGame* save = gSaveGame;
    AnimalRecord* animal = CreateCowRecord(&save->animals, 1, -1, 6);
    InitializeStarterCowMilk(animal);
    s32 id = animal->id;
    AssignBarnStall(&save->barn, id - 49, id);

    const Vec* position = GetBarnStallPlacement(&save->barn, 0);
    save->rooms[49] = 7;
    save->positions[49] = *position;
    save->directions[49] = *GetBarnStallFacing(&save->barn, 0);

    save->rucksack.Change(0x4F6, 1);
#ifdef AWL_HOST
    save->toolRack.ActivateItem(0x4DE);
    save->toolRack.ActivateItem(0x4E5);
    save->toolRack.ActivateItem(0x4EC);
#else
    ActivateToolRackItem(&save->toolRack, 0x4DE);
    ActivateToolRackItem(&save->toolRack, 0x4E5);
    ActivateToolRackItem(&save->toolRack, 0x4EC);
#endif
    save->shelf.Change(FirstSeed, 2, -1);
    save->shelf.Change(0x51B, 1, -1);
    save->field27E40.Set(lbl_803469DC);
    save->money.amount.Set(3000);
    for (u32 i = 0; i < 49; ++i) {
        ClearGreeting(Events(save), i);
    }
    MarkChapterGreeting(save->eventFlags);
}

void InitializeSecondChapterSave() {
    SaveGame* save = gSaveGame;
    s32 spouse;
    switch (save->eventFlags.counters[EventFlags::SpouseChoice]) {
    case 1:
    default:
        spouse = 4;
        break;
    case 2:
        spouse = 3;
        break;
    case 3:
        spouse = 2;
        break;
    }
    save->spouse = spouse;
    save->collectionBox.Change(0x466, 1, -1);

    ItemBox& shelf = Shelf(save);
    Rucksack& rucksack = Bag(save);
    if (save->player.item == 0x51F) {
        save->player.item = NoItem;
    } else if (shelf.HasItem(0x51F)) {
        shelf.Change(0x51F, -1, -1);
    } else if (rucksack.HasItem(0x51F)) {
        rucksack.Change(0x51F, -1);
    }
    MarkChapterGreeting(save->eventFlags);
}

void InitializeThirdChapterSave() {
    MarkChapterGreeting(gSaveGame->eventFlags);
}

void InitializeFourthChapterSave() {
    MarkChapterGreeting(gSaveGame->eventFlags);
}

void InitializeFifthChapterSave() {
    MarkChapterGreeting(gSaveGame->eventFlags);
}

void InitializeSixthChapterSave() {
    MarkChapterGreeting(gSaveGame->eventFlags);
}

void (*chapterInitializers[])() = {
    InitializeFirstChapterSave, InitializeSecondChapterSave, InitializeThirdChapterSave, InitializeFourthChapterSave, InitializeFifthChapterSave, InitializeSixthChapterSave,
};
}
