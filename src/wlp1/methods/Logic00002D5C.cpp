#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/FrameSelection.h"
#include "game/RucksackNavigation.h"
#include "game/Task.h"
#include "game/Field.h"
#include "game/Virtual.h"

struct DigsiteIcon {
    u8 data[0x1E8];
    s32 item;
    u8 field1EC[0xE];
    u8 field1FA;
    u8 field1FB[0x55];
};

struct DigsiteMenu {
    u8 prefix[0x50];
    RucksackButton buttons[RucksackButton::Count];
    RucksackButton* selected;
    RucksackButton* entries;
    u32 entryCount;
    DigsiteIcon inventory[25];
    u8 field41D4[0x4424 - 0x41D4];
    DigsiteIcon preview;
    u8 background[0x154];
    u8 cursor[0x154];
    u8 field491C[0x4EC4 - 0x491C];
    u8 balance[0x150];
    u8 calendar[0x210];
    u8 season[0x94];
    u8 day[0xF4];
    u8 prompt[0x5484 - 0x53AC];
    u8* audio;
    s32 mode;
    s32 page;
    u8 field5490[0x24];
    Method3<4, 0x34, void, s32*, s32*, u32>* items;
};

typedef Method1<4, 0x18, void, TaskManager*> DrawElement;

extern "C" {
extern u8 padCopyStatus[];
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void QueueMenuLightingUpdate(TaskManager*);
u8 IsPreviewMotionFinished(void*);
void SetMenuIconItem(void*, s32);
void SetMenuIconQuantity(void*, s32);
s32 PlaySoundEffect(u8*, s32, s32);

s32 UpdateDigsiteSelectionInput(DigsiteMenu* self) {
    u32 repeat = Field<u32>(padCopyStatus, 0xC);
    u32 pressed = Field<u32>(padCopyStatus, 8);
    reinterpret_cast<Method2<0x10, 0x94, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    if (IsPreviewMotionFinished(self->prompt)) {
        reinterpret_cast<Method0<0x10, 0x5C, void>*>(self)->Invoke();
    }
    Field<Method0<0, 0x14, void>*>(self, 0x4C)->Invoke();
    if (!Field<Method2<0, 0x18, u8, u32, u32>*>(self, 0x4C)->Invoke(repeat, pressed)) {
        reinterpret_cast<Method2<0x10, 0xC8, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    }
    return 0;
}

void HandleDigsiteMenuInput(DigsiteMenu* self, u32 repeat, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
    if (pressed & 0x1000) {
        self->selected->cancel(self, self->selected);
    } else if (pressed & 0x100) {
        self->selected->confirm(self, self->selected);
    } else if (pressed & 0x200) {
        self->selected->cancel(self, self->selected);
    } else if (pressed & 0x400) {
        self->selected->buttonX(self, self->selected);
    } else if (pressed & 0x800) {
        self->selected->buttonY(self, self->selected);
    } else if (pressed & 0x10) {
        self->selected->buttonZ(self, self->selected);
    } else if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 0x91)) {
        PlaySoundEffect(self->audio, 7, 0);
        self->selected->prevPage(self, self->selected);
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 0x91)) {
        PlaySoundEffect(self->audio, 7, 0);
        self->selected->nextPage(self, self->selected);
    } else if (repeat & 0x400000) {
        self->selected->scroll(self, 2, self->selected);
    } else if (repeat & 0x800000) {
        self->selected->scroll(self, 3, self->selected);
    } else {
        RucksackButton* button = self->selected;
        u32 index;
        do {
            if (repeat & 0x10000) {
                index = button->up;
            } else if (repeat & 0x20000) {
                index = button->down;
            } else if (repeat & 0x40000) {
                index = button->left;
            } else if (repeat & 0x80000) {
                index = button->right;
            } else {
                return;
            }
            if (index == RucksackButton::CurrentTab) {
                button = &self->buttons[25 + self->page];
            } else {
                button = &self->buttons[index];
            }
        } while (button->icon == NULL);
        if (index != 0x24) {
            reinterpret_cast<Method1<0x10, 0x70, void, u32>*>(self)->Invoke(index);
            PlaySoundEffect(self->audio, 1, 0);
        }
    }
}

