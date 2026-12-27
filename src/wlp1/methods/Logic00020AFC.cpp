#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/SaveGame.h"
#include "wlp1/OrderScreen.h"

extern AgcKeys<29> frameKeys_Wlp1_2030;

namespace OrderChoices {
extern "C" {
extern Agc orderGraphics;
extern Agc* activeMenu;
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
void SetMoneyCounterColors(MoneyCounter*, u32, u32);
MoneyCounter* SetMoneyCounterValue(MoneyCounter*, s32);
}

static Point OrderPosition(u32 index) {
    const AgcKey& key = frameKeys_Wlp1_2030.entries[index];
    const AgcFrameData* frame = orderGraphics.Frame(key.root, key.group, key.frame);
    Point point = {static_cast<f32>(frame->x), static_cast<f32>(frame->y)};
    return point;
}

static void InitSalePicture(ConsoleItem& picture, u32 index, AgcFrame* frame, f32 depth) {
    const AgcKey& key = frameKeys_Wlp1_2030.entries[index];
    ConfigureConsoleItem(&picture, &orderGraphics, key.root, key.group, key.frame, frame);
    picture.SetDepth(depth);
}

static void InitSaleIcon(InventorySlot& slot, s32 index, u32 key) {
    slot.Init(&orderGraphics, index);
    const Point position = OrderPosition(key);
    slot.SetPosition(&position);
    slot.SetDepth(300.0f);
}

extern "C" void InitializeOrderMenuWidgets(OrderMenu* self) {
    AgcFrame frame(&orderGraphics);
    for (int i = 0; i < 8; ++i) {
        self->buttons[i] = orderButtons[i];
    }
    InitSalePicture(self->background, 0, NULL, 1000.0f);
    InitSalePicture(self->first, 16, &frame, 300.0f);
    InitSalePicture(self->second, 15, &frame, 300.0f);
    const Point counter = OrderPosition(11);
    self->moneyCounter.SetPosition(&counter);
    self->moneyCounter.SetDepth(300.0f);
    SetMoneyCounterColors(&self->moneyCounter, labelWhite, labelBlack);
    self->moneyCounter.visible = false;
    SetMoneyCounterValue(&self->moneyCounter, ::gSaveGame->money.amount.value);
    SetListMenuOverlayDepths(&self->choices);

    const MenuIconKey& key = menuIconKeys[25];
    SetNumberPickerIcon(&self->quantity, activeMenu, key.root, key.group, key.animated);
    const Point quantity = {0.0f, 64.0f};
    self->quantity.centered = true;
    self->quantity.SetPosition(&quantity);
    self->quantity.SetDepth(80.0f);

    InitSaleIcon(self->itemSlot, 0, 6);
    InitSaleIcon(self->named, 0, 6);
    for (s32 i = 0; i < 3; ++i) {
        InitSaleIcon(self->models[i], i, i + 7);
    }
    InitSaleIcon(self->product, 0, 14);
    InitSaleIcon(self->alternate, 0, 10);
    self->cursor.SetDepth(60.0f);
    self->cursor.enabled = false;
    SetConsoleItemMovement(&self->cursor, true, 0.3f);

    self->Find(0)->icon = &self->itemSlot.overlay;
    for (int i = 0; i < 3; ++i) {
        self->Find(i + 1)->icon = &self->models[i].overlay;
    }
    self->Find(4)->icon = &self->product.overlay;
    self->Find(5)->icon = &self->alternate.overlay;
    self->Find(6)->icon = &self->first;
    self->Find(7)->icon = &self->second;
    self->selected = self->Find(0);
    self->active = ::gSaveGame->orderSelection;
    InitializeOrderMenuBalance(self);
}
} // namespace OrderChoices
#else
struct PriceMenu;

struct PricePoint {
    f32 x, y;
};

struct PriceWidget : VirtualSlots<4, 8> {
    virtual void SetPosition(const PricePoint& position);
    virtual void GetPosition(PricePoint& position) const;
    virtual void SetDepth(f32 depth);
};

struct PriceButton {
    typedef void (*Action)(PriceMenu*, PriceButton*);
    u8 id;
    PriceWidget* widget;
    u8 up, down, left, right;
    Action confirm;
    Action cancel;
    Action buttonX;
    Action buttonY;
    Action buttonZ;
    Action previousPage;
    Action nextPage;
    void (*scroll)(PriceMenu*, s32, PriceButton*);
    void (*focus)(PriceMenu*, PriceWidget*, bool);
    u8 messageType;
    u16 message;
    u16 field34;
};

extern "C" {
extern u32 consoleAgcNodeVtable[];
extern u32 consoleStorageElementVtable[];
extern u32 agcFrameVtable[];
extern const Vec unitScaleVector;
}

void SelectFrame_Wlp1_1FC28(AgcFrameSlot*, u32);

// The frame uses module-specific base tables during construction and teardown.
struct SaleFrame {
    u32* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    SaleFrame(Agc* agc, const Vec& start)
        : table(consoleAgcNodeVtable), resource(agc), position(start), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = agcFrameVtable;
    }

    void Destroy() {
        table = agcFrameVtable;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, PricePoint& position) {
        SelectFrame_Wlp1_1FC28(reinterpret_cast<AgcFrameSlot*>(this), index);
        position.x = frame->x;
        position.y = frame->y;
    }
};

struct SaleIcon {
    virtual ~SaleIcon();
    virtual void Init(Agc* resource, s32 index);
    virtual void SetPosition(const PricePoint& position);
    virtual void SetDepth(f32 depth);
    u8 data[0x154];
    PriceWidget overlay;

