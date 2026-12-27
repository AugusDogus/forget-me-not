#include "game/Agc.inl"
#include "game/ConsoleItem.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/FrameSelection.h"
#include "game/MenuIcon.h"
#ifdef AWL_HOST
#include "game/RucksackWindow.h"
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
typedef RucksackMenu RucksackScreen;
#else
#include "game/RucksackMenu.h"
#endif

struct RucksackInput {
    u8 data[8];
    u32 pressed;
    u32 repeat;
    u8 data10[0xC];
    u8 left;
    u8 right;
};

#ifndef AWL_HOST
template <u32 Size> struct RucksackWidget : ConsoleElement {
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);

    u8 data08[Size - sizeof(ConsoleElement)];
};

struct RucksackHighlight : ConsoleItem {
    u8 data154[0x284 - sizeof(ConsoleItem)];
};

struct RucksackScreen : RucksackTaskView {
    RucksackButton slots[RucksackButton::Count];
    RucksackButton* selected;
    RucksackButton* entries;
    u32 count;
    MenuIcon items[25];
    MenuIcon equipped;
    MenuIcon preview;
    ConsoleItem panel;
    RucksackHighlight cursor;
    RucksackWidget<0x190> left;
    RucksackWidget<0x190> right;
    RucksackWidget<0x158> pageLabel;
    RucksackWidget<0x150> money;
    RucksackWidget<0x210> clock;
    RucksackWidget<0x94> season;
    RucksackWidget<0xF4> day;
    MenuIconModel model;
    Rucksack* bag;
    PlayerStatus* player;
    SoundManager* sound;
    MenuPhase phase;
    s32 group;
    u32 page;
    s32 source;
    bool closing;
    MenuTransition transition;
    ConsoleItem control1;
    ConsoleItem control2;
    RucksackTab tabs[7];
    TabSet categories;

    RucksackButton* Find(u8 id) {
        for (u32 i = 0; i < count; ++i) {
            if (entries[i].id == id) {
                return &entries[i];
            }
        }
        return NULL;
    }
};

void SelectFrame_800F5088(AgcFrameSlot*, u32);
#endif

