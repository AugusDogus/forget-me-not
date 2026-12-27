#include "game/CharacterProfile.h"
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/Rucksack.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/SaveGame.h"
#include "wlp1/StatusBook.h"

extern "C" ConversationWindow* gDialogTask;

namespace StatusBook {
void Menu::ShowHelp(s32 page) {
    gDialogTask->dialog.kind = 2;
    Queue(0xEB + page, 0, 0);
}

void Menu::OnStart(const MenuRequest& request) { Open(request.type, 0, 0, 0x70); }

void Menu::OnFinish(const s32&) { gDialogTask->dialog.kind = 0; }

extern "C" {
bool IsBarnActorId(s32);
bool IsCoopActorId(s32);

s32 CountAssetsMenuFodder(Menu*) {
    return gSaveGame->rucksack.Quantity(3) + gSaveGame->shelf.Quantity(3) + gSaveGame->field27E40.value;
}

s32 CountAssetsMenuFertilizer(Menu*) {
    return gSaveGame->rucksack.Quantity(1) + gSaveGame->shelf.Quantity(1);
}
#else
extern u8* gSaveGame;
extern void* gDialogTask;

namespace StatusMenu {
struct Record {
    s32 id;
    GameTime time;
};

struct Inventory : VirtualSlots<4, 0x24> {
    virtual s32 Quantity(s32 item) = 0;
};

struct Dialog : VirtualSlots<0, 0xC> {
    virtual void Show(s32 message, s32, s32) = 0;
};

struct Menu {
    u8 data[0x4C];
    Dialog* dialog;
};

extern "C" {
bool IsBarnActorId(s32);
bool IsCoopActorId(s32);
ProfileRecord* FindAnimalRecord(void*, s32);

s32 CountAssetsMenuFodder(Menu*) {
    s32 count = 0;
    count += Field<Rucksack>(gSaveGame, 0x50).Quantity(3);
    count += Field<Inventory>(gSaveGame, 0x14D0).Quantity(3);
    count += Field<s16>(gSaveGame, 0x27E40);
    return count;
}

s32 CountAssetsMenuFertilizer(Menu*) {
    s32 count = 0;
    count += Field<Rucksack>(gSaveGame, 0x50).Quantity(1);
    count += Field<Inventory>(gSaveGame, 0x14D0).Quantity(1);
    return count;
}
#endif

void OrderStatusIdsByTime(Menu*, s32* ids, const Record* entries, s32 count) {
    for (s32 i = 0; i < count; ++i) {
        ids[i] = entries[i].id;
    }
    s32 j;
    for (s32 i = 1; i < count; ++i) {
        for (j = i; j >= 1 && entries[j - 1].time > entries[j].time; --j) {
            s32 id = ids[j];
            ids[j] = ids[j - 1];
            ids[j - 1] = id;
        }
    }
}

s32 GetAnimalStatusIcon(Menu*, s32 id) {
#ifdef AWL_HOST
    AnimalData* records = &gSaveGame->animals;
#else
    void* records = gSaveGame + 0x27E60;
#endif
    s32 icon = 0;
    if (IsBarnActorId(id)) {
        switch (FindAnimalRecord(records, id)->kind) {
        case 0:
        case 1:
            icon = 0x2D;
            break;
        case 2:
        case 3:
            icon = 0x31;
            break;
        case 4:
        case 5:
            icon = 0x35;
            break;
        case 6:
        case 7:
            icon = 0x2F;
            break;
        case 8:
        case 9:
            icon = 0x33;
            break;
        case 10:
        case 11:
            icon = 0x37;
            break;
        case 12:
        case 13:
            icon = 0x2E;
            break;
        case 14:
        case 15:
            icon = 0x32;
            break;
        case 16:
        case 17:
            icon = 0x36;
            break;
        case 18:
        case 19:
            icon = 0x30;
            break;
        case 20:
        case 21:
            icon = 0x34;
            break;
        case 22:
        case 23:
            icon = 0x38;
            break;
        case 24:
            icon = 0x3A;
            break;
        case 25:
        case 26:
            icon = 0x3B;
            break;
        case 27:
            icon = 0x39;
            break;
        }
    } else if (IsCoopActorId(id)) {
#ifdef AWL_HOST
        icon = 0x3C + FindAnimalRecord(records, id)->variant;
#else
        icon = 0x3C + FindAnimalRecord(records, id)->subtype;
#endif
    }
    return icon;
}

#ifndef AWL_HOST
void ShowAssetsMenuHelp(Menu* menu, s32 page) {
    switch (page) {
    case 0:
        page = 0xEB;
        break;
    case 1:
        page = 0xEC;
        break;
    case 2:
        page = 0xED;
        break;
    case 3:
        page = 0xEE;
        break;
    case 4:
        page = 0xEF;
        break;
    }
    Field<s32>(gDialogTask, 0x58) = 2;
    menu->dialog->Show(page, 0, 0);
}
#endif
}
}
