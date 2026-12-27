#include "wlp1/OrderScreen.h"

s32 FarmToolId(u16 index);
s32 AnimalSupplyId(u16 index);

namespace OrderChoices {
extern "C" {
void PreparePaidBreedingOrder(OrderMenu*, OrderSelection*);
void PreparePairedBreedingOrder(OrderMenu*, OrderSelection*);
void PrepareFarmToolOrder(OrderMenu*, OrderSelection*);
void PrepareAnimalSupplyOrder(OrderMenu*, OrderSelection*);
void PrepareAnimalSaleOrder(OrderMenu*, OrderSelection*);
s32 CheckAnimalSupplyOrder(s32, s32, OrderBalance*, s32);
OrderSelection& CopyOrderSelection(OrderSelection*, const OrderSelection*);
s32 CheckAnimalPurchaseOrder(OrderList*, OrderBalance*, u8);
s32 CheckCowBreedingOrder(OrderList*, OrderBalance*, u8);
s32 CheckBreedingPartner(const OrderList*, u8);
s32 CheckFarmToolOrder(s32, const OrderBalance*, u8);
s32 CheckFacilityPurchaseOrder(s32, OrderBalance*, s32*, u8);
s32 CheckAnimalSaleOrder(OrderList*, u8);

void ValidatePendingOrderAndPrompt(OrderMenu* self) {
    s32 item;
    OrderStep* step = &self->steps[self->confirmed];
    CopyOrderSelection(&self->pending, &self->active);
    self->prompt->Clear();
    switch (step->kind) {
    case CattlePurchase:
    case SheepPurchase:
    case ChickenPurchase:
        PrepareAnimalPurchaseOrder(self, &self->pending);
        switch (CheckAnimalPurchaseOrder(&self->pending, &self->balance, 0)) {
        case 1:
            self->prompt->Show(0x2D, 0, 0);
            return;
        case 2:
            self->prompt->Show(0x2E, 0, 0);
            return;
        case 3:
            self->prompt->Show(0x2F, 0, 0);
            return;
        case 4:
            self->prompt->Show(0x30, 0, 0);
            return;
        case 5:
            self->prompt->Show(0x31, 0, 0);
            return;
        case 6:
            self->prompt->Show(0x2F, 0, 0);
            return;
        case 0:
        default:
            self->prompt->Show(11, self->pending.data.purchase, 0);
            return;
        }
    case PaidBreeding:
        PreparePaidBreedingOrder(self, &self->pending);
        switch (CheckCowBreedingOrder(&self->pending, &self->balance, 0)) {
        case 1:
            self->prompt->Show(0x25, self->pending.data.service.slot, 0);
            return;
        case 2:
            self->prompt->Show(0x26, self->pending.data.service.slot, 0);
            return;
        case 3:
            self->prompt->Show(0x27, self->pending.data.service.slot, 0);
            return;
        case 4:
            self->prompt->Show(0x28, self->pending.data.service.slot, 0);
            return;
        case 5:
            self->prompt->Show(0x29, self->pending.data.service.slot, 0);
            return;
        case 6:
            self->prompt->Show(0x2A, self->pending.data.service.slot, 0);
            return;
        case 7:
            self->prompt->Show(0x2B, self->pending.data.service.slot, 0);
            return;
        case 8:
            self->prompt->Show(0x2C, self->pending.data.service.slot, 0);
            return;
        case 9:
            self->prompt->Show(0xB2, self->pending.data.service.slot, 0);
            return;
        case 10:
            self->prompt->Show(0xF4, self->pending.data.service.slot, 0);
            return;
        case 11:
            self->prompt->Show(0xF6, self->pending.data.service.slot, 0);
            return;
        case 0:
        default:
            self->prompt->Show(10, self->pending.data.service.slot, self->pending.data.service.partner);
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
            self->prompt->Show(0x25, animal, 0);
            return;
        case 2:
            self->prompt->Show(0x26, animal, 0);
            return;
        case 3:
            self->prompt->Show(0x27, animal, 0);
            return;
        case 4:
            self->prompt->Show(0x28, animal, 0);
            return;
        case 5:
            self->prompt->Show(0x29, animal, 0);
            return;
        case 6:
            self->prompt->Show(0x2A, animal, 0);
            return;
        case 7:
            self->prompt->Show(0x2B, animal, 0);
            return;
        case 8:
            self->prompt->Show(0x2C, animal, 0);
            return;
        case 9:
            self->prompt->Show(0xB2, animal, 0);
            return;
        case 10:
            self->prompt->Show(0xF4, animal, 0);
            return;
        case 11:
            self->prompt->Show(0xF6, animal, 0);
            return;
        case 0:
        default:
            self->prompt->Show(18, self->pending.data.service.slot, self->pending.data.service.partner);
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
                self->prompt->Show(0x33, item, 0);
                return;
            case 3:
                self->prompt->Show(0x34, item, 0);
                return;
            case 4:
                self->prompt->Show(0x35, item, 0);
                return;
            }
        }
        self->prompt->Show(13, item, 0);
        return;
    }
    case ChooseQuantity: {
        PrepareAnimalSupplyOrder(self, &self->pending);
        item = self->item;
        switch (CheckAnimalSupplyOrder(self->steps[self->previous - 1].selection, self->amount,
                                       &self->balance, 0)) {
        case 2:
            self->prompt->Show(0x37, item, 0);
            return;
        case 3:
            self->prompt->Show(0x38, item, 0);
            return;
        case 4:
            self->prompt->Show(0x39, item, 0);
            return;
        case 5:
            self->prompt->Show(0x3A, item, 0);
            return;
        case 6:
            self->prompt->Show(0x3B, item, 0);
            return;
        default:
            self->prompt->Show(13, item, 0);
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
                self->prompt->Show(0x42, argument, 0);
                return;
            case 2:
                self->prompt->Show(0x43, argument, 0);
                return;
            case 3:
                self->prompt->Show(0x44, argument, 0);
                return;
            case 4:
                return;
            }
        }
        self->prompt->Show(17, self->tools[slot], 0);
        return;
    }
    case CattleSale:
    case ChickenSale:
    case SheepSale:
    case DuckSale:
        PrepareAnimalSaleOrder(self, &self->pending);
        switch (CheckAnimalSaleOrder(&self->pending, 0)) {
        case 1:
            self->prompt->Show(0x3E, self->pending.data.sale.slot, 0);
            return;
        case 2:
            self->prompt->Show(0x3E, self->pending.data.sale.slot, 0);
            return;
        case 3:
            self->prompt->Show(0x3F, self->pending.data.sale.slot, 0);
            return;
        case 5:
            self->prompt->Show(0x41, self->pending.data.sale.slot, 0);
            return;
        case 7:
            self->prompt->Show(0xB4, self->pending.data.sale.slot, 0);
            return;
        case 6:
            self->prompt->Show(0x40, self->pending.data.sale.slot, 0);
            return;
        case 4:
            self->prompt->Show(0x3F, self->pending.data.sale.slot, 0);
            return;
        case 8:
            self->prompt->Show(0xF8, self->pending.data.sale.slot, 0);
            return;
        case 0:
        default:
            self->prompt->Show(15, self->pending.data.sale.slot, 0);
            return;
        }
    }
}