extern "C" {
extern Agc rucksackMenuAgc;
extern AgcKeys<36> frameKeys_802BBBE8;
extern const u32 labelWhite;
extern const u32 labelBlack;
extern Point lbl_8034CE80;
extern Point lbl_8034CE88;
extern Point lbl_8034CE90;
#ifdef AWL_HOST
extern RucksackInput padCopyStatus;
#else
extern void* gSaveGame;
extern RucksackInput padCopyStatus;

s32 GetPlayerExpression(void*);
#endif
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
#ifdef AWL_HOST
void SetMenuSeasonLabel(CounterLabel*, s32);
void SetMenuDayLabel(SplitLabel*, u16);
void PositionMenuPageLabels(PairLabel*, const Point*, const Point*);
void ConfigureIconElement(IconElement*, Agc*, u16, u16, u8, AgcFrame*);
MoneyCounter* SetMoneyCounterValue(MoneyCounter*, s32);
void SetMoneyCounterColors(MoneyCounter*, u32, u32);
void SetClockLabelTime(ClockLabel*, const GameTime*);
#else
void SetMenuSeasonLabel(void*, u32);
void SetMenuDayLabel(void*, u16);
void PositionMenuPageLabels(void*, const Point*, const Point*);
void ConfigureIconElement(void*, Agc*, u16, u16, u8, AgcFrame*);
void SetMoneyCounterValue(void*, s32);
void SetMoneyCounterColors(void*, u32, u32);
void SetClockLabelTime(void*, GameClock*);
void SetClockPeriodPosition(void*, const Point*);
void SetClockHourPosition(void*, const Point*);
void SetClockMinutePosition(void*, const Point*);
#endif
void SetPreviewCharacterExpression(MenuIconModel*, s32);
void PlayPreviewCharacterMotion(MenuIconModel*, s32, f32);
MenuIcon* SetMenuIconSpinning(MenuIcon*, bool);
#ifndef AWL_HOST
void ConfigureMenuTab(RucksackTab*, Agc*, u32, u32);
#endif
void QueueMenuLightingUpdate(TaskManager*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
bool IsPreviewMotionFinished(MenuIconModel*);
MenuIcon* SetMenuIconOverlayVisible(MenuIcon*, bool);
#ifndef AWL_HOST
s32 PlaySoundEffect(SoundManager*, s32, s32);
#endif

static inline void LoadPanel(ConsoleItem* widget, u32 id) {
    AgcKey& key = frameKeys_802BBBE8.entries[id];
    ConfigureConsoleItem(widget, &rucksackMenuAgc, key.root, key.group, key.frame, NULL);
}

#ifdef AWL_HOST
static inline void LoadLabel(IconElement* widget, u32 id) {
#else
static inline void LoadLabel(void* widget, u32 id) {
#endif
    AgcKey& key = frameKeys_802BBBE8.entries[id];
    ConfigureIconElement(widget, &rucksackMenuAgc, key.root, key.group, key.frame, NULL);
}

static inline void LayoutPoint(AgcFrame* frame, u32 id, Point& point) {
#ifdef AWL_HOST
    const AgcKey& key = frameKeys_802BBBE8.entries[id];
    frame->entry = rucksackMenuAgc.Frame(key.root, key.group, key.frame);
#else
    SelectFrame_800F5088(reinterpret_cast<AgcFrameSlot*>(frame), id);
#endif
    point.x = frame->entry->x;
    point.y = frame->entry->y;
}

void BuildRucksackWindowSlots(RucksackScreen* screen) {
    AgcFrame frame(&rucksackMenuAgc);
    Point point;
    Point other;
    LoadPanel(&screen->panel, 0);
    screen->panel.SetDepth(1000.0f);
    LoadLabel(&screen->left, 18);
    LayoutPoint(&frame, 8, point);
    screen->left.SetPosition(&point);
    screen->left.SetDepth(900.0f);
    LoadLabel(&screen->right, 19);
    LayoutPoint(&frame, 9, point);
    screen->right.SetPosition(&point);
    screen->right.SetDepth(900.0f);

    LayoutPoint(&frame, 14, point);
    LayoutPoint(&frame, 15, other);
    PositionMenuPageLabels(&screen->pageLabel, &point, &other);
    screen->pageLabel.SetDepth(900.0f);
    LayoutPoint(&frame, 5, point);
    screen->money.SetPosition(&point);
    screen->money.SetDepth(900.0f);
#ifdef AWL_HOST
    screen->money.visible = false;
    SetMoneyCounterColors(&screen->money, labelWhite, labelBlack);
    SetMoneyCounterValue(&screen->money, gSaveGame->money.amount.value);
#else
    Field<bool>(&screen->money, 0xFC) = false;
    SetMoneyCounterColors(&screen->money, labelWhite, labelBlack);
    SetMoneyCounterValue(&screen->money, Field<s32>(gSaveGame, 0x11A18));
#endif
    SetClockLabelTime(&screen->clock, gClock);
    LayoutPoint(&frame, 13, point);
#ifdef AWL_HOST
    screen->clock.periodLabel.SetPosition(&point);
#else
    SetClockPeriodPosition(&screen->clock, &point);
#endif
    LayoutPoint(&frame, 6, point);
#ifdef AWL_HOST
    screen->clock.hourLabel.SetPosition(&point);
#else
    SetClockHourPosition(&screen->clock, &point);
#endif
    LayoutPoint(&frame, 7, point);
#ifdef AWL_HOST
    screen->clock.minuteLabel.SetPosition(&point);
#else
    SetClockMinutePosition(&screen->clock, &point);
#endif
    screen->clock.SetDepth(900.0f);

    LoadPanel(&screen->control1, 34);
    LayoutPoint(&frame, 16, point);
    screen->control1.SetPosition(&point);
    screen->control1.SetDepth(900.0f);
    LoadPanel(&screen->control2, 35);
    LayoutPoint(&frame, 17, point);
    screen->control2.SetPosition(&point);
    screen->control2.SetDepth(900.0f);
    LayoutPoint(&frame, 10, point);
    screen->equipped.SetPosition(&point);
    screen->equipped.SetDepth(900.0f);
    screen->equipped.showBackground = false;
    SetMenuIconSelected(&screen->equipped, 1);
    SetMenuIconItem(&screen->preview, 0);
    Point preview = lbl_8034CE80;
    screen->preview.SetPosition(&preview);
    SetMenuIconRotation(&screen->preview, -0.5235988f, 0.2617994f, 0.0f);
    screen->preview.SetDepth(640.0f);
    screen->preview.showBackground = false;
    SetMenuIconSpinning(&screen->preview, true);

    LayoutPoint(&frame, 11, point);
    s32 x = point.x;
    s32 y = point.y;
    LayoutPoint(&frame, 12, point);
    // Item positions use the center of each 48-pixel grid cell.
    x += 24.0f;
    y += 24.0f;
    for (u32 i = 0; i < 25; ++i) {
        SetMenuIconItem(&screen->items[i], 0);
        Point position = lbl_8034CE88;
        position.x = static_cast<s32>(x + (i % 5) * 48);
        position.y = static_cast<s32>(y + (i / 5) * 48);
        screen->items[i].SetPosition(&position);
        SetMenuIconRotation(&screen->items[i], -0.5235988f, 0.2617994f, 0.0f);
        screen->items[i].SetDepth(720.0f);
        screen->items[i].showBackground = false;
    }

    LayoutPoint(&frame, 1, point);
    s32 left = point.x;
    s32 top = point.y;
    LayoutPoint(&frame, 2, point);
    s32 width = static_cast<s32>(point.x) - left;
    s32 height = static_cast<s32>(point.y) - top;
    SetActorModelPreview(&screen->model, 0);
    s32 size = height;
    if (width >= height) {
        size = width;
    }
    screen->model.radius = size;
    Point center = lbl_8034CE90;
    center.x = left + (width >> 1);
    center.y = top + (height >> 1);
    screen->model.SetPosition(&center);
    screen->model.SetDepth(720.0f);
    PlayPreviewCharacterMotion(&screen->model, 0, 0.5f);
#ifdef AWL_HOST
    SetPreviewCharacterExpression(&screen->model, GetPlayerExpression(&gSaveGame->player));
#else
    SetPreviewCharacterExpression(&screen->model, GetPlayerExpression(&Field<u8>(gSaveGame, 0x11B80)));
#endif
    LoadModelPreviewGround(&screen->model);
    SetMenuSeasonLabel(&screen->season, gClock->Season());
    LayoutPoint(&frame, 3, point);
    screen->season.SetPosition(&point);
    screen->season.SetDepth(900.0f);
    SetMenuDayLabel(&screen->day, gClock->Day());
    LayoutPoint(&frame, 4, point);
    screen->day.SetPosition(&point);
    screen->day.SetDepth(900.0f);

    for (u32 i = 0; i < RucksackButton::Count; ++i) {
        screen->slots[i] = rucksackNavigation[i];
        screen->slots[i].icon = NULL;
    }
    // The navigation table groups 25 slots, seven tabs and the equipped item.
    RucksackButton* cell = screen->Find(0);
    for (u32 i = 0; i < 25; ++i) {
        cell->icon = &screen->items[i];
        ++cell;
    }
    cell = screen->Find(25);
    for (u32 i = 0; i < 7; ++i) {
        cell->icon = &screen->tabs[i];
        ++cell;
    }
    screen->Find(32)->icon = &screen->equipped;
    for (u32 i = 0; i < 7; ++i) {
#ifdef AWL_HOST
        screen->tabs[i].Set(&rucksackMenuAgc, 3, i * 2);
#else
        ConfigureMenuTab(&screen->tabs[i], &rucksackMenuAgc, 3, i * 2);
#endif
        screen->tabs[i].SetDepth(900.0f);
    }
    screen->selected = screen->Find(0);
    static_cast<ConsoleElement*>(screen->selected->icon)->GetPosition(&point);
    SetConsoleItemMovement(&screen->cursor, true, 0.3f);
    screen->cursor.SetPosition(&point);
    screen->cursor.SetDepth(660.0f);
}

s32 UpdateRucksackSelectionInput(RucksackScreen* screen) {
    u32 repeat = padCopyStatus.repeat;
    u32 pressed = padCopyStatus.pressed;
    screen->UpdateTabs(repeat, pressed);
    if (IsPreviewMotionFinished(&screen->model)) {
        screen->PlayStaminaMotion();
    }
#ifdef AWL_HOST
    screen->Dispatch();
    if (!screen->HandleInput(repeat, pressed)) {
        screen->HandleControls(repeat, pressed);
#else
    screen->dialog->Start();
    if (!screen->dialog->Tick(repeat, pressed)) {
        screen->HandleInput(repeat, pressed);
#endif
    }
    return 0;
}

static inline void ChangeScreen(RucksackScreen* screen, s32 destination) {
    PlaySoundEffect(screen->sound, 3, 0);
    screen->transition.exitMode = 0;
    screen->transition.destination = destination;
    screen->transition.savedCursor = screen->selected->id;
    screen->phase = StartFadeOut;
}

void HandleRucksackWindowInput(RucksackScreen* screen, u32 repeat, u32 pressed) {
    u8 left = padCopyStatus.left;
    u8 right = padCopyStatus.right;
    if (pressed & 0x1000) {
        ChangeScreen(screen, 32);
    } else if (pressed & 0x400) {
        ChangeScreen(screen, 1);
    } else if (pressed & 0x100) {
        screen->selected->confirm(screen, screen->selected);
    } else if (pressed & 0x200) {
        screen->selected->cancel(screen, screen->selected);
    } else if (pressed & 0x800) {
        screen->selected->buttonY(screen, screen->selected);
    } else if (pressed & 0x10) {
        screen->selected->buttonZ(screen, screen->selected);
    } else if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 145)) {
        PlaySoundEffect(screen->sound, 7, 0);
        screen->selected->prevPage(screen, screen->selected);
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 145)) {
        PlaySoundEffect(screen->sound, 7, 0);
        screen->selected->nextPage(screen, screen->selected);
    } else if (repeat & 0x400000) {
        screen->selected->scroll(screen, 2, screen->selected);
    } else if (repeat & 0x800000) {
        screen->selected->scroll(screen, 3, screen->selected);
    } else {
        RucksackButton* cell = screen->selected;
        u32 index;
        do {
            if ((repeat & 0x10000) || (repeat & 8)) {
                index = cell->up;
            } else if ((repeat & 0x20000) || (repeat & 4)) {
                index = cell->down;
            } else if ((repeat & 0x40000) || (repeat & 1)) {
                index = cell->left;
            } else if ((repeat & 0x80000) || (repeat & 2)) {
                index = cell->right;
            } else {
                return;
            }
            if (index == RucksackButton::CurrentTab) {
                cell = &screen->slots[screen->group + 25];
            } else {
                cell = &screen->slots[index];
            }
        } while (!cell->icon);
        if (index != 36) {
            screen->Select(index);
            PlaySoundEffect(screen->sound, 1, 0);
        }
    }
}

static inline u8 EmptyPreview(RucksackScreen* screen) {
    u8 empty = 0;
    if (screen->preview.item == 0 && screen->preview.actor == -1) {
        empty = 1;
    }
    return empty;
}

void QueueRucksackWindowWidgets(RucksackScreen* screen) {
    TaskManager* const tasks = gTasks;
    QueueMenuLightingUpdate(tasks);
    screen->model.Register(tasks);
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    screen->cursor.Register(tasks);
    for (u32 i = 0; i < 7; ++i) {
#ifdef AWL_HOST
        screen->tabs[i].Register(tasks);
#else
        screen->tabs[i].Update(tasks);
#endif
    }
    if (!EmptyPreview(screen)) {
        screen->preview.Register(tasks);
    }
    for (u32 i = 0; i < 25; ++i) {
        screen->items[i].Register(tasks);
    }
    screen->equipped.Register(tasks);
    screen->control1.Register(tasks);
    screen->control2.Register(tasks);
    screen->season.Register(tasks);
    screen->day.Register(tasks);
    screen->left.Register(tasks);
    screen->right.Register(tasks);
    screen->pageLabel.Register(tasks);
    screen->money.Register(tasks);
    screen->clock.Register(tasks);
    screen->panel.Register(tasks);
}

void UpdateRucksackSelectionOverlay(RucksackScreen* screen) {
    for (u32 i = 0; i < 25; i++) {
        SetMenuIconOverlayVisible(&screen->items[i], false);
    }
    SetMenuIconOverlayVisible(&screen->equipped, false);
    s32 source = screen->source;
    if (source == 1) {
        SetMenuIconOverlayVisible(&screen->equipped, true);
    } else if (source < 2 || source > 352) {
        return;
    } else {
        u32 index = source - 2;
        if (index / 25 == screen->page) {
            SetMenuIconOverlayVisible(&screen->items[index - screen->page * 25], true);
        }
    }
}

void ScrollRucksackWindowTabs(RucksackScreen* screen, s32 direction) {
    if (screen->source != 0) {
        return;
    }
    if (direction == 2) {
        SelectMenuTab(&screen->categories, screen->categories.current - 1);
    } else if (direction == 3) {
        SelectMenuTab(&screen->categories, screen->categories.current + 1);
    } else {
        return;
    }
    screen->group = screen->categories.current;
    screen->page = 0;
    screen->UpdateItems();
    screen->UpdatePageArrows();
    screen->UpdateFocus();
    u8 id = screen->selected->id;
    if (id >= 25 && id <= 31) {
        screen->Select(screen->group + 25);
    } else {
        screen->Select(id);
    }
    PlaySoundEffect(screen->sound, 5, 0);
}

void SelectRucksackWindowItem(RucksackScreen* screen) {
    u8 id = screen->selected->id;
    if (id == RucksackButton::Hand && screen->player->item == 0 && screen->player->carried != 0) {
        PlaySoundEffect(screen->sound, 2, 0);
        return;
    }
    if (screen->source != 0) {
        screen->Exchange();
        screen->UpdateItems();
        screen->source = 0;
        screen->UpdateFocus();
        screen->UpdateSelection();
    } else {
        u32 index = id;
        index += screen->page * 25;
        screen->source = index + 2;
        screen->UpdateFocus();
    }
    PlaySoundEffect(screen->sound, 3, 0);
}
}
