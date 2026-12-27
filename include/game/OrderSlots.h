#ifndef GAME_ORDERSLOTS_H
#define GAME_ORDERSLOTS_H

#include "game/Agc.h"
#include "game/Task.h"
#include "game/Virtual.h"

struct IconOrigin {
    f32 x, y;
};

struct IconPicture : VirtualPrefix<4> {
    IconPicture(Agc* resource = NULL, s32 root = 0, s32 group = 0, s32 frame = 0,
                void* target = NULL);
    virtual void SetPosition(const IconOrigin&);
    ~IconPicture();
    u8 data[0x14C];
};

struct IconLabel : VirtualPrefix<4> {
    IconLabel(s32 style);
    virtual void SetPosition(const IconOrigin&);
    ~IconLabel();
    u8 data[0x90];
};

template <int Pass> struct IconDraw : DrawTask {
    virtual ~IconDraw() {}
    virtual s32 Draw(u32);

    u32 data;
};

struct CounterBackground {
    virtual ~CounterBackground() {}

    u8 data[12];
    AgcGroup group;
    AgcAnimation animation;
};

struct IconTextBase {
    virtual ~IconTextBase() {}
    virtual void Begin() = 0;
    virtual bool Next(const u8** text) = 0;
    virtual bool HasBreak(const u8* text) = 0;
    virtual bool AtEnd(const u8* text) = 0;
    virtual void NewLine();
};

struct IconText : IconTextBase {
    virtual ~IconText() {}
    virtual void Begin();
    virtual bool Next(const u8** text);
    virtual bool HasBreak(const u8* text);
    virtual bool AtEnd(const u8* text);
    virtual void NewLine();

    u8 data[0x48];
};

struct IconCounter : VirtualPrefix<4> {
    IconCounter(s32 digits, f32 depth);

    virtual void SetPosition(const IconOrigin&);
    ~IconCounter() {}

    void SetColors(u32 first, u32 second);
    void SetWidth(s32 width);

    CounterBackground background;
    IconText text;
    u8 state[0xC];
    u8 visible;
    u8 fields[0x1B];
    IconDraw<0> back;
    IconDraw<1> front;
};

struct InventorySlot {
    InventorySlot();
    void InitIcon(Agc*);
    virtual ~InventorySlot() {}
    virtual void Init(Agc*, s32 index) = 0;
    virtual void SetPosition(IconOrigin&);
    virtual void SetDepth(f32);
    virtual void SetVisible(s32);

    IconPicture background;
    IconPicture overlay;
    IconLabel caption;
    IconOrigin origin;
    f32 depth;
    s32 style;
    u8 occupied;
};

struct ItemPriceSlot : InventorySlot {
    ItemPriceSlot();
    virtual ~ItemPriceSlot();
    virtual void Init(Agc*, s32 index);
    virtual void SetPosition(IconOrigin&);
    virtual void SetDepth(f32);
    virtual void SetVisible(s32);
    virtual void SetItem(const void* item, Agc*);
    virtual void Clear(Agc*);

    s32 id;
    s32 value;
    IconPicture picture;
    IconPicture badge;
    IconCounter price;
};

struct NamedPriceSlot : InventorySlot {
    NamedPriceSlot();
    virtual ~NamedPriceSlot();
    virtual void Init(Agc*, s32 index);
    virtual void SetPosition(IconOrigin&);
    virtual void SetDepth(f32);
    virtual void SetVisible(s32);
    virtual void SetItem(const void* item, Agc*);
    virtual void Clear(Agc*);

    s32 id;
    s32 value;
    IconPicture picture;
    IconLabel name;
    IconCounter price;
    u8 hasName;
};

struct IconModel {
    IconModel(f32 depth);
    ~IconModel();
    void SetRotation(f32 x, f32 y, f32 z);

    u8 data[0x1FA];
    u8 visible;
    u8 state[0x55];
};

struct ModelPriceSlot : InventorySlot {
    ModelPriceSlot();
    virtual ~ModelPriceSlot();
    virtual void Init(Agc*, s32 index);
    virtual void SetPosition(IconOrigin&);
    virtual void SetDepth(f32);
    virtual void SetVisible(s32);
    virtual void SetItem(s32 id, s16 quantity, Agc*);
    virtual void Clear(Agc*);

    s32 id;
    s32 value;
    s32 quantity;
    IconModel model;
    IconLabel name;
    IconCounter price;
};

struct ProductPriceSlot : InventorySlot {
    ProductPriceSlot();
    virtual ~ProductPriceSlot();
    virtual void Init(Agc*, s32 index);
    virtual void SetPosition(IconOrigin&);
    virtual void SetDepth(f32);
    virtual void SetVisible(s32);
    virtual void SetItem(s32 id, Agc*);
    virtual void Clear(Agc*);

    s32 id;
    s32 value;
    IconPicture picture;
    IconLabel name;
    IconCounter price;
};

struct AlternatePriceSlot : InventorySlot {
    AlternatePriceSlot();
    virtual ~AlternatePriceSlot();
    virtual void Init(Agc*, s32 index);
    virtual void SetPosition(IconOrigin&);
    virtual void SetDepth(f32);
    virtual void SetVisible(s32);
    virtual void SetItem(const void* item, Agc*);
    virtual void Clear(Agc*);

    s32 id;
    s32 value;
    IconPicture picture;
    IconLabel name;
    IconCounter price;
};

extern "C" {
void SetMenuLabelText(void*, const void*);
void SetMenuLabelColors(void*, u32, u32);
const u8* GetMessageText(void*, u32, u32);
extern IconOrigin lbl_2_rodata_1284;
extern const f32 orderSlotDepth;
extern void* gMessageBank;
extern const u32 labelWhite;
extern const u32 labelBlack;
}

inline InventorySlot::InventorySlot()
    : caption(0), origin(lbl_2_rodata_1284), depth(900.0f), occupied(0) {
    SetMenuLabelText(&caption, GetMessageText(gMessageBank, 0x41, 0x36));
    SetMenuLabelColors(&caption, labelBlack, labelWhite);
}

inline void InitPrice(IconCounter& price) {
    price.SetColors(labelWhite, labelBlack);
    price.SetWidth(5);
    price.visible = 0;
}

#endif
