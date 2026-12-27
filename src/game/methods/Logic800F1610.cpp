#ifdef AWL_HOST
#include "game/RucksackWindow.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/ScreenEffect.h"

struct RucksackInput {
    u8 data[0x1C];
    u8 leftTrigger, rightTrigger;
};

extern "C" {
extern RucksackInput padCopyStatus;
extern SoundManager* gSoundManager;
void ResetMenuAudio();
void KillAllParticles();
void KillAllParticleGenerators();
s32 BeginRucksackMenuUpdate(RucksackMenu*, u32);
u8 TryPlayRucksackFatigueWarning(RucksackMenu*);
s32 GetStaminaEffectPercent(PlayerStatus*);
void PlayCriticalStaminaPreviewMotion(ModelPreview*, f32);
void PlayLowStaminaPreviewMotion(ModelPreview*, f32);
void PlayPreviewCharacterMotion(ModelPreview*, s32, f32);
void UpdateRucksackPageNumber(RucksackMenu*);
void StartRucksackFadeIn(RucksackMenu*);
s32 WaitForRucksackFadeIn(RucksackMenu*);
void StartRucksackFadeOut(RucksackMenu*);
void SelectRucksackWindowTab(RucksackMenu*);
void ScrollRucksackWindowTabs(RucksackMenu*, s32);
void SelectRucksackWindowItem(RucksackMenu*);
void SelectRucksackWindowHeldItem(RucksackMenu*);
void BuildRucksackWindowSlots(RucksackMenu*);
void HandleRucksackWindowInput(RucksackMenu*, u32, u32);
void QueueRucksackWindowWidgets(RucksackMenu*);
u8 BeginRucksackSelection(RucksackMenu*);
s32 UpdateRucksackSelectionInput(RucksackMenu*);
void UpdateRucksackSelectionOverlay(RucksackMenu*);
void UpdateConsoleItemAnimation(ConsoleItem*);
void UpdateModelPreviewActors(ModelPreview*);
void UpdateMenuArrowAnimation(IconElement*);
void SetMenuIconActor(MenuIcon*, s32);
s32 GetMenuActorPreviewIndex(s32);
}

TabSet::TabSet(MenuTab* items, s32 size) : tabs(items), count(size), current(0) {
    SelectMenuTab(this, current);
}

RucksackMenu::RucksackMenu()
    : selected(NULL), entries(slots), count(RucksackButton::Count), panel(NULL),
      left(1, NULL, 0, 0, 0, NULL), right(1, NULL, 0, 0, 0, NULL), pageLabel(3),
      money(12, 500.0f), clock(0, 3), season(0), day(3, 0), model(500.0f),
      bag(&gSaveGame->rucksack), player(&gSaveGame->player), sound(gSoundManager),
      phase(StartFadeIn), group(0), page(0), source(0), closing(false),
      control1(NULL), control2(NULL), categories(tabs, 7) {
    ResetMenuAudio();
}

RucksackInventory::RucksackInventory() {
    BuildSlots();
    UpdateItems();
    UpdatePageArrows();
    UpdateFocus();
    Select(selected->id);
    Focus(selected->icon, true);
}

RucksackMenu::~RucksackMenu() {}

s32 RucksackMenu::BeginUpdate(u32 events) { return BeginRucksackMenuUpdate(this, events); }
u8 RucksackMenu::TryPlayFatigueWarning() { return TryPlayRucksackFatigueWarning(this); }
u32 RucksackMenu::Pages() { return (bag->Size(group) + 24) / 25; }
void RucksackMenu::UpdatePageNumber() { UpdateRucksackPageNumber(this); }
void RucksackMenu::FadeIn() { StartRucksackFadeIn(this); }
s32 RucksackMenu::WaitFadeIn() { return WaitForRucksackFadeIn(this); }
void RucksackMenu::FadeOut() { StartRucksackFadeOut(this); }
void RucksackMenu::SelectTab() { SelectRucksackWindowTab(this); }
void RucksackMenu::ScrollTabs(s32 direction) { ScrollRucksackWindowTabs(this, direction); }
void RucksackMenu::SelectItem() { SelectRucksackWindowItem(this); }
void RucksackMenu::SelectHeldItem() { SelectRucksackWindowHeldItem(this); }
void RucksackMenu::BuildSlots() { BuildRucksackWindowSlots(this); }
void RucksackMenu::HandleControls(u32 repeat, u32 pressed) {
    HandleRucksackWindowInput(this, repeat, pressed);
}
void RucksackMenu::DrawWidgets() { QueueRucksackWindowWidgets(this); }
u8 RucksackMenu::BeginSelection() { return BeginRucksackSelection(this); }
s32 RucksackMenu::UpdateSelectionInput() { return UpdateRucksackSelectionInput(this); }
void RucksackMenu::UpdateFocus() { UpdateRucksackSelectionOverlay(this); }

