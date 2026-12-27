#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
#include "wlp1/StatusBook.h"

namespace StatusBook {
extern "C" {
extern const s32 assetRowIcons[5], assetRowMessages[5];
extern const u8 assetRowMessageGroups[5];
const u8* GetStringMessage(u16);
}

static void AnimalRows(Menu* menu, s32 firstId) {
    Record entries[8];
    s32 ids[8], count = 0;
    AnimalData* animals = &gSaveGame->animals;
    for (s32 i = 0; i < 8; ++i) {
        const s32 id = firstId + i;
        const AnimalRecord* animal = FindAnimalRecord(animals, id);
        if (animal) {
            entries[count].id = id;
            entries[count++].time.ticks = animal->created.ticks;
        }
    }
    OrderStatusIdsByTime(menu, ids, entries, count);
    for (s32 i = 0; i < count; ++i) {
        const s32 id = ids[i];
        Row& row = menu->rows[i];
        row.present = 7;
        SetIcon(row, GetAnimalStatusIcon(menu, id));
        row.name.SetText(GetDialogueSpeakerName(id));
        SetSprite(row.detail, FindAnimalRecord(animals, id)->sex ? 88 : 87);
    }
    ShowRows(menu, count);
}

extern "C" void BuildBarnStatusRows(Menu* menu) { AnimalRows(menu, 49); }
extern "C" void BuildCoopStatusRows(Menu* menu) { AnimalRows(menu, 57); }

void Menu::Scroll(s32 delta) {
    const s32 last = count > 4 ? count - 4 : 0;
    const s32 index = first + delta;
    if (index < 0 || index > last) {
        PlaySoundEffect(sound, 2, NULL);
        return;
    }
    first = index;
    PlaySoundEffect(sound, 7, NULL);
    PositionVisibleStatusRows(this, first);
}

extern "C" void BuildBuildingStatusRows(Menu* menu) {
    const SaveGame& save = *gSaveGame;
    struct Building {
        bool active;
        u32 ticks;
        s32 icon, group, message;
    };
    const Building buildings[] = {
        {save.flag299AC, save.seventh.ticks, 38, 0x42, 0x2E},
        {save.facility2, save.third.ticks, 39, 0x42, 0xF},
        {save.facility3, save.fourth.ticks, 37, 0x42, 0},
        {save.facility1, save.second.ticks, 41, 0x42, 0xE},
        {save.facility0, save.first.ticks, 42, 0x42, 0xD},
        {save.flag299A9, save.sixth.ticks, 43, 0x41, 0x126},
    };
    for (s32 i = 0; i < 5; ++i) {
        Row& row = menu->rows[i];
        row.present = 3;
        SetIcon(row, assetRowIcons[i]);
        row.name.SetText(GetMessageText(gMessageBank, assetRowMessageGroups[i], assetRowMessages[i]));
    }
    Record entries[6];
    s32 ids[6], count = 0;
    for (s32 i = 0; i < 6; ++i) {
        if (!buildings[i].active) continue;
        entries[count].id = i;
        entries[count++].time.ticks = buildings[i].ticks;
    }
    OrderStatusIdsByTime(menu, ids, entries, count);
    for (s32 i = 0; i < 6; ++i) {
        Row& row = menu->rows[5 + i];
        row.present = 3;
        if (i < count) {
            const Building& building = buildings[ids[i]];
            SetIcon(row, building.icon);
            row.name.SetText(GetMessageText(gMessageBank, building.group, building.message));
        } else {
            SetIcon(row, 68, 3);
            row.name.SetText(GetStringMessage(0x40));
        }
    }
    ShowRows(menu, 11);
}
} // namespace StatusBook
#else
#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Field.h"

extern AgcKeys<89> frameKeys_Wlp1_34E8;
extern Agc assetsGraphics;
extern void* gMessageBank;
extern u8* gSaveGame;

