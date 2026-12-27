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

u8 RucksackMenu::Finish() {
    if (!gScreenEffects->fade.IsFading()) {
        OnClose();
        KillAllParticles();
        KillAllParticleGenerators();
        gRuntimeState->transition = transition;
        phase = Closing;
        return 1;
    }
    return 0;
}

void RucksackMenu::UpdateTabs(u32 repeat, u32 pressed) {
    u8 leftTrigger = padCopyStatus.leftTrigger;
    u8 rightTrigger = padCopyStatus.rightTrigger;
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
}

void RucksackMenu::RefreshPage() {
    u32 start = page * 25;
    for (u32 i = 0; i < 25; ++i) {
        s32 item, quantity;
        bag->Read(&item, &quantity, group, start + i);
        items[i].SetItem(item);
        items[i].SetQuantity(quantity);
    }
    RefreshEquipped();
}
