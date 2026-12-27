#include "game/Agc.inl"
#include "game/ConsoleItem.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/FrameSelection.h"
#include "game/MenuIcon.h"
#include "game/RucksackMenu.h"

struct RucksackInput {
    u8 data[8];
    u32 pressed;
    u32 repeat;
    u8 data10[0xC];
    u8 left;
    u8 right;
};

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
    RucksackButton cells[RucksackButton::Count];
    RucksackButton* cursor;
    RucksackButton* navigation;
    u32 navigationCount;
    MenuIcon items[25];
    MenuIcon equipped;
    MenuIcon preview;
    ConsoleItem panel;
    RucksackHighlight highlight;
    RucksackWidget<0x190> label1;
    RucksackWidget<0x190> label2;
    RucksackWidget<0x158> label3;
    RucksackWidget<0x150> money;
    RucksackWidget<0x210> clock;
    RucksackWidget<0x94> season;
    RucksackWidget<0xF4> day;
    MenuIconModel frame;
    Rucksack* bag;
    PlayerStatus* player;
    SoundManager* sound;
    MenuPhase phase;
    s32 category;
    u32 page;
    s32 selection;
    bool closing;
    MenuTransition transition;
    ConsoleItem control1;
    ConsoleItem control2;
    RucksackTab tabs[7];
    TabSet categories;

    RucksackButton* Find(u8 id) {
        for (u32 i = 0; i < navigationCount; ++i) {
            if (navigation[i].id == id) {
                return &navigation[i];
            }
        }
        return NULL;
    }
};

void SelectFrame_800F5088(AgcFrameSlot*, u32);