void DrawDigsiteMenuWidgets(DigsiteMenu* self) {
    TaskManager* scheduler = TaskManager::Instance();
    QueueMenuLightingUpdate(scheduler);
    reinterpret_cast<DrawElement*>(self->prompt)->Invoke(scheduler);
    QueueMenuBlending(scheduler);
    QueueMenuAgcPass(scheduler);
    reinterpret_cast<DrawElement*>(self->cursor)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->season)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->day)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->calendar)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->balance)->Invoke(scheduler);
    if (self->preview.item != 0) {
        reinterpret_cast<DrawElement*>(&self->preview)->Invoke(scheduler);
    }
    for (u32 i = 0; i < 25; ++i) {
        reinterpret_cast<DrawElement*>(&self->inventory[i])->Invoke(scheduler);
    }
    reinterpret_cast<DrawElement*>(self->background)->Invoke(scheduler);
}

void UpdateDigsiteMenuItems(DigsiteMenu* self) {
    DigsiteIcon* icon;
    for (s32 i = 0; i < 25U; ++i) {
        s32 item;
        s32 quantity;
        self->items->Invoke(&item, &quantity, i);
        icon = &self->inventory[i];
        SetMenuIconItem(icon, item);
        SetMenuIconQuantity(icon, quantity);
    }
}
}

extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc treasureGraphics;
extern AgcKeys<11> frameKeys_Wlp1_02F0;
void SelectFrame_Wlp1_03FDC(AgcFrameSlot*, u32);

struct DigsitePoint {
    f32 x;
    f32 y;
};

