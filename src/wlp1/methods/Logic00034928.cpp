#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "wlp1/StatusBook.h"

namespace StatusBook {
static void ShowPet(Row& row, s32 id, s32 icon) {
    row.present = 3;
    SetIcon(row, icon);
    row.name.SetText(GetDialogueSpeakerName(id));
}

extern "C" void BuildPetStatusRows(Menu* menu) {
    s32 count = 0;
    const s32 dog = gSaveGame->dogId;
    if (dog == 39 || dog == 40) {
        ShowPet(menu->rows[count++], dog, dog == 39 ? 66 : 65);
    }
    const s32 cat = gSaveGame->catId;
    if (cat != -1) ShowPet(menu->rows[count++], cat, 67);
    ShowRows(menu, count);
}
} // namespace StatusBook
#else
#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Field.h"

extern AgcKeys<89> frameKeys_Wlp1_34E8;
extern Agc assetsGraphics;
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

extern "C" {
void PositionVisibleStatusRows(Menu*, s32);
void SetConsoleItemFirstOverlay(Sprite*, s32);
void SetConsoleItemSecondOverlay(Sprite*, s32);
void SetMenuLabelText(Label*, const void*);
const void* GetDialogueSpeakerName(s32);
}

static inline void ClearRows(Menu* menu) {
    for (s32 i = 0; i < 11; ++i) {
        menu->rows[i].present = 0;
    }
}

static inline void SetPetIcon(Sprite* sprite, s32 icon) {
    const AgcKey& key = frameKeys_Wlp1_34E8.entries[icon];
    ConfigureConsoleItem(sprite, &assetsGraphics, key.root, key.group, key.frame, NULL);
    SetConsoleItemFirstOverlay(sprite, 0);
    SetConsoleItemSecondOverlay(sprite, 1);
}

static inline void ShowRows(Menu* menu, s32 count) {
    menu->count = count;
    menu->first = 0;
    PositionVisibleStatusRows(menu, menu->first);
}

static inline s32 Dog() {
    return Field<s32>(gSaveGame, 0x29A60);
}

static inline s32 Cat() {
    return Field<s32>(gSaveGame, 0x29A64);
}

static inline void SetName(Menu* menu, s32 index, s32 id) {
    SetMenuLabelText(&menu->rows[index].name, GetDialogueSpeakerName(id));
}

extern "C" void BuildPetStatusRows(Menu* menu) {
    ClearRows(menu);
    s32 count = 0;
    s32 id = Dog();
    switch (id) {
    case 39:
        menu->rows[count].present = 3;
        {
            Frame frame(&assetsGraphics);
            Sprite* sprite = &menu->rows[count].icon;
            SetPetIcon(sprite, 66);
        }
        SetName(menu, count, id);
        ++count;
        break;
    case 40:
        menu->rows[count].present = 3;
        {
            Frame frame(&assetsGraphics);
            Sprite* sprite = &menu->rows[count].icon;
            SetPetIcon(sprite, 65);
        }
        SetName(menu, count, id);
        ++count;
        break;
    }
    id = Cat();
    if (id != -1) {
        menu->rows[count].present = 3;
        {
            Frame frame(&assetsGraphics);
            Sprite* sprite = &menu->rows[count].icon;
            SetPetIcon(sprite, 67);
        }
        SetName(menu, count, id);
        ++count;
    }
    ShowRows(menu, count);
}

} // namespace StatusLists
#endif