extern "C" {
extern Agc rucksackMenuAgc;
extern AgcKeys<36> frameKeys_802BBBE8;
extern const u32 labelWhite;
extern const u32 labelBlack;
extern Point lbl_8034CE80;
extern Point lbl_8034CE88;
extern Point lbl_8034CE90;
extern void* gSaveGame;
extern RucksackInput padCopyStatus;

s32 GetPlayerExpression(void*);
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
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
void SetPreviewCharacterExpression(MenuIconModel*, s32);
void PlayPreviewCharacterMotion(MenuIconModel*, s32, f32);
MenuIcon* SetMenuIconSpinning(MenuIcon*, bool);
void ConfigureMenuTab(RucksackTab*, Agc*, u32, u32);
void QueueMenuLightingUpdate(TaskManager*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
bool IsPreviewMotionFinished(MenuIconModel*);
MenuIcon* SetMenuIconOverlayVisible(MenuIcon*, bool);
s32 PlaySoundEffect(SoundManager*, s32, s32);

static inline void LoadPanel(ConsoleItem* widget, u32 id) {
    AgcKey& key = frameKeys_802BBBE8.entries[id];
    ConfigureConsoleItem(widget, &rucksackMenuAgc, key.root, key.group, key.frame, NULL);
}

static inline void LoadLabel(void* widget, u32 id) {
    AgcKey& key = frameKeys_802BBBE8.entries[id];
    ConfigureIconElement(widget, &rucksackMenuAgc, key.root, key.group, key.frame, NULL);
}

static inline void LayoutPoint(AgcFrame* frame, u32 id, Point& point) {
    SelectFrame_800F5088(reinterpret_cast<AgcFrameSlot*>(frame), id);
    point.x = frame->entry->x;
    point.y = frame->entry->y;
}

void BuildRucksackWindowSlots(RucksackScreen* screen) {
    AgcFrame frame(&rucksackMenuAgc);
    Point point;
    Point other;
    LoadPanel(&screen->panel, 0);
    screen->panel.SetDepth(1000.0f);
    LoadLabel(&screen->label1, 18);
    LayoutPoint(&frame, 8, point);
    screen->label1.SetPosition(&point);
    screen->label1.SetDepth(900.0f);
    LoadLabel(&screen->label2, 19);
    LayoutPoint(&frame, 9, point);
    screen->label2.SetPosition(&point);
    screen->label2.SetDepth(900.0f);

    LayoutPoint(&frame, 14, point);
    LayoutPoint(&frame, 15, other);
    PositionMenuPageLabels(&screen->label3, &point, &other);
    screen->label3.SetDepth(900.0f);
    LayoutPoint(&frame, 5, point);
    screen->money.SetPosition(&point);
    screen->money.SetDepth(900.0f);
    Field<bool>(&screen->money, 0xFC) = false;
    SetMoneyCounterColors(&screen->money, labelWhite, labelBlack);
    SetMoneyCounterValue(&screen->money, Field<s32>(gSaveGame, 0x11A18));
    SetClockLabelTime(&screen->clock, gClock);
    LayoutPoint(&frame, 13, point);
    SetClockPeriodPosition(&screen->clock, &point);
    LayoutPoint(&frame, 6, point);
    SetClockHourPosition(&screen->clock, &point);
    LayoutPoint(&frame, 7, point);
    SetClockMinutePosition(&screen->clock, &point);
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
    SetActorModelPreview(&screen->frame, 0);
    s32 size = height;
    if (width >= height) {
        size = width;
    }
    screen->frame.radius = size;
    Point center = lbl_8034CE90;
    center.x = left + (width >> 1);
    center.y = top + (height >> 1);
    screen->frame.SetPosition(&center);
    screen->frame.SetDepth(720.0f);
    PlayPreviewCharacterMotion(&screen->frame, 0, 0.5f);
    SetPreviewCharacterExpression(&screen->frame, GetPlayerExpression(&Field<u8>(gSaveGame, 0x11B80)));
    LoadModelPreviewGround(&screen->frame);
    SetMenuSeasonLabel(&screen->season, gClock->Season());
    LayoutPoint(&frame, 3, point);
    screen->season.SetPosition(&point);
    screen->season.SetDepth(900.0f);
    SetMenuDayLabel(&screen->day, gClock->Day());
    LayoutPoint(&frame, 4, point);
    screen->day.SetPosition(&point);
    screen->day.SetDepth(900.0f);

    for (u32 i = 0; i < RucksackButton::Count; ++i) {
        screen->cells[i] = rucksackNavigation[i];
        screen->cells[i].icon = NULL;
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
        ConfigureMenuTab(&screen->tabs[i], &rucksackMenuAgc, 3, i * 2);
        screen->tabs[i].SetDepth(900.0f);
    }
    screen->cursor = screen->Find(0);
    static_cast<ConsoleElement*>(screen->cursor->icon)->GetPosition(&point);
    SetConsoleItemMovement(&screen->highlight, true, 0.3f);
    screen->highlight.SetPosition(&point);
    screen->highlight.SetDepth(660.0f);
}

s32 UpdateRucksackSelectionInput(RucksackScreen* screen) {
    u32 repeat = padCopyStatus.repeat;
    u32 pressed = padCopyStatus.pressed;
    screen->UpdateTabs(repeat, pressed);
    if (IsPreviewMotionFinished(&screen->frame)) {
        screen->PlayStaminaMotion();
    }
    screen->dialog->Start();
    if (!screen->dialog->Tick(repeat, pressed)) {
        screen->HandleInput(repeat, pressed);
    }
    return 0;
}

static inline void ChangeScreen(RucksackScreen* screen, s32 destination) {
    PlaySoundEffect(screen->sound, 3, 0);
    screen->transition.exitMode = 0;
    screen->transition.destination = destination;
    screen->transition.savedCursor = screen->cursor->id;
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
        screen->cursor->confirm(screen, screen->cursor);
    } else if (pressed & 0x200) {
        screen->cursor->cancel(screen, screen->cursor);
    } else if (pressed & 0x800) {
        screen->cursor->buttonY(screen, screen->cursor);
    } else if (pressed & 0x10) {
        screen->cursor->buttonZ(screen, screen->cursor);
    } else if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 145)) {
        PlaySoundEffect(screen->sound, 7, 0);
        screen->cursor->prevPage(screen, screen->cursor);
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 145)) {
        PlaySoundEffect(screen->sound, 7, 0);
        screen->cursor->nextPage(screen, screen->cursor);
    } else if (repeat & 0x400000) {
        screen->cursor->scroll(screen, 2, screen->cursor);
    } else if (repeat & 0x800000) {
        screen->cursor->scroll(screen, 3, screen->cursor);
    } else {
        RucksackButton* cell = screen->cursor;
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
                cell = &screen->cells[screen->category + 25];
            } else {
                cell = &screen->cells[index];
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
    screen->frame.Register(tasks);
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    screen->highlight.Register(tasks);
    for (u32 i = 0; i < 7; ++i) {
        screen->tabs[i].Update(tasks);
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
    screen->label1.Register(tasks);
    screen->label2.Register(tasks);
    screen->label3.Register(tasks);
    screen->money.Register(tasks);
    screen->clock.Register(tasks);
    screen->panel.Register(tasks);
}

void UpdateRucksackSelectionOverlay(RucksackScreen* screen) {
    for (u32 i = 0; i < 25; i++) {
        SetMenuIconOverlayVisible(&screen->items[i], false);
    }
    SetMenuIconOverlayVisible(&screen->equipped, false);
    s32 selection = screen->selection;
    if (selection == 1) {
        SetMenuIconOverlayVisible(&screen->equipped, true);
    } else if (selection < 2 || selection > 352) {
        return;
    } else {
        u32 index = selection - 2;
        if (index / 25 == screen->page) {
            SetMenuIconOverlayVisible(&screen->items[index - screen->page * 25], true);
        }
    }
}

void ScrollRucksackWindowTabs(RucksackScreen* screen, s32 direction) {
    if (screen->selection != 0) {
        return;
    }
    if (direction == 2) {
        SelectMenuTab(&screen->categories, screen->categories.current - 1);
    } else if (direction == 3) {
        SelectMenuTab(&screen->categories, screen->categories.current + 1);
    } else {
        return;
    }
    screen->category = screen->categories.current;
    screen->page = 0;
    screen->UpdateItems();
    screen->UpdatePageArrows();
    screen->UpdateFocus();
    u8 id = screen->cursor->id;
    if (id >= 25 && id <= 31) {
        screen->Select(screen->category + 25);
    } else {
        screen->Select(id);
    }
    PlaySoundEffect(screen->sound, 5, 0);
}

void SelectRucksackWindowItem(RucksackScreen* screen) {
    u8 id = screen->cursor->id;
    if (id == RucksackButton::Hand && screen->player->item == 0 && screen->player->carried != 0) {
        PlaySoundEffect(screen->sound, 2, 0);
        return;
    }
    if (screen->selection != 0) {
        screen->Exchange();
        screen->UpdateItems();
        screen->selection = 0;
        screen->UpdateFocus();
        screen->UpdateSelection();
    } else {
        u32 index = id;
        index += screen->page * 25;
        screen->selection = index + 2;
        screen->UpdateFocus();
    }
    PlaySoundEffect(screen->sound, 3, 0);
}
}
