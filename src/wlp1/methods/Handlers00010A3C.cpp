#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/ScreenFade.h"
#include "game/SoundPlayback.h"
#include "wlp1/NameEntry.h"
#include "wlp1/StorageWindow.h"

extern "C" void SetStorageIconFocus(StorageWindow*, ConsoleElement* icon, bool selected) {
    if (icon) icon->SetState(selected ? 2 : 3);
}

void StorageWindow::PreviousPage() {
    StoragePanel& panel = OnBag() ? bagPanel : boxPanel;
    if (panel.page > 0) {
        --panel.page;
        RefreshPanels();
    }
}

void StorageWindow::NextPage() {
    const bool onBag = OnBag();
    StoragePanel& panel = onBag ? bagPanel : boxPanel;
    const u32 pages = onBag ? BagPages() : PageCount();
    if (panel.page + 1 < pages) {
        ++panel.page;
        RefreshPanels();
    }
}

void StorageWindow::CancelSelection() {
    if (selection.source == StorageSelection::None) {
        PlaySoundEffect(sound, 2, NULL);
        CloseMenu();
    } else {
        selection.source = StorageSelection::None;
        Highlight();
        PlaySoundEffect(sound, 2, NULL);
    }
}

void StorageWindow::Confirm() {
    if (selected->id == 20 && hand->item == 0 && hand->carried != 0) return;
    if (selection.source != StorageSelection::None) {
        CompleteSelection();
    } else {
        BeginSelection();
    }
}

template <class Page> static void SelectStorageTab(Page* self) {
    if (self->selection.source != StorageSelection::None) return;
    self->tabs.Set(self->selected->id - 21);
    self->SetGroup(self->tabs.index);
    self->RefreshPanels();
    PlaySoundEffect(self->sound, 5, NULL);
}

void ShelfPage::Switch(s32) { SelectStorageTab(this); }
void CropPage::Switch(s32) { SelectStorageTab(this); }

u32 DairyPage::Capacity() { return gSaveGame->productStorage.box->Capacity(); }
u32 DairyPage::PageCount() { return (Capacity() + 9) / 10; }

u32 CropPage::Capacity() { return gSaveGame->cropStorage.box->Capacity(); }
u32 CropPage::PageCount() { return (Capacity() + 9) / 10; }

extern "C" {
void PopMenuSoundGroups();
bool IsScreenFading(const ScreenFade*);
extern ScreenFade* gScreenEffectsAlias;
#else
#include "game/ConsoleElement.h"
#include "game/Field.h"
#include "game/ObjectBoxStorage.h"
#include "game/RucksackPages.h"
#include "game/ScreenFade.h"
#include "wlp1/NameEntry.h"
#include "wlp1/StorageMenu.h"

struct StorageWindow : StorageMenu {
    virtual void ConfirmQuantity() = 0;
    virtual bool BeginSelection() = 0;
    virtual bool CompleteSelection() = 0;
    virtual void FadeIn() = 0;
    virtual s32 WaitFadeIn() = 0;
    virtual void BeginInput() = 0;
    virtual s32 UpdateInput() = 0;
    virtual void Close() = 0;
};

struct ShelfPage : virtual StorageWindow {
    virtual ~ShelfPage();
    RucksackPages::Tab buttons[2];
    RucksackPages::TabGroup tabs;
};

struct CropPage : virtual StorageWindow {
    virtual ~CropPage();
    RucksackPages::Sprite first, second;
    RucksackPages::Tab buttons[2];
    RucksackPages::TabGroup tabs;
};

extern "C" {
void PopMenuSoundGroups();
void SelectMenuTab(RucksackPages::TabGroup*, s32);
s32 PlaySoundEffect(void*, s32, s32);
bool IsScreenFading(const ScreenFade*);
extern ScreenFade* gScreenEffectsAlias;
extern void* gSaveGame;

void SetStorageIconFocus(StorageMenu*, StorageIcon* icon, bool selected) {
    if (icon) {
        if (selected) {
            Field<ConsoleElement>(icon, 0).SetState(2);
        } else {
            Field<ConsoleElement>(icon, 0).SetState(3);
        }
    }
}

void ShowPreviousStoragePage(StorageMenu* self) {
    StoragePanel* panel = self->OnBag() ? &self->bagPanel : &self->boxPanel;
    if (static_cast<s32>(panel->page) > 0) {
        --panel->page;
        self->Redraw();
    }
}

void ShowNextStoragePage(StorageMenu* self) {
    StoragePanel* panel;
    u32 pages;
    if (self->OnBag()) {
        panel = &self->bagPanel;
        pages = self->BagPages();
    } else {
        panel = &self->boxPanel;
        pages = Field<Method0<0x10, 0x140, u32> >(self, 0).Invoke();
    }
    if (panel->page < pages - 1) {
        ++panel->page;
        self->Redraw();
    }
}

void CancelStorageSelection(StorageWindow* self) {
    StorageSelection::Source source = self->selection.source;
    if (source == StorageSelection::None) {
        PlaySoundEffect(self->sound, 2, 0);
        self->Close();
    } else if (source == StorageSelection::Hand || source == StorageSelection::Bag ||
               source == StorageSelection::Box) {
        self->selection.source = StorageSelection::None;
        self->Highlight();
        PlaySoundEffect(self->sound, 2, 0);
    }
}

void ConfirmStorageSelection(StorageWindow* self) {
    if (self->selected->id == 20 && self->hand->item == 0 && self->hand->tool != 0) {
        return;
    }
    if (self->selection.source != StorageSelection::None) {
        self->CompleteSelection();
    } else {
        self->BeginSelection();
    }
}

void SelectShelfPageTab(ShelfPage* self) {
    if (self->selection.source == StorageSelection::None) {
        SelectMenuTab(&self->tabs, self->selected->id - 21);
        if (self->tabs.index == 0) {
            self->bagPanel.group = 2;
            self->bagPanel.alternateGroup = 6;
        } else {
            self->bagPanel.group = 6;
            self->bagPanel.alternateGroup = 2;
        }
        self->bagPanel.page = 0;
        self->Redraw();
        PlaySoundEffect(self->sound, 5, 0);
    }
}

u32 GetDairyShipmentCapacity() {
    return Field<ObjectBoxStorage*>(gSaveGame, 0x111A4)->Capacity();
}

u32 GetDairyShipmentPageCount() {
    return (Field<ObjectBoxStorage*>(gSaveGame, 0x111A4)->Capacity() + 9) / 10;
}

u32 GetCropShipmentCapacity() {
    return Field<ObjectBoxStorage*>(gSaveGame, 0x111C4)->Capacity();
}

u32 GetCropShipmentPageCount() {
    return (Field<ObjectBoxStorage*>(gSaveGame, 0x111C4)->Capacity() + 9) / 10;
}

void SelectCropPageTab(CropPage* self) {
    if (self->selection.source == StorageSelection::None) {
        SelectMenuTab(&self->tabs, self->selected->id - 21);
        if (self->tabs.index == 0) {
            self->bagPanel.group = 3;
        } else {
            self->bagPanel.group = 2;
        }
        self->bagPanel.page = 0;
        self->Redraw();
        PlaySoundEffect(self->sound, 5, 0);
    }
}

#endif

s32 PollNameEntryFadeIn(NameEntry* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        self->state = NameEntry::BeginInput;
        return 1;
    }
    return 0;
}

s32 PollNameEntryFadeOut(NameEntry* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        self->finished = true;
        self->state = NameEntry::Finished;
        PopMenuSoundGroups();
        return 1;
    }
    return 0;
}
}