namespace StatusLists {
struct Point {
    f32 x, y;
};

struct Transform {
    u32 field00;
    virtual void SetPosition(const Point&);
    virtual void GetPosition(Point&);
    virtual void SetDepth(f32);
};

struct Sprite : Transform {
    u8 data[0x154 - 8];
};

struct Label : Transform {
    u8 data[0x98 - 8];
};

struct Row {
    Sprite icon;
    Label name;
    Sprite detail;
    u32 present;
    s32 field344;
};

struct Menu {
    u8 data[0x58];
    void* audio;
    u8 data5C[0x1744 - 0x5C];
    Row rows[11];
    s32 field3B5C;
    s32 first;
    s32 count;
};

#include "game/AgcElement.h"

struct TimeBase {
    TimeBase() : ticks(0) {}

    u32 ticks;

    virtual ~TimeBase() {}
};

struct Time : TimeBase {
    virtual ~Time() {}

    virtual void Update();
};

struct Record {
    s32 id;
    Time time;
};

struct Animal {
    s32 kind;
    s32 subtype;
    s32 field08;
    s32 sex;
    u8 field10[8];
    u32 ticks;
};

extern "C" {
void PositionVisibleStatusRows(Menu*, s32);
void OrderStatusIdsByTime(Menu*, s32*, const Record*, s32);
s32 GetAnimalStatusIcon(Menu*, s32);
Animal* FindAnimalRecord(void*, s32);
void SetConsoleItemFirstOverlay(Sprite*, s32);
void SetConsoleItemSecondOverlay(Sprite*, s32);
void SetMenuLabelText(Label*, const void*);
const void* GetDialogueSpeakerName(s32);
void PlaySoundEffect(void*, s32, s32);
}

static inline void ClearRows(Menu* menu) {
    for (s32 i = 0; i < 11; ++i) {
        menu->rows[i].present = 0;
    }
}

static inline void SetIcon(Menu* menu, s32 index, s32 icon, s32 mode = 0) {
    Frame frame(&assetsGraphics);
    const AgcKey& key = frameKeys_Wlp1_34E8.entries[icon];
    ConfigureConsoleItem(&menu->rows[index].icon, &assetsGraphics, key.root, key.group, key.frame, NULL);
    SetConsoleItemFirstOverlay(&menu->rows[index].icon, mode);
    SetConsoleItemSecondOverlay(&menu->rows[index].icon, 1);
}

static inline void SetDetail(Menu* menu, s32 index, s32 icon) {
    const AgcKey& key = frameKeys_Wlp1_34E8.entries[icon];
    ConfigureConsoleItem(&menu->rows[index].detail, &assetsGraphics, key.root, key.group, key.frame, NULL);
}

static inline void ShowRows(Menu* menu, s32 count) {
    menu->count = count;
    menu->first = 0;
    PositionVisibleStatusRows(menu, menu->first);
}

static inline void* AnimalRecords() {
    return gSaveGame + 0x27E60;
}

template <s32 First> static void AnimalRows(Menu* menu) {
    s32 i;
    Record entries[8];
    s32 ids[8];
    ClearRows(menu);
    s32 count = 0;
    void* records = AnimalRecords();
    for (i = 0; i < 8; ++i) {
        s32 id = First + i;
        Animal* animal = FindAnimalRecord(records, id);
        if (animal != NULL) {
            entries[count].id = id;
            entries[count].time.ticks = animal->ticks;
            ++count;
        }
    }
    OrderStatusIdsByTime(menu, ids, entries, count);
    for (i = 0; i < count; ++i) {
        menu->rows[i].present = 7;
        s32 icon = GetAnimalStatusIcon(menu, ids[i]);
        SetIcon(menu, i, icon);
        SetMenuLabelText(&menu->rows[i].name, GetDialogueSpeakerName(ids[i]));
        SetDetail(menu, i, FindAnimalRecord(records, ids[i])->sex != 0 ? 88 : 87);
    }
    ShowRows(menu, count);
}

template void AnimalRows<49>(Menu*);
template void AnimalRows<57>(Menu*);

static inline s32 RowCount(Menu* menu) {
    s32 count = 11;
    if (menu->count < count) {
        count = menu->count;
    }
    return count;
}

extern "C" void ScrollAssetsMenuRows(Menu* menu, s32 delta) {
    s32 first = menu->first + delta;
    s32 last = RowCount(menu) - 4 < 0 ? 0 : RowCount(menu) - 4;
    if (first < 0) {
        first = 0;
        PlaySoundEffect(menu->audio, 2, 0);
    } else if (first > last) {
        first = last;
        PlaySoundEffect(menu->audio, 2, 0);
    } else {
        PlaySoundEffect(menu->audio, 7, 0);
    }
    menu->first = first;
    PositionVisibleStatusRows(menu, first);
}

extern "C" {
const u8* GetMessageText(void*, u32, u32);
const u8* GetStringMessage(s32);
extern const s32 lbl_2_rodata_164C[5];
extern const u8 lbl_2_rodata_1660[5];
extern const s32 lbl_2_rodata_1668[5];
}

static inline u8* SaveData() {
    return gSaveGame;
}

static inline void* Messages() {
    return gMessageBank;
}

extern "C" void BuildBuildingStatusRows(Menu* menu) {
    s32 j, i;
    Record entries[6];
    s32 ids[6];
    u8* save = SaveData();
    ClearRows(menu);
    for (i = 0; i < 5; ++i) {
        menu->rows[i].present = 3;
        SetIcon(menu, i, lbl_2_rodata_164C[i]);
        u8 group = lbl_2_rodata_1660[i];
        SetMenuLabelText(&menu->rows[i].name, GetMessageText(Messages(), group, lbl_2_rodata_1668[i]));
    }
    s32 count = 0;
    if (Field<bool>(save, 0x299AC)) {
        entries[count].id = 38;
        entries[count].time.ticks = Field<u32>(save, 0x299E4);
        ++count;
    }
    if (Field<bool>(save, 0x299A6)) {
        entries[count].id = 39;
        entries[count].time.ticks = Field<u32>(save, 0x299C4);
        ++count;
    }
    if (Field<bool>(save, 0x299A7)) {
        entries[count].id = 37;
        entries[count].time.ticks = Field<u32>(save, 0x299CC);
        ++count;
    }
    if (Field<bool>(save, 0x299A5)) {
        entries[count].id = 41;
        entries[count].time.ticks = Field<u32>(save, 0x299BC);
        ++count;
    }
    if (Field<bool>(save, 0x299A4)) {
        entries[count].id = 42;
        entries[count].time.ticks = Field<u32>(save, 0x299B4);
        ++count;
    }
    if (Field<bool>(save, 0x299A9)) {
        entries[count].id = 43;
        entries[count].time.ticks = Field<u32>(save, 0x299DC);
        ++count;
    }
    OrderStatusIdsByTime(menu, ids, entries, count);
    for (j = 0; j < count; ++j) {
        s32 row = i + j;
        menu->rows[row].present = 3;
        SetIcon(menu, row, ids[j]);
        u32 group = 0x42;
        // The sort only reorders the building IDs collected above.
        u32 message;
        switch (ids[j]) {
        case 38:
            message = 0x2E;
            break;
        case 39:
            message = 0xF;
            break;
        case 37:
            message = 0;
            break;
        case 40:
            message = 0xC;
            break;
        case 41:
            message = 0xE;
            break;
        case 42:
            message = 0xD;
            break;
        case 43:
            message = 0x126;
            group = 0x41;
            break;
        }
        SetMenuLabelText(&menu->rows[row].name, GetMessageText(Messages(), group, message));
    }
    for (j = i + count; j < 11; ++j) {
        menu->rows[j].present = 3;
        SetIcon(menu, j, 68, 3);
        SetMenuLabelText(&menu->rows[j].name, GetStringMessage(0x40));
    }
    ShowRows(menu, 11);
}
} // namespace StatusLists
#endif