void RucksackMenu::Focus(void* icon, bool selected) {
    static_cast<ConsoleElement*>(icon)->SetState(selected ? 2 : 3);
}

void RucksackMenu::UpdateWidgets() {
    UpdateConsoleItemAnimation(&cursor);
    UpdateModelPreviewActors(&model);
    UpdateMenuArrowAnimation(&left);
    UpdateMenuArrowAnimation(&right);
}

void RucksackMenu::UpdatePageArrows() {
    left.visible = page != 0;
    right.visible = page != Pages() - 1;
}

void RucksackMenu::UpdatePreview() {
    SetMenuIconItem(&equipped, player->item);
    if (player->item) {
        SetMenuIconRotation(&equipped, -0.5235988f, 0.2617994f, 0.0f);
    } else if (player->carried) {
        SetMenuIconActor(&equipped, GetMenuActorPreviewIndex(player->carried));
        SetMenuIconRotation(&equipped, 0.0f, 0.0f, 0.0f);
    }
}

s32 RucksackMenu::GetStaminaMotion() {
    const u32 percent = GetStaminaEffectPercent(player);
    if (percent <= 20) return 20;
    if (percent <= 40) return 22;
    return 0;
}

u8 RucksackMenu::PlayStaminaMotion() {
    switch (GetStaminaMotion()) {
    case 20: PlayCriticalStaminaPreviewMotion(&model, 0.5f); break;
    case 22: PlayLowStaminaPreviewMotion(&model, 0.5f); break;
    default: PlayPreviewCharacterMotion(&model, 0, 0.5f); break;
    }
    return model.kind == 1;
}
#else
#include "game/ScreenEffect.h"
#include "game/Rucksack.h"
#include "game/RucksackMenu.h"
#include "game/Agc.h"
#include "game/ConsoleElement.h"

template <class T> struct LabelDrawTask : DrawTask {
    LabelDrawTask(T* value) : owner(value) {}

    T* owner;
    virtual s32 Draw(u32);
};

struct MenuText {
    MenuText();
    virtual ~MenuText();
    u32 capacity;
    u8* data;
};

struct MenuRendererBase {
    virtual ~MenuRendererBase() {}

    Point position;
    u8 data0c[0x14];
    u32 foreground, background, secondary;
    u8 data2c[0x20];

    void SetPosition(f32 x, f32 y) {
        position.x = x;
        position.y = y;
    }
};

struct MenuRenderer : MenuRendererBase {
    MenuRenderer(s32 font, u32 foreground, u32 background);

    virtual ~MenuRenderer() {}
};

struct Label : ConsoleElement {
    virtual ~Label();
    virtual void GetPosition(Point*);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    Point position, offset;
    f32 depth;
    s32 width, height;
    MenuText text;
    MenuRenderer renderer;
    LabelDrawTask<Label> task;
};

struct IconBase : ConsoleElement {
    IconBase(s32, s32, s32, s32, s32);
    virtual ~IconBase();
    virtual void GetPosition(Point*);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    u8 field08[0x154 - 8];
};

struct MenuBox {
    virtual ~MenuBox() {}

    u8 field04[0x34];
};

struct TextIcon : IconBase {
    virtual ~TextIcon() {}

    MenuText text;
    Label label;
    MenuBox box;
    u8 field230[0x28];
    LabelDrawTask<TextIcon> draw;
};

struct DetailIcon : TextIcon {
    DetailIcon();

