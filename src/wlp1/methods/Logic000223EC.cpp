#include "wlp1/OrderScreen.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

s32 FarmToolId(u16 index);
s32 AnimalSupplyId(u16 index);

namespace OrderChoices {
#ifdef AWL_HOST
static inline void QueueOrderPrompt(OrderMenu* menu, s32 id, s32 first, s32 second) {
    menu->Queue(id, first, second);
}

static inline void ClearOrderPrompt(OrderMenu* menu) {
    menu->Close();
}
#else
#define QueueOrderPrompt(menu, id, first, second) menu->prompt->Show(id, first, second)
#define ClearOrderPrompt(menu) menu->prompt->Clear()
#endif

extern "C" {
void PreparePaidBreedingOrder(OrderMenu*, OrderSelection*);
void PreparePairedBreedingOrder(OrderMenu*, OrderSelection*);
void PrepareFarmToolOrder(OrderMenu*, OrderSelection*);
void PrepareAnimalSupplyOrder(OrderMenu*, OrderSelection*);
void PrepareAnimalSaleOrder(OrderMenu*, OrderSelection*);
#ifdef AWL_HOST
s32 CheckAnimalSupplyOrder(s32, s32, const Money*, s32);
s32 CheckAnimalPurchaseOrder(const OrderList*, const Money*, u8);
s32 CheckCowBreedingOrder(const OrderList*, const Money*, u8);
s32 CheckBreedingPartner(const OrderList*, u8);
s32 CheckFarmToolOrder(s32, const Money*, u8);
s32 CheckFacilityPurchaseOrder(s32, const Money*, s32*, u8);
s32 CheckAnimalSaleOrder(const OrderList*);
#else
s32 CheckAnimalSupplyOrder(s32, s32, OrderBalance*, s32);
OrderSelection& CopyOrderSelection(OrderSelection*, const OrderSelection*);
s32 CheckAnimalPurchaseOrder(OrderList*, OrderBalance*, u8);
s32 CheckCowBreedingOrder(OrderList*, OrderBalance*, u8);
s32 CheckBreedingPartner(const OrderList*, u8);
s32 CheckFarmToolOrder(s32, const OrderBalance*, u8);
s32 CheckFacilityPurchaseOrder(s32, OrderBalance*, s32*, u8);
s32 CheckAnimalSaleOrder(OrderList*, u8);
#endif

void ValidatePendingOrderAndPrompt(OrderMenu* self) {
    s32 item;
    OrderStep* step = &self->steps[self->confirmed];
#ifdef AWL_HOST
    self->pending = self->active;
#else
    CopyOrderSelection(&self->pending, &self->active);
#endif
    ClearOrderPrompt(self);
    switch (step->kind) {
    case CattlePurchase:
    case SheepPurchase:
    case ChickenPurchase:
        PrepareAnimalPurchaseOrder(self, &self->pending);
        switch (CheckAnimalPurchaseOrder(&self->pending, &self->balance, 0)) {
        case 1:
            QueueOrderPrompt(self, 0x2D, 0, 0);
            return;
        case 2:
            QueueOrderPrompt(self, 0x2E, 0, 0);
            return;
        case 3:
            QueueOrderPrompt(self, 0x2F, 0, 0);
            return;
        case 4:
            QueueOrderPrompt(self, 0x30, 0, 0);
            return;
        case 5:
            QueueOrderPrompt(self, 0x31, 0, 0);
            return;
        case 6:
            QueueOrderPrompt(self, 0x2F, 0, 0);
            return;
        case 0:
        default:
            QueueOrderPrompt(self, 11, self->pending.data.purchase, 0);
            return;
        }
    case PaidBreeding:
        PreparePaidBreedingOrder(self, &self->pending);
        switch (CheckCowBreedingOrder(&self->pending, &self->balance, 0)) {
        case 1:
            QueueOrderPrompt(self, 0x25, self->pending.data.service.slot, 0);
            return;
        case 2:
            QueueOrderPrompt(self, 0x26, self->pending.data.service.slot, 0);
            return;
        case 3:
            QueueOrderPrompt(self, 0x27, self->pending.data.service.slot, 0);
            return;
        case 4:
            QueueOrderPrompt(self, 0x28, self->pending.data.service.slot, 0);
            return;
        case 5:
            QueueOrderPrompt(self, 0x29, self->pending.data.service.slot, 0);
            return;
        case 6:
            QueueOrderPrompt(self, 0x2A, self->pending.data.service.slot, 0);
            return;
        case 7:
            QueueOrderPrompt(self, 0x2B, self->pending.data.service.slot, 0);
            return;
        case 8:
            QueueOrderPrompt(self, 0x2C, self->pending.data.service.slot, 0);
            return;
        case 9:
            QueueOrderPrompt(self, 0xB2, self->pending.data.service.slot, 0);
            return;
        case 10:
            QueueOrderPrompt(self, 0xF4, self->pending.data.service.slot, 0);
            return;
        case 11:
            QueueOrderPrompt(self, 0xF6, self->pending.data.service.slot, 0);
            return;
        case 0:
        default:
            QueueOrderPrompt(self, 10, self->pending.data.service.slot, self->pending.data.service.partner);
            return;
        }
    case ChoosePartner: {
        PreparePairedBreedingOrder(self, &self->pending);
        s32 animal = self->pending.data.service.slot;
        s32 result = CheckCowBreedingOrder(&self->pending, &self->balance, 1);
        if (result == 0) {
            animal = self->pending.data.service.partner;
            result = CheckBreedingPartner(&self->pending, 0);
        }
        switch (result) {
        case 1:
            QueueOrderPrompt(self, 0x25, animal, 0);
            return;
        case 2:
            QueueOrderPrompt(self, 0x26, animal, 0);
            return;
        case 3:
            QueueOrderPrompt(self, 0x27, animal, 0);
            return;
        case 4:
            QueueOrderPrompt(self, 0x28, animal, 0);
            return;
        case 5:
            QueueOrderPrompt(self, 0x29, animal, 0);
            return;
        case 6:
            QueueOrderPrompt(self, 0x2A, animal, 0);
            return;
        case 7:
            QueueOrderPrompt(self, 0x2B, animal, 0);
            return;
        case 8:
            QueueOrderPrompt(self, 0x2C, animal, 0);
            return;
        case 9:
            QueueOrderPrompt(self, 0xB2, animal, 0);
            return;
        case 10:
            QueueOrderPrompt(self, 0xF4, animal, 0);
            return;
        case 11:
            QueueOrderPrompt(self, 0xF6, animal, 0);
            return;
        case 0:
        default:
            QueueOrderPrompt(self, 18, self->pending.data.service.slot, self->pending.data.service.partner);
            return;
        }
    }
    case FarmTools: {
        PrepareFarmToolOrder(self, &self->pending);
        u8 slot = self->steps[self->confirmed].selection;
        // PrepareFarmToolOrder sets this bit for the selected tool on both paths.
        if (self->pending.data.tools & (1 << self->tools[slot])) {
            item = FarmToolId(self->tools[slot]);
            switch (CheckFarmToolOrder(self->tools[slot], &self->balance, 0)) {
            case 2:
                QueueOrderPrompt(self, 0x33, item, 0);
                return;
            case 3:
                QueueOrderPrompt(self, 0x34, item, 0);
                return;
            case 4:
                QueueOrderPrompt(self, 0x35, item, 0);
                return;
            }
        }
        QueueOrderPrompt(self, 13, item, 0);
        return;
    }
    case ChooseQuantity: {
        PrepareAnimalSupplyOrder(self, &self->pending);
        item = self->item;
        switch (CheckAnimalSupplyOrder(self->steps[self->previous - 1].selection, self->amount,
                                       &self->balance, 0)) {
        case 2:
            QueueOrderPrompt(self, 0x37, item, 0);
            return;
        case 3:
            QueueOrderPrompt(self, 0x38, item, 0);
            return;
        case 4:
            QueueOrderPrompt(self, 0x39, item, 0);
            return;
        case 5:
            QueueOrderPrompt(self, 0x3A, item, 0);
            return;
        case 6:
            QueueOrderPrompt(self, 0x3B, item, 0);
            return;
        default:
            QueueOrderPrompt(self, 13, item, 0);
            return;
        }
    }
    case Facilities: {
        PrepareFacilityOrder(self, &self->pending);
        u8 slot = self->steps[self->confirmed].selection;
        if (self->pending.data.flags & (1 << self->tools[slot])) {
            s32 argument;
            switch (CheckFacilityPurchaseOrder(self->tools[slot], &self->balance, &argument, 0)) {
            case 1:
                QueueOrderPrompt(self, 0x42, argument, 0);
                return;
            case 2:
                QueueOrderPrompt(self, 0x43, argument, 0);
                return;
            case 3:
                QueueOrderPrompt(self, 0x44, argument, 0);
                return;
            case 4:
                return;
            }
        }
        QueueOrderPrompt(self, 17, self->tools[slot], 0);
        return;
    }
    case CattleSale:
    case ChickenSale:
    case SheepSale:
    case DuckSale:
        PrepareAnimalSaleOrder(self, &self->pending);
#ifdef AWL_HOST
        switch (CheckAnimalSaleOrder(&self->pending)) {
#else
        switch (CheckAnimalSaleOrder(&self->pending, 0)) {
#endif
        case 1:
            QueueOrderPrompt(self, 0x3E, self->pending.data.sale.slot, 0);
            return;
        case 2:
            QueueOrderPrompt(self, 0x3E, self->pending.data.sale.slot, 0);
            return;
        case 3:
            QueueOrderPrompt(self, 0x3F, self->pending.data.sale.slot, 0);
            return;
        case 5:
            QueueOrderPrompt(self, 0x41, self->pending.data.sale.slot, 0);
            return;
        case 7:
            QueueOrderPrompt(self, 0xB4, self->pending.data.sale.slot, 0);
            return;
        case 6:
            QueueOrderPrompt(self, 0x40, self->pending.data.sale.slot, 0);
            return;
        case 4:
            QueueOrderPrompt(self, 0x3F, self->pending.data.sale.slot, 0);
            return;
        case 8:
            QueueOrderPrompt(self, 0xF8, self->pending.data.sale.slot, 0);
            return;
        case 0:
        default:
            QueueOrderPrompt(self, 15, self->pending.data.sale.slot, 0);
            return;
        }
    }
}

void RefreshSupplyOrderQuote(OrderMenu*);
#ifndef AWL_HOST
s32 HandleListMenuInput(OrderChoiceList*, u32, u32);
s32 HandleNumberPickerInput(OrderQuantity*, u32, u32);
#endif

enum { Inactive = 0, SelectionChanged = 2, AcceptChoice = 3, CancelChoice = 4 };

bool HandleOrderChoiceInput(OrderMenu* self, u32 repeat, u32 pressed) {
    if (self->steps[self->depth].kind == Closed) {
        return false;
    }
#ifdef AWL_HOST
    if (self->depth == 0 || !self->choices.active) {
#else
    if (self->depth == 0 || !self->choices.open) {
#endif
        return true;
    }
    switch (HandleListMenuInput(&self->choices, repeat, pressed)) {
    case AcceptChoice:
        AdvanceOrderMenuStep(self);
        break;
    case CancelChoice:
        PopOrderMenuStep(self);
        break;
    case Inactive:
        return true;
    }
    return false;
}

bool HandleOrderQuantityInput(OrderMenu* self, u32 repeat, u32 pressed) {
#ifdef AWL_HOST
    switch (self->quantity.Update(repeat, pressed)) {
#else
    switch (HandleNumberPickerInput(&self->quantity, repeat, pressed)) {
#endif
    case AcceptChoice:
        AcceptSupplyOrderQuantity(self);
        break;
    case CancelChoice:
        CancelSupplyOrderQuantity(self);
        break;
    case SelectionChanged:
        RefreshSupplyOrderQuote(self);
        break;
    case Inactive:
        return true;
    }
    return false;
}
}
} // namespace OrderChoices

#ifdef AWL_HOST
namespace OrderChoices {
extern "C" {
void SetAnimalBreedingOrder(OrderList*, const char*, s32, s8, s8);
void ClearAnimalPurchaseOrder(OrderList*);
bool IsLivestockOrderKind(s32);
void RemoveAnimalFromBarn(FeedBarn*, s32);
s32 ResolveSavedNameIndex(s32);
void AddFarmToolOrder(OrderList*, s32);
void AddAnimalSupplyOrder(OrderList*, s32, s32);
void RemoveFarmToolOrder(OrderList*, s32);
void RemoveAnimalSupplyOrder(OrderList*, s32);
void SetLivestockSaleOrder(OrderList*, const char*, s32, s8);
void SetPoultrySaleOrder(OrderList*, const u8*, s32, s8);
s32 GetOrderSelectionItem(const OrderSelection*, u16);

static void PrepareBreedingOrder(OrderMenu* self, OrderSelection* order, s8 animal, s8 partner) {
    const AnimalRecord* record = FindAnimalRecord(&gSaveGame->animals, animal);
    const u8* name = GetSavedName(&gSaveGame->names, ResolveSavedNameIndex(animal));
    SetAnimalBreedingOrder(order, reinterpret_cast<const char*>(name), record->kind, animal, partner);
    if (IsLivestockOrderKind(self->active.data.purchase)) RemoveAnimalFromBarn(&gSaveGame->barn, 0x42);
    ClearAnimalPurchaseOrder(order);
}

void PreparePaidBreedingOrder(OrderMenu* self, OrderSelection* order) {
    const OrderStep& step = self->steps[self->confirmed];
    PrepareBreedingOrder(self, order, step.options[step.selection], -1);
}

void PreparePairedBreedingOrder(OrderMenu* self, OrderSelection* order) {
    const OrderStep& cow = self->steps[self->previous - 1];
    const OrderStep& partner = self->steps[self->previous];
    PrepareBreedingOrder(self, order, cow.options[cow.selection], partner.options[partner.selection]);
}

static void RemovePreviousItem(OrderMenu* self, OrderSelection* order) {
    s32 previous = order->slots[self->selected->id - 1].item;
    RemoveFarmToolOrder(order, previous);
    RemoveAnimalSupplyOrder(order, previous);
}

void PrepareFarmToolOrder(OrderMenu* self, OrderSelection* order) {
    s32 tool = FarmToolId(self->tools[self->steps[self->confirmed].selection]);
    RemovePreviousItem(self, order);
    RemoveFarmToolOrder(order, tool);
    AddFarmToolOrder(order, tool);
}

void PrepareAnimalSupplyOrder(OrderMenu* self, OrderSelection* order) {
    RemovePreviousItem(self, order);
    RemoveAnimalSupplyOrder(order, self->item);
    AddAnimalSupplyOrder(order, self->item, self->amount);
}

void PrepareAnimalSaleOrder(OrderMenu* self, OrderSelection* order) {
    const OrderStep& step = self->steps[self->confirmed];
    s8 animal = step.options[step.selection];
    const AnimalRecord* record = FindAnimalRecord(&gSaveGame->animals, animal);
    const u8* name = GetSavedName(&gSaveGame->names, ResolveSavedNameIndex(animal));
    if (step.kind == CattleSale || step.kind == SheepSale) {
        SetLivestockSaleOrder(order, reinterpret_cast<const char*>(name), record->kind, animal);
    } else {
        SetPoultrySaleOrder(order, name, record->variant, animal);
    }
}

void ResetOrderMenuChoices(OrderMenu* self) {
    self->depth = 0;
    CloseListMenu(&self->choices);
    self->Close();
    SelectOrderMenuButton(self, self->selected->id);
}
#else
#include "game/Barn.h"
#include "game/Field.h"

namespace OrderChoices {
extern "C" {
void SetAnimalBreedingOrder(OrderList&, const u8*, s32, s32, s32);
void ClearAnimalPurchaseOrder(OrderList&);
const OrderAnimal* FindAnimalRecord(void*, s32);
bool IsLivestockOrderKind(s32);

static inline void FinishAnimalOrder(OrderMenu* self, OrderSelection* order) {
    u8 kind = self->active.data.purchase;
    if (kind != OrderList::NoKind && IsLivestockOrderKind(kind)) {
        Field<Barn>(gSaveGame, 0x123D0).Remove(0x42);
    }
    ClearAnimalPurchaseOrder(*order);
}

void PreparePaidBreedingOrder(OrderMenu* self, OrderSelection* order) {
    OrderStep* step = &self->steps[self->confirmed];
    u8* names = gSaveGame + 0x11D00;
    s32 animal = step->options[step->selection];
    const OrderAnimal* record = FindAnimalRecord(gSaveGame + 0x27E60, animal);
    SetAnimalBreedingOrder(*order, GetSavedName(names, ResolveSavedNameIndex(animal)), record->kind, animal, -1);
    FinishAnimalOrder(self, order);
}

void PreparePairedBreedingOrder(OrderMenu* self, OrderSelection* order) {
    s32 previous = self->previous;
    u8* names = gSaveGame + 0x11D00;
    OrderStep* partner = &self->steps[previous];
    OrderStep* step = &self->steps[previous - 1];
    s32 animal = step->options[step->selection];
    const OrderAnimal* record = FindAnimalRecord(gSaveGame + 0x27E60, animal);
    SetAnimalBreedingOrder(*order, GetSavedName(names, ResolveSavedNameIndex(animal)), record->kind, animal,
                           partner->options[partner->selection]);
    FinishAnimalOrder(self, order);
}

void AddFarmToolOrder(OrderList&, s32);
void AddAnimalSupplyOrder(OrderList&, s32, s16);
void RemoveFarmToolOrder(OrderList&, s32);
void RemoveAnimalSupplyOrder(OrderList&, s32);
bool IsAnimalSupplyOrdered(const OrderList&, s32);
bool IsFarmToolOrdered(const OrderList&, s32);
s32 GetOrderSelectionItem(const OrderSelection*, u16);

void PrepareFarmToolOrder(OrderMenu* self, OrderSelection* order) {
    s32 slot = self->selected->id - 1;
    OrderStep* step = &self->steps[self->confirmed];
    s32 tool = FarmToolId(self->tools[step->selection]);
    s32 previous = GetOrderSelectionItem(order, slot);
    if (!IsFarmToolOrdered(*order, tool)) {
        RemoveFarmToolOrder(*order, previous);
        RemoveAnimalSupplyOrder(*order, previous);
        AddFarmToolOrder(*order, tool);
    } else {
        RemoveFarmToolOrder(*order, previous);
        RemoveAnimalSupplyOrder(*order, previous);
        RemoveFarmToolOrder(*order, tool);
        AddFarmToolOrder(*order, tool);
    }
}

void PrepareAnimalSupplyOrder(OrderMenu* self, OrderSelection* order) {
    s32 item = self->item;
    s32 previous = GetOrderSelectionItem(order, self->selected->id - 1);
    s32 amount = self->amount;
    if (!IsAnimalSupplyOrdered(*order, item)) {
        RemoveFarmToolOrder(*order, previous);
        RemoveAnimalSupplyOrder(*order, previous);
        AddAnimalSupplyOrder(*order, item, amount);
    } else {
        RemoveFarmToolOrder(*order, previous);
        RemoveAnimalSupplyOrder(*order, previous);
        RemoveAnimalSupplyOrder(*order, item);
        AddAnimalSupplyOrder(*order, item, amount);
    }
}

void SetLivestockSaleOrder(OrderList&, const u8*, s32, s8);
void SetPoultrySaleOrder(OrderList&, const u8*, s32, s8);

void PrepareAnimalSaleOrder(OrderMenu* self, OrderSelection* order) {
    OrderStep* step = &self->steps[self->confirmed];
    u8* names = gSaveGame + 0x11D00;
    u8* records = gSaveGame + 0x27E60;
    switch (step->kind) {
    case CattleSale:
    case SheepSale: {
        s32 animal = step->options[step->selection];
        const OrderAnimal* record = FindAnimalRecord(records, animal);
        SetLivestockSaleOrder(*order, GetSavedName(names, ResolveSavedNameIndex(animal)), record->kind, animal);
        break;
    }
    case ChickenSale:
    case DuckSale: {
        s32 animal = step->options[step->selection];
        const OrderAnimal* record = FindAnimalRecord(records, animal);
        SetPoultrySaleOrder(*order, GetSavedName(names, ResolveSavedNameIndex(animal)), record->variant, animal);
        break;
    }
    }
}
}

struct OrderLabel {
    u32 data[3];
};

extern "C" {
void ConstructTemporaryTextBuffer(OrderLabel*);
void ConstructTemporaryTextBufferFromMessage(OrderLabel*, const u8*);
void DestroyTemporaryTextBuffer(OrderLabel*, s16);
void SetMenuCaptionName(OrderCursor*, OrderLabel*);

void ResetOrderMenuChoices(OrderMenu* self) {
    self->depth = 0;
    CloseListMenu(&self->choices);
    ClearOrderPrompt(self);
    OrderButton* previous = self->selected;
    if (previous->id < 8) {
        self->selected = &self->buttons[previous->id];
        OrderPoint position;
        self->selected->icon->GetPosition(position);
        self->cursor.SetPosition(position);
    }
    if (self->selected != previous) {
        if (previous != NULL) {
            previous->focus(self, previous->icon, false);
        }
        if (self->selected != NULL) {
            self->selected->focus(self, self->selected->icon, true);
        }
    }
    void* messages = gMessageBank;
    OrderLabel label;
    OrderLabel name;
    ConstructTemporaryTextBuffer(&name);
    switch (self->selected->type) {
    case 1:
        if (self->selected->label != 0) {
            ConstructTemporaryTextBufferFromMessage(&label, GetMessageText(messages, 0x41, self->selected->label));
            SetMenuCaptionName(&self->cursor, &label);
            ApplyMenuCaptionName(&self->cursor);
            self->cursor.visible = true;
            ShowClippedLabel(&self->cursor);
            DestroyTemporaryTextBuffer(&label, -1);
        } else {
            self->cursor.visible = false;
            HideClippedLabel(&self->cursor);
        }
        break;
    case 0:
    default:
        self->cursor.visible = false;
        HideClippedLabel(&self->cursor);
        break;
    }
    DestroyTemporaryTextBuffer(&name, -1);
}
#endif

void ShowEmptyOrderChoiceList(OrderMenu*);
bool HasFemaleCattle();
bool HasCattleBreedingPair();
s32 CheckFacilityOrderAvailability(s32*);
bool HasAnimalsForSale();

static inline s8& Partner(OrderList& order) {
    return order.data.service.partner;
}

static inline bool SupplyMessage(OrderMenu* self, OrderStep* step, s32 message) {
    ClearOrderPrompt(self);
    QueueOrderPrompt(self, message, self->item, 0);
    return step->Stop();
}

bool DispatchOrderMenuStep(OrderMenu* self, OrderStep* step) {
    switch (step->kind) {
    case BreedingMethod:
        if (!HasFemaleCattle()) {
            ClearOrderPrompt(self);
            QueueOrderPrompt(self, 0x24, 0, 0);
            return step->Stop();
        }
        ShowBreedingMethodChoices(self, step);
        break;
    case PairedBreeding:
        if (!HasCattleBreedingPair()) {
            ClearOrderPrompt(self);
            QueueOrderPrompt(self, 0x46, 0, 0);
            return step->Stop();
        }
        ShowCowsForPairedBreeding(self, step);
        break;
    case Facilities: {
        ShowFacilityOrderList(self, step);
        s32 argument;
        s32 error = CheckFacilityOrderAvailability(&argument);
        if (error != 0) {
            ClearOrderPrompt(self);
            switch (error) {
            case 1:
                QueueOrderPrompt(self, 0x42, 0, 0);
                break;
            case 2:
                QueueOrderPrompt(self, 0x43, argument, 0);
                break;
            }
            return self->CloseChoices(step);
        }
        break;
    }
    case SaleCategories:
        ShowAnimalSaleCategories(self, step);
        if (!HasAnimalsForSale()) {
            ClearOrderPrompt(self);
            QueueOrderPrompt(self, 0x3D, 0, 0);
            return self->CloseChoices(step);
        }
        break;
    case ReviewPurchase:
        ShowEmptyOrderChoiceList(self);
        ClearOrderPrompt(self);
        QueueOrderPrompt(self, 7, self->active.data.purchase, 0);
        return self->CloseChoices(step);
    case ReviewBreeding: {
        ShowEmptyOrderChoiceList(self);
        ClearOrderPrompt(self);
        if (Partner(self->active) != -1) {
            QueueOrderPrompt(self, 9, self->active.data.service.slot, self->active.data.service.partner);
        } else {
            QueueOrderPrompt(self, 8, self->active.data.service.slot, 0);
        }
        return self->CloseChoices(step);
    }
    case ReviewItem:
        ShowEmptyOrderChoiceList(self);
        ClearOrderPrompt(self);
        QueueOrderPrompt(self, 12, GetOrderSelectionItem(&self->active, self->selected->id - 1), 0);
        return self->CloseChoices(step);
    case FarmTools:
        if (CountUnownedOrderTools() > 0) {
            ShowFarmToolOrderList(self, step);
        } else {
            ClearOrderPrompt(self);
            QueueOrderPrompt(self, 0x51, 0, 0);
            return self->CloseChoices(step);
        }
        break;
    case ReviewFacility:
        ShowEmptyOrderChoiceList(self);
        ClearOrderPrompt(self);
        for (s32 i = 0; i < 4; ++i) {
            if (self->active.data.flags & (1 << i)) {
                QueueOrderPrompt(self, 0x10, i, 0);
                break;
            }
        }
        return self->CloseChoices(step);
    case ReviewSale:
        ShowEmptyOrderChoiceList(self);
        ClearOrderPrompt(self);
        QueueOrderPrompt(self, 0xE, self->active.data.sale.slot, 0);
        return self->CloseChoices(step);
    case ChooseQuantity: {
        s32 supply = self->steps[self->depth - 1].selection;
        self->item = AnimalSupplyId(supply);
        switch (CheckAnimalSupplyOrder(supply, 1, &self->balance, 0)) {
        case 2:
            return SupplyMessage(self, step, 0x37);
        case 3:
            return SupplyMessage(self, step, 0x38);
        case 4:
            return SupplyMessage(self, step, 0x39);
        case 5:
            return SupplyMessage(self, step, 0x3A);
        case 6:
            return SupplyMessage(self, step, 0x3B);
        }
        OpenSupplyOrderQuantityPicker(self, step);
        break;
    }
    case AnimalCategories:
        ShowAnimalOrderCategories(self, step);
        break;
    case CattlePurchase:
        ShowCattlePurchaseOptions(self, step);
        break;
    case SheepPurchase:
        ShowSheepPurchaseOption(self, step);
        break;
    case ChickenPurchase:
        ShowChickenPurchaseOptions(self, step);
        break;
    case PaidBreeding:
        ShowCowsWithBreedingFees(self, step);
        break;
    case ChoosePartner:
        ShowBreedingPartnerBulls(self, step);
        break;
    case ItemCategories:
        ShowOrderItemCategories(self, step);
        break;
    case AnimalSupplies:
        ShowAnimalSupplyOrderList(self, step);
        break;
    case CattleSale:
        ShowCattleSaleList(self, step);
        break;
    case SheepSale:
        ShowSheepSaleList(self, step);
        break;
    case ChickenSale:
        ShowChickenSaleList(self, step);
        break;
    case DuckSale:
        ShowDuckSaleList(self, step);
        break;
    case ConfirmOrder:
        ValidatePendingOrderAndPrompt(self);
        return step->Stop();
    }
    return false;
}
}
} // namespace OrderChoices