// The AGC frame uses the module-specific base tables while being constructed and destroyed.
struct DigsiteFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    DigsiteFrame()
        : table(consoleAgcNodeVtable), resource(&treasureGraphics), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~DigsiteFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, DigsitePoint& point) {
        SelectFrame_Wlp1_03FDC(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

typedef Method1<4, 8, void, DigsitePoint*> SetPosition;
typedef Method1<4, 0xC, void, DigsitePoint*> GetPosition;
typedef Method1<4, 0x10, void, f32> SetDepth;

extern "C" {
extern u8* gSaveGame;
s32 GetPlayerExpression(void*);
void* SetMoneyCounterValue(void*, s32);
void SetClockLabelTime(void*, GameClock*);
void SetClockPeriodPosition(void*, DigsitePoint*);
void SetClockHourPosition(void*, DigsitePoint*);
void SetClockMinutePosition(void*, DigsitePoint*);
void SetActorModelPreview(void*, s32);
void LoadModelPreviewGround(void*);
void SetPreviewCharacterExpression(void*, s32);
void PlayPreviewCharacterMotion(void*, s32, f32);
void SetMenuSeasonLabel(void*, u32);
void SetMenuDayLabel(void*, u16);
void IgnoreRucksackScroll(void*, s32, RucksackButton*);
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void SetMenuIconRotation(void*, f32, f32, f32);
void SetMenuIconSpinning(void*, s32);
void SetConsoleItemMovement(void*, u8, f32);
}

static inline void SetIcon(DigsiteIcon* icon, DigsitePoint* point, f32 depth) {
    reinterpret_cast<SetPosition*>(icon)->Invoke(point);
    SetMenuIconRotation(icon, -0.5235988f, 0.2617994f, 0.0f);
    reinterpret_cast<SetDepth*>(icon)->Invoke(depth);
}

static inline RucksackButton* FindButton(DigsiteMenu* self, u32 id) {
    for (u32 i = 0; i < self->entryCount; ++i) {
        if (id == self->entries[i].id) {
            return &self->entries[i];
        }
    }
    return NULL;
}

extern "C" void BuildDigsiteMenuSlots(DigsiteMenu* self) {
    DigsiteFrame frame;
    s32 i;
    DigsitePoint position;
    ConfigureConsoleItem(self->background, &treasureGraphics, frameKeys_Wlp1_02F0.entries[0].root,
                frameKeys_Wlp1_02F0.entries[0].group, frameKeys_Wlp1_02F0.entries[0].frame, NULL);
    reinterpret_cast<SetDepth*>(self->background)->Invoke(1000.0f);

    frame.Position(5, position);
    reinterpret_cast<SetPosition*>(self->balance)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->balance)->Invoke(900.0f);
    Field<u8>(self->balance, 0xFC) = 0;
    SetMoneyCounterValue(self->balance, Field<s32>(gSaveGame, 0x11A18));

    SetClockLabelTime(self->calendar, GameClock::Instance());
    frame.Position(10, position);
    SetClockPeriodPosition(self->calendar, &position);
    frame.Position(6, position);
    SetClockHourPosition(self->calendar, &position);
    frame.Position(7, position);
    SetClockMinutePosition(self->calendar, &position);
    reinterpret_cast<SetDepth*>(self->calendar)->Invoke(900.0f);

    SetMenuIconItem(&self->preview, 0);
    DigsitePoint preview = {0.0f, 0.0f};
    SetIcon(&self->preview, &preview, 640.0f);
    self->preview.field1FA = 0;
    SetMenuIconSpinning(&self->preview, 1);

    frame.Position(8, position);
    int x = position.x;
    int y = position.y;
    frame.Position(9, position);
    x += 24.0f;
    y += 24.0f;
    for (u32 cellIndex = 0; cellIndex < 25; ++cellIndex) {
        SetMenuIconItem(&self->inventory[cellIndex], 0);
        DigsitePoint cell = {0.0f, 0.0f};
        cell.x = x + static_cast<int>(cellIndex % 5) * 48;
        cell.y = y + static_cast<int>(cellIndex / 5) * 48;
        SetIcon(&self->inventory[cellIndex], &cell, 720.0f);
        self->inventory[cellIndex].field1FA = 0;
    }

    frame.Position(1, position);
    int left = position.x;
    int top = position.y;
    frame.Position(2, position);
    int width = static_cast<int>(position.x) - left;
    int height = static_cast<int>(position.y) - top;
    SetActorModelPreview(self->prompt, 0);
    Field<f32>(self, 0x5474) = width >= height ? width : height;
    DigsitePoint center = {0.0f, 0.0f};
    center.x = left + (width >> 1);
    center.y = top + (height >> 1);
    reinterpret_cast<SetPosition*>(self->prompt)->Invoke(&center);
    reinterpret_cast<SetDepth*>(self->prompt)->Invoke(720.0f);
    PlayPreviewCharacterMotion(self->prompt, 0, 0.5f);
    SetPreviewCharacterExpression(self->prompt, GetPlayerExpression(gSaveGame + 0x11B80));
    LoadModelPreviewGround(self->prompt);

    SetMenuSeasonLabel(self->season, GameClock::Instance()->Season());
    frame.Position(3, position);
    reinterpret_cast<SetPosition*>(self->season)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->season)->Invoke(900.0f);
    SetMenuDayLabel(self->day, GameClock::Instance()->Day());
    frame.Position(4, position);
    reinterpret_cast<SetPosition*>(self->day)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->day)->Invoke(900.0f);

    for (i = 0; i < RucksackButton::Count; ++i) {
        self->buttons[i] = rucksackNavigation[i];
        self->buttons[i].icon = NULL;
        self->buttons[i].scroll = IgnoreRucksackScroll;
    }
    RucksackButton* grid = FindButton(self, 0);
    for (i = 0; i < 25; ++i) {
        grid->icon = &self->inventory[i];
        ++grid;
    }
    RucksackButton* extra = FindButton(self, 25);
    for (i = 0; i < 7; ++i) {
        extra->icon = NULL;
        ++extra;
    }
    FindButton(self, 32)->icon = NULL;
    // The digsite has one page, so the first and last rows wrap vertically.
    for (i = 0; i < 5U; ++i) {
        FindButton(self, i)->up = i + 20;
        FindButton(self, i + 20)->down = i;
    }
    self->page = 0;
    self->selected = FindButton(self, 0);
    reinterpret_cast<GetPosition*>(self->selected->icon)->Invoke(&position);
    SetConsoleItemMovement(self->cursor, 1, 0.3f);
    reinterpret_cast<SetPosition*>(self->cursor)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->cursor)->Invoke(660.0f);
}
