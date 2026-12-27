#ifdef AWL_HOST
#include "dolphin/pad.h"
#include "game/Agc.inl"
#include "game/FrameEvents.h"
#include "game/FrameSelection.h"
#include "game/Memory.h"
#include "game/RucksackWindow.h"
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
#include "sdk/world.h"
#include "wlp1/DigsiteScene.h"

extern AgcKeys<11> frameKeys_Wlp1_02F0;
extern "C" {
extern Agc treasureGraphics;
void LoadDigsiteMenuResources();
void ReleaseDigsiteMenuResources();
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
void SetMenuSeasonLabel(CounterLabel*, s32);
void SetMenuDayLabel(SplitLabel*, u16);
MoneyCounter* SetMoneyCounterValue(MoneyCounter*, s32);
void SetClockLabelTime(ClockLabel*, const GameTime*);
MenuIcon* SetMenuIconSpinning(MenuIcon*, bool);
void SetPreviewCharacterExpression(ModelPreview*, s32);
void PlayPreviewCharacterMotion(ModelPreview*, s32, f32);
void UpdateConsoleItemAnimation(ConsoleItem*);
void UpdateModelPreviewActors(ModelPreview*);
void QueueMenuLightingUpdate(TaskManager*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
}

namespace {
Point Position(u32 index) {
    const AgcKey& key = frameKeys_Wlp1_02F0.entries[index];
    const AgcFrameData* frame = treasureGraphics.Frame(key.root, key.group, key.frame);
    Point point = {static_cast<f32>(frame->x), static_cast<f32>(frame->y)};
    return point;
}

void Place(ConsoleElement& element, const Point& position, f32 depth) {
    element.SetPosition(&position);
    element.SetDepth(depth);
}

void PlaceIcon(MenuIcon& icon, const Point& position, f32 depth) {
    Place(icon, position, depth);
    SetMenuIconRotation(&icon, -0.5235988f, 0.2617994f, 0.0f);
    icon.showBackground = false;
}

struct DigsiteMenu : RucksackMenu {
    DigsiteMenu();
    u32 Pages() override { return 1; }
    void SelectItem() override {}
    void ScrollTabs(s32) override {}
    void CancelSelection() override;
    void HandleControls(u32 repeat, u32 pressed) override;
    void BuildSlots() override;
    void UpdateWidgets() override;
    void DrawWidgets() override;
};

DigsiteMenu::DigsiteMenu() {
    BuildSlots();
    for (u32 i = 0; i < 25; ++i) {
        s32 item, quantity;
        gSaveGame->digFindBox.Read(&item, &quantity, i);
        SetMenuIconItem(&items[i], item);
        SetMenuIconQuantity(&items[i], quantity);
    }
    UpdatePageArrows();
    Select(0);
}

void DigsiteMenu::BuildSlots() {
    const AgcKey& key = frameKeys_Wlp1_02F0.entries[0];
    ConfigureConsoleItem(&panel, &treasureGraphics, key.root, key.group, key.frame, NULL);
    panel.SetDepth(1000.0f);
    Place(money, Position(5), 900.0f);
    money.visible = false;
    SetMoneyCounterValue(&money, gSaveGame->money.amount.value);
    SetClockLabelTime(&clock, gClock);
    Point period = Position(10), hour = Position(6), minute = Position(7);
    clock.periodLabel.SetPosition(&period);
    clock.hourLabel.SetPosition(&hour);
    clock.minuteLabel.SetPosition(&minute);
    clock.SetDepth(900.0f);
    SetMenuSeasonLabel(&season, gClock->Season());
    Place(season, Position(3), 900.0f);
    SetMenuDayLabel(&day, gClock->Day());
    Place(day, Position(4), 900.0f);

    SetMenuIconItem(&preview, NoItem);
    Point origin = {0.0f, 0.0f};
    PlaceIcon(preview, origin, 640.0f);
    SetMenuIconSpinning(&preview, true);
    const Point grid = Position(8);
    for (s32 i = 0; i < 25; ++i) {
        Point center = {grid.x + 24 + (i % 5) * 48, grid.y + 24 + (i / 5) * 48};
        PlaceIcon(items[i], center, 720.0f);
    }

    const Point top = Position(1), bottom = Position(2);
    const s32 width = bottom.x - top.x, height = bottom.y - top.y;
    SetActorModelPreview(&model, 0);
    model.radius = width >= height ? width : height;
    Point center = {top.x + (width >> 1), top.y + (height >> 1)};
    Place(model, center, 720.0f);
    PlayPreviewCharacterMotion(&model, 0, 0.5f);
    SetPreviewCharacterExpression(&model, GetPlayerExpression(player));
    LoadModelPreviewGround(&model);

    for (s32 i = 0; i < RucksackButton::Count; ++i) {
        slots[i] = rucksackNavigation[i];
        slots[i].icon = i < 25 ? &items[i] : NULL;
    }
    // The single grid wraps vertically in place of the backpack tabs and hand.
    for (s32 i = 0; i < 5; ++i) {
        slots[i].up = i + 20;
        slots[i + 20].down = i;
    }
    selected = &slots[0];
    SetConsoleItemMovement(&cursor, true, 0.3f);
    Place(cursor, items[0].position, 660.0f);
}

void DigsiteMenu::CancelSelection() {
    transition.current = 21;
    transition.destination = 32;
    transition.savedCursor = 0;
    phase = StartFadeOut;
    PlaySoundEffect(sound, 2, NULL);
}

void DigsiteMenu::HandleControls(u32 repeat, u32 pressed) {
    if (pressed & PAD_BUTTON_START) {
        CancelSelection();
    } else if ((pressed & PAD_BUTTON_X) && !(pressed & (PAD_BUTTON_A | PAD_BUTTON_B))) {
        selected->buttonX(this, selected);
    } else {
        RucksackMenu::HandleControls(repeat, pressed & ~PAD_BUTTON_X);
    }
}

void DigsiteMenu::UpdateWidgets() {
    UpdateConsoleItemAnimation(&cursor);
    UpdateModelPreviewActors(&model);
}

void DigsiteMenu::DrawWidgets() {
    QueueMenuLightingUpdate(gTasks);
    model.Register(gTasks);
    QueueMenuBlending(gTasks);
    QueueMenuAgcPass(gTasks);
    cursor.Register(gTasks);
    season.Register(gTasks);
    day.Register(gTasks);
    clock.Register(gTasks);
    money.Register(gTasks);
    if (preview.item != NoItem) preview.Register(gTasks);
    for (u32 i = 0; i < 25; ++i) items[i].Register(gTasks);
    panel.Register(gTasks);
}
} // namespace

SceneConsoleDigsite::SceneConsoleDigsite(s32 scene) : Scene(scene), effects(AwlCreateWorldEffects()) {
    LoadDigsiteMenuResources();
    menu = new ("SceneConsoleDigsite.cpp", 33) DigsiteMenu;
    gTasks->Register(menu, 0xE001);
}

SceneConsoleDigsite::~SceneConsoleDigsite() {
    delete menu;
    ReleaseDigsiteMenuResources();
    AwlDestroyWorldEffects(effects);
}

s32 SceneConsoleDigsite::Leave() {
    if (menu && menu->closing) {
        delete menu;
        menu = NULL;
        gSceneController->Return();
    }
    return 0;
}
#else
#include "game/RucksackPages.h"

namespace RucksackPages {
extern "C" u8* gSaveGame;

Digsite::Digsite() : digsite(gSaveGame + 0x1188C) {
    BuildSlots();
    UpdateItems();
    UpdatePageArrows();
    Select(0);
}
} // namespace RucksackPages
#endif