    PriceWidget* Widget() {
        return &overlay;
    }
};

template <int Size> struct PriceIcon : SaleIcon {
    u8 state[Size - 0x160];
};

struct PriceMenu {
    u8 prefix[0x50];
    PriceButton buttons[8];
    PriceButton* table;
    u32 count;
    PriceButton* selected;
    u8 inventory[0x108];
    u8 background[0x154];
    u8 left[0x154];
    u8 right[0x154];
    PriceIcon<0x758> item;
    PriceIcon<0x6A0> named;
    PriceIcon<0x79C> models[3];
    PriceIcon<0x69C> product;
    PriceIcon<0x69C> alternate;
    u8 cursor[0x284];
    u8 counter[0x150];
    u8 panel[0x334];
    u8 control[0x570];

    PriceButton* Find(u8 id) {
        for (u32 i = 0; i < count; ++i) {
            if (table[i].id == id) {
                return &table[i];
            }
        }
        return NULL;
    }
};

extern AgcKeys<29> frameKeys_Wlp1_2030;
extern "C" {
extern Agc orderGraphics;
extern Agc* activeMenu;
extern u8* gSaveGame;
extern const u32 labelWhite;
extern const u32 labelBlack;
extern PriceButton lbl_2_data_1E70[8];
extern AgcKey consoleIconKeys[];
void InitializeOrderMenuBalance(PriceMenu*);
void CopyOrderSelection(void*, void*);
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void SetConsoleItemMovement(void*, u8, f32);
void SetMoneyCounterColors(void*, u32, u32);
void* SetMoneyCounterValue(void*, s32);
void SetListMenuOverlayDepths(void*);
void SetNumberPickerIcon(void*, Agc*, u16, u16, u8);
void EnableNumberPickerCentering(void*);
}

static inline void InitSalePicture(u8* picture, u32 key, SaleFrame* frame, f32 depth) {
    ConfigureConsoleItem(picture, &orderGraphics, frameKeys_Wlp1_2030.entries[key].root,
                frameKeys_Wlp1_2030.entries[key].group, frameKeys_Wlp1_2030.entries[key].frame,
                reinterpret_cast<AgcFrameSlot*>(frame));
    reinterpret_cast<PriceWidget*>(picture)->SetDepth(depth);
}

static inline void InitSaleIcon(SaleIcon& icon, s32 index, SaleFrame& frame, u32 key,
                                PricePoint& pos) {
    icon.Init(&orderGraphics, index);
    frame.Position(key, pos);
    icon.SetPosition(pos);
    icon.SetDepth(300.0f);
}

extern "C" void InitializeOrderMenuWidgets(PriceMenu* self) {
    SaleFrame frame(&orderGraphics, origin);
    PricePoint pos;
    for (int i = 0; i < 8; ++i) {
        self->buttons[i] = lbl_2_data_1E70[i];
    }
    InitSalePicture(self->background, 0, NULL, 1000.0f);
    InitSalePicture(self->left, 16, &frame, 300.0f);
    InitSalePicture(self->right, 15, &frame, 300.0f);
    frame.Position(11, pos);
    reinterpret_cast<PriceWidget*>(self->counter)->SetPosition(pos);
    reinterpret_cast<PriceWidget*>(self->counter)->SetDepth(300.0f);
    SetMoneyCounterColors(self->counter, labelWhite, labelBlack);
    self->counter[0xFC] = 0;
    SetMoneyCounterValue(self->counter, Field<s32>(gSaveGame, 0x11A18));
    SetListMenuOverlayDepths(self->panel);

    const AgcKey& key = consoleIconKeys[25];
    u8 root = key.root;
    u8 group = key.group;
    SetNumberPickerIcon(self->control, activeMenu, root, group, consoleIconKeys[25].frame);
    pos.x = 0.0f;
    pos.y = 64.0f;
    EnableNumberPickerCentering(self->control);
    reinterpret_cast<PriceWidget*>(self->control)->SetPosition(pos);
    reinterpret_cast<PriceWidget*>(self->control)->SetDepth(80.0f);

    InitSaleIcon(self->item, 0, frame, 6, pos);
    InitSaleIcon(self->named, 0, frame, 6, pos);
    for (s32 i = 0; i < 3; ++i) {
        InitSaleIcon(self->models[i], i, frame, i + 7, pos);
    }
    InitSaleIcon(self->product, 0, frame, 14, pos);
    InitSaleIcon(self->alternate, 0, frame, 10, pos);
    reinterpret_cast<PriceWidget*>(self->cursor)->SetDepth(60.0f);
    self->cursor[0x255] = 0;
    SetConsoleItemMovement(self->cursor, 1, 0.3f);

    self->Find(0)->widget = self->item.Widget();
    self->Find(1)->widget = self->models[0].Widget();
    self->Find(2)->widget = self->models[1].Widget();
    self->Find(3)->widget = self->models[2].Widget();
    self->Find(4)->widget = self->product.Widget();
    self->Find(5)->widget = self->alternate.Widget();
    self->Find(6)->widget = reinterpret_cast<PriceWidget*>(self->left);
    self->Find(7)->widget = reinterpret_cast<PriceWidget*>(self->right);
    self->selected = self->Find(0);
    CopyOrderSelection(self->inventory, gSaveGame + 0x111DC);
    InitializeOrderMenuBalance(self);
    frame.Destroy();
}
#endif