    virtual ~DetailIcon() {}

    MenuText detail;
    u32 number;
};

struct MenuSprite {
    virtual ~MenuSprite() {}

    u8 field04[0xC];
    AgcGroup group;
    AgcAnimation animation;
};

struct AnimatedLabel : ConsoleElement {
    AnimatedLabel(s32, f32);

    virtual ~AnimatedLabel() {}

    virtual void GetPosition(Point*);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    MenuSprite sprite;
    MenuRenderer renderer;
    u8 fieldF0[0x28];
    LabelDrawTask<AnimatedLabel> draw;
    LabelDrawTask<MenuSprite> drawSprite;
};

struct DialogRequest : MessageRequest {};

struct MenuDialog {
    MenuDialog();
    virtual ~MenuDialog();
    virtual void Request(s32 id, s32 item, s32 value);
    virtual void Cancel();
    virtual void Start();
    virtual bool Tick(u32 repeat, u32 pressed);
    virtual void Show(s32 id, s32 option, s32 state, s32 offset);
    virtual void Open(DialogRequest*) = 0;
    virtual void Close(s32*) = 0;

    DialogState state;
    DialogRequest request;
};

struct MenuPanel {
    MenuPanel(s32, s32);
    ~MenuPanel();
    u8 data[0x210];
};

struct CounterLabel {
    explicit CounterLabel(s32);
    ~CounterLabel();
    u8 data[0x94];
};

struct SplitLabel {
    SplitLabel(s32, s32);
    ~SplitLabel();
    u8 data[0xF4];
};

struct MenuCursor : RucksackPreview {
    explicit MenuCursor(f32);
    ~MenuCursor();
};

struct SavedRucksackView {
    s32 field00;
    MenuTransition transition;
};

struct RucksackInput {
    u8 field00[0x1C];
    u8 leftTrigger;
    u8 rightTrigger;
};

struct RucksackMenu : Task, virtual MenuDialog {
    RucksackMenu();
    virtual ~RucksackMenu();
    virtual s32 BeginUpdate(u32);

    // Menu-specific callbacks follow the four task interfaces.
    virtual s32 Draw(u32);
    virtual u8 TryPlayRucksackFatigueWarning();
    virtual s32 GetRucksackStaminaMotion();
    virtual u8 PlayRucksackStaminaMotion();
    virtual u32 GetRucksackPageCount();
    virtual void RefreshPage();
    virtual void UpdateRucksackPageArrows();
    virtual void UpdateRucksackPageNumber();
    virtual void SelectRucksackSlot();
    virtual void UpdateRucksackSelectionLabel();
    virtual void RefreshEquipped();
    virtual void ExchangeRucksackItems();
    virtual void StartRucksackFadeIn();
    virtual s32 WaitForRucksackFadeIn();
    virtual void StartRucksackFadeOut();
    virtual u8 Finish();
    virtual void MarkRucksackClosing();
    virtual void UpdateTabs(u32 repeat, u32 pressed);
    virtual void SelectTab() = 0;
    virtual void ScrollTabs(s32 direction) = 0;
    virtual void SelectItem() = 0;
    virtual void SelectHeldItem() = 0;
    virtual void CancelSelection() = 0;
    virtual void ShowRucksackSlotHelp();
    virtual void SelectPreviousRucksackPage();
    virtual void SelectNextRucksackPage();
    virtual void SetRucksackSlotFocus();
    virtual void OnClose();
    virtual void BuildSlots() = 0;
    virtual void UpdateWidgets() = 0;
    virtual void HandleInput(u32 repeat, u32 pressed) = 0;
    virtual void DrawWidgets() = 0;
    virtual u8 BeginSelection() = 0;
    virtual s32 UpdateSelectionInput() = 0;
    virtual void UpdateFocus() = 0;
    virtual void Open(DialogRequest*);
    virtual void Close(s32*);
    virtual void Show(s32 id, s32 option, s32 state, s32 offset);
    virtual void FinishRucksackMessageRequest();
    virtual void FinishRucksackMessageClear();