void RefreshSupplyOrderQuote(OrderMenu*);
s32 HandleListMenuInput(OrderChoiceList*, u32, u32);
s32 HandleNumberPickerInput(OrderQuantity*, u32, u32);

enum { Inactive = 0, SelectionChanged = 2, AcceptChoice = 3, CancelChoice = 4 };

bool HandleOrderChoiceInput(OrderMenu* self, u32 repeat, u32 pressed) {
    if (self->steps[self->depth].kind == Closed) {
        return false;
    }
    if (self->depth == 0 || !self->choices.open) {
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
    switch (HandleNumberPickerInput(&self->quantity, repeat, pressed)) {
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
    self->prompt->Clear();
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

void ShowEmptyOrderChoiceList(OrderMenu*);
bool HasFemaleCattle();
bool HasCattleBreedingPair();
s32 CheckFacilityOrderAvailability(s32*);
bool HasAnimalsForSale();

static inline s8& Partner(OrderList& order) {
    return order.data.service.partner;
}

static inline bool SupplyMessage(OrderMenu* self, OrderStep* step, s32 message) {
    self->prompt->Clear();
    self->prompt->Show(message, self->item, 0);
    return step->Stop();
}

bool DispatchOrderMenuStep(OrderMenu* self, OrderStep* step) {
    switch (step->kind) {
    case BreedingMethod:
        if (!HasFemaleCattle()) {
            self->prompt->Clear();
            self->prompt->Show(0x24, 0, 0);
            return step->Stop();
        }
        ShowBreedingMethodChoices(self, step);
        break;
    case PairedBreeding:
        if (!HasCattleBreedingPair()) {
            self->prompt->Clear();
            self->prompt->Show(0x46, 0, 0);
            return step->Stop();
        }
        ShowCowsForPairedBreeding(self, step);
        break;
    case Facilities: {
        ShowFacilityOrderList(self, step);
        s32 argument;
        s32 error = CheckFacilityOrderAvailability(&argument);
        if (error != 0) {
            self->prompt->Clear();
            switch (error) {
            case 1:
                self->prompt->Show(0x42, 0, 0);
                break;
            case 2:
                self->prompt->Show(0x43, argument, 0);
                break;
            }
            return self->CloseChoices(step);
        }
        break;
    }
    case SaleCategories:
        ShowAnimalSaleCategories(self, step);
        if (!HasAnimalsForSale()) {
            self->prompt->Clear();
            self->prompt->Show(0x3D, 0, 0);
            return self->CloseChoices(step);
        }
        break;
    case ReviewPurchase:
        ShowEmptyOrderChoiceList(self);
        self->prompt->Clear();
        self->prompt->Show(7, self->active.data.purchase, 0);
        return self->CloseChoices(step);
    case ReviewBreeding: {
        ShowEmptyOrderChoiceList(self);
        self->prompt->Clear();
        if (Partner(self->active) != -1) {
            self->prompt->Show(9, self->active.data.service.slot, self->active.data.service.partner);
        } else {
            self->prompt->Show(8, self->active.data.service.slot, 0);
        }
        return self->CloseChoices(step);
    }
    case ReviewItem:
        ShowEmptyOrderChoiceList(self);
        self->prompt->Clear();
        self->prompt->Show(12, GetOrderSelectionItem(&self->active, self->selected->id - 1), 0);
        return self->CloseChoices(step);
    case FarmTools:
        if (CountUnownedOrderTools() > 0) {
            ShowFarmToolOrderList(self, step);
        } else {
            self->prompt->Clear();
            self->prompt->Show(0x51, 0, 0);
            return self->CloseChoices(step);
        }
        break;
    case ReviewFacility:
        ShowEmptyOrderChoiceList(self);
        self->prompt->Clear();
        for (s32 i = 0; i < 4; ++i) {
            if (self->active.data.flags & (1 << i)) {
                self->prompt->Show(0x10, i, 0);
                break;
            }
        }
        return self->CloseChoices(step);
    case ReviewSale:
        ShowEmptyOrderChoiceList(self);
        self->prompt->Clear();
        self->prompt->Show(0xE, self->active.data.sale.slot, 0);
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
