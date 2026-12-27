#ifndef WLP1_STORAGE_MENU_H
#define WLP1_STORAGE_MENU_H

#include "game/Rucksack.h"
#include "game/Virtual.h"

struct StoragePoint {
    f32 x, y;
};

struct StorageMenu;

struct StorageIcon : VirtualPrefix<4> {
    virtual void SetPosition(const StoragePoint*);
    virtual void GetPosition(StoragePoint*);
    virtual void SetDepth(f32);
    u8 prefix[0x1E8 - 8];
    s32 item;
    s32 slot;
    u8 tail[0x250 - 0x1F0];
};

struct StorageButton {
    u8 id;
    StorageIcon* icon;
    u8 controls[0x2C - 8];
    void (*onFocus)(StorageMenu*, StorageIcon*, bool);
    u8 type;
    u16 key, value;
};

struct StoragePanel {
    StorageIcon icons[10];
    u8 controls[0x1A40 - 0x1720];
    u8 caption[0x158];
    s32 group;
    s32 alternateGroup;
    u32 page;
};

struct StorageTransfer {
    s32 item;
    s32 direction;
    s32 quantity;
    s32 position;
};

struct StorageSelection {
    enum Source { None, Hand, Bag, Box };

    Source source;
    s32 position;
};

struct StorageBox : VirtualPrefix<4> {
    virtual ~StorageBox();
    virtual u8 CanChange(s32 item, s32 amount) = 0;
    virtual bool HasItem(s32 item) = 0;
    virtual s32 Quantity(s32 item) = 0;
    virtual s32 FindPosition(s32 item) = 0;
    virtual bool Change(s32 item, s32 amount, s32 position) = 0;
    virtual void Read(s32* item, s32* quantity, u32 position) = 0;
    virtual void Swap(u32 a, u32 b) = 0;
};

struct StorageHand {
    u8 prefix[0x144];
    s32 item, tool;
};

struct StorageCaption : VirtualPrefix<4> {
    virtual void SetPosition(const StoragePoint*);
    u8 data[0x255 - 8];
    bool visible;
};

struct StorageText {
    StorageText();
    virtual ~StorageText();
    u32 size;
    u8* text;
};

extern "C" {
s32 ShowClippedLabel(StorageCaption*);
void HideClippedLabel(StorageCaption*);
void SetMenuCaptionName(StorageCaption*, const StorageText*);
void ApplyMenuCaptionName(StorageCaption*);
}

struct StorageMenu : VirtualSlots<0x10, 0x78> {
    virtual s32 BagPages() = 0;
    virtual void Redraw() = 0;
    virtual void UpdatePages() = 0;
    virtual void UpdateHand() = 0;
    virtual void UpdateArrows() = 0;
    virtual void UpdateNumbers() = 0;
    virtual void Highlight() = 0;
    virtual void Select(u32 id) = 0;
    virtual void UpdateCaption() = 0;
    virtual bool OnHand() = 0;
    virtual bool OnBag() = 0;
    virtual bool OnBox() = 0;
    virtual bool CanSelect() = 0;
    virtual bool LocateSelection(bool message) = 0;
    virtual bool CanTransfer(s32 item) = 0;
    virtual bool Locate(s32 item, bool findSpace, bool message) = 0;
    virtual bool ExchangeBag(s32 held, s32 item, s32 position) = 0;
    virtual bool ExchangeBox(s32 held, s32 item, s32 position) = 0;
    virtual void Reverse() = 0;
    virtual bool Accepts(s32 item, s32 group, s32 alternate) = 0;
    virtual bool SameItem(s32* bag, s32* box) = 0;
    virtual bool Transfer(StorageTransfer*) = 0;
    virtual bool ChooseQuantity(s32 bag, s32 box) = 0;

    u8 field14[0x4C - 0x14];
    Method3<0, 0xC, void, u32, s32, s32>* notifier;
    StorageButton buttons[25];
    StorageButton* selected;
    StorageButton* entries;
    u32 count;
    Rucksack* bag;
    StorageBox* box;
    StorageHand* hand;
    void* sound;
    u8 field5E4[0x738 - 0x5E4];
    StorageCaption caption;
    u8 field990[0xC64 - 0x990];
    StorageIcon held;
    u8 fieldEB4[0x1104 - 0xEB4];
    StoragePanel bagPanel;
    StoragePanel boxPanel;
    u8 amount[0x4D80 - 0x484C];
    bool choosing;
    u8 field4D81[0x4DC0 - 0x4D81];
    StorageTransfer transfer;
    StorageSelection selection;

    u32 BagPosition() const {
        return selected->id + bagPanel.page * 10;
    }

    u32 BoxPosition() const {
        return (selected->id - 10) + boxPanel.page * 10;
    }

    StorageButton* Find(u32 id) {
        for (u32 i = 0; i < count; ++i) {
            if (entries[i].id == id) {
                return &entries[i];
            }
        }
        return NULL;
    }

    void ShowCaption() {
        caption.visible = true;
        ShowClippedLabel(&caption);
    }

    void ShowCaption(const StorageText& text) {
        SetMenuCaptionName(&caption, &text);
        ApplyMenuCaptionName(&caption);
        ShowCaption();
    }

    void HideCaption() {
        caption.visible = false;
        HideClippedLabel(&caption);
    }
};

enum StorageNotice { WrongGroup = 0x01000000, StackFull = 0x01000001, NoSpace = 0x01000002 };

extern "C" {
void UpdateStoragePages(StorageMenu* self);
void UpdateStorageHandIcon(StorageMenu* self);
void UpdateStoragePageNumbers(StorageMenu* self);
void HighlightStorageSelection(StorageMenu* self);
void SelectStorageButton(StorageMenu* self, u32 id);
bool LocateStorageSelection(StorageMenu* self, bool message);
bool IsStorageGroupCompatible(StorageMenu*, s32 item, s32 group, s32 alternate);
bool CompareStorageItems(StorageMenu* self, s32* bag, s32* box);
bool LocateStorageDestination(StorageMenu* self, s32 item, bool findSpace, bool message);
bool ExchangeStorageHandWithBag(StorageMenu* self, s32 held, s32 item, s32 position);
bool ExchangeStorageHandWithBox(StorageMenu* self, s32 held, s32 item, s32 position);
void ReverseStorageSelection(StorageMenu* self);
bool ChooseStorageQuantity(StorageMenu* self, s32 bagItem, s32 boxItem);
bool BeginStorageSelection(StorageMenu* self);
bool CompleteStorageSelection(StorageMenu* self);
void UpdateStorageCaption(StorageMenu* self);
void PositionStorageIcons(StorageMenu*, StoragePanel* panel, StoragePoint* start, StoragePoint* end);
}

#endif