    // The constructor needs the concrete widget types in the RucksackMenuData layout.
    RucksackButton slots[RucksackButton::Count];
    RucksackButton* selected;
    RucksackButton* entries;
    u32 count;
    ItemIcon items[25];
    ItemIcon equipped;
    ItemIcon preview;
    IconBase icon;
    DetailIcon cursor;
    TabIcon left;
    TabIcon right;
    PageLabel pageLabel;
    AnimatedLabel label;
    MenuPanel panel;
    CounterLabel counter;
    SplitLabel caption;
    MenuCursor model;
    Rucksack* bag;
    PlayerStatus* player;
    SoundManager* sound;
    MenuPhase phase;
    s32 group;
    u32 page;
    s32 source;
    bool closing;
    MenuTransition transition;
};

extern "C" {
extern u8* gSaveGame;
extern SoundManager* gSoundManager;
extern RucksackInput padCopyStatus;
extern SavedRucksackView* gRuntimeState;
void ResetMenuAudio();
void KillAllParticles();
void KillAllParticleGenerators();
}

RucksackMenu::RucksackMenu()
    : selected(NULL), entries(slots), count(RucksackButton::Count), equipped(500.0f), preview(500.0f),
      icon(0, 0, 0, 0, 0), left(1, 0, 0, 0, 0, 0), right(1, 0, 0, 0, 0, 0), pageLabel(3),
      label(12, 500.0f), panel(0, 3), counter(0), caption(3, 0), model(500.0f),
      bag(reinterpret_cast<Rucksack*>(gSaveGame + 0x50)),
      player(reinterpret_cast<PlayerStatus*>(gSaveGame + 0x11B80)),
      sound(gSoundManager), phase(StartFadeIn), group(0), page(0), source(0), closing(false) {
    transition.current = 32;
    transition.destination = 32;
    transition.exitMode = 0;
    transition.savedCursor = transition.field10 = transition.field14 = 0;
    ResetMenuAudio();
}

RucksackMenu::~RucksackMenu() {}
#endif

u8 RucksackMenu::Finish() {
    if (!gScreenEffects->fade.IsFading()) {
        OnClose();
        KillAllParticles();
        KillAllParticleGenerators();
#ifdef AWL_HOST
        gRuntimeState->field04 = transition.current;
        gRuntimeState->field08 = transition.destination;
        gRuntimeState->field0C = transition.exitMode;
        gRuntimeState->coordinates.x = transition.savedCursor;
        gRuntimeState->coordinates.y = transition.field10;
        gRuntimeState->coordinates.z = transition.field14;
#else
        gRuntimeState->transition = transition;
#endif
        phase = Closing;
        return 1;
    }
    return 0;
}

void RucksackMenu::UpdateTabs(u32 repeat, u32 pressed) {
    u8 leftTrigger = padCopyStatus.leftTrigger;
    u8 rightTrigger = padCopyStatus.rightTrigger;
#ifdef AWL_HOST
    left.steady = (pressed & 0x01000000) || ((repeat & 0x01000000) && leftTrigger >= 145);
    right.steady = !left.steady &&
                   ((pressed & 0x02000000) || ((repeat & 0x02000000) && rightTrigger >= 145));
#else
    if ((pressed & 0x01000000) || ((repeat & 0x01000000) && leftTrigger >= 145)) {
        left.pressed = true;
        right.pressed = false;
    } else if ((pressed & 0x02000000) || ((repeat & 0x02000000) && rightTrigger >= 145)) {
        left.pressed = false;
        right.pressed = true;
    } else {
        left.pressed = false;
        right.pressed = false;
    }
#endif
}

#ifdef AWL_HOST
void RucksackMenu::UpdateItems() {
#else
void RucksackMenu::RefreshPage() {
#endif
    u32 start = page * 25;
    for (u32 i = 0; i < 25; ++i) {
        s32 item, quantity;
        bag->Read(&item, &quantity, group, start + i);
#ifdef AWL_HOST
        SetMenuIconItem(&items[i], item);
        SetMenuIconQuantity(&items[i], quantity);
    }
    UpdatePreview();
#else
        items[i].SetItem(item);
        items[i].SetQuantity(quantity);
    }
    RefreshEquipped();
#endif
}
