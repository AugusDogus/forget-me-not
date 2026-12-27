#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
#include "game/Field.h"
#include "game/ObjectBoxStorage.h"
#include "game/Rucksack.h"
#endif
#include "wlp1/OrderScreen.h"

namespace OrderChoices {

extern "C" bool IsOrderSelectionSlotActive(const OrderSelection*, u16);

#ifndef AWL_HOST
// The caption helpers use the module-local text constructor and destructor.
struct OrderText {
    OrderText();
    explicit OrderText(const u8*);
    virtual ~OrderText();
    u32 capacity;
    u8* data;
};

extern "C" {
void SetMenuCaptionName(OrderCursor*, const OrderText*);
void CenterListMenu(OrderChoiceList*);
OrderChoiceList* SetListMenuSelection(OrderChoiceList*, s32);
u32 GetListMenuSelection(const OrderChoiceList*);
}

static inline void HideLabel(OrderMenu* self) {
    self->cursor.visible = false;
    HideClippedLabel(&self->cursor);
}

static inline void UpdateLabel(OrderMenu* self) {
    void* messages = gMessageBank;
    OrderText text;
    switch (self->selected->type) {
    case 1:
        if (self->selected->label) {
            OrderText label(GetMessageText(messages, 0x41, self->selected->label));
            SetMenuCaptionName(&self->cursor, &label);
            ApplyMenuCaptionName(&self->cursor);
            self->cursor.visible = true;
            ShowClippedLabel(&self->cursor);
        } else {
            HideLabel(self);
        }
        break;
    case 0:
    default:
        HideLabel(self);
        break;
    }
}
#endif

static inline void GetPromptArgument(const OrderMenu* self, const OrderStep& step, s32& argument) {
    // Only prompts 0x19 (quantity) and 0x23 (partner) read the first word.
    // Retail leaves it uninitialized on the other paths. Define it on hosts.
#ifndef __MWERKS__
    argument = 0;
#endif
    if (step.kind == ChooseQuantity) {
#ifdef AWL_HOST
        const Rucksack* bag = &gSaveGame->rucksack;
        const ItemBox* storage = &gSaveGame->shelf;
#else
        const Rucksack* bag = &Field<Rucksack>(gSaveGame, 0x50);
        const ObjectBoxStorage* storage = &Field<ObjectBoxStorage>(gSaveGame, 0x14D0);
#endif
        s32 quantity, id;
        argument = 0;
        s32 pos = bag->FindPosition(self->item, 0);
        if (pos >= 0) {
            bag->Read(&id, &quantity, 0, pos);
            argument = quantity;
        }
        pos = storage->FindSlot(self->item);
        if (pos >= 0) {
            storage->Read(&id, &quantity, pos);
            argument += quantity;
        }
    }
    if (step.kind == ChoosePartner) {
        const OrderStep* parent = &self->steps[self->previous];
        argument = parent->options[parent->selection];
    }
}

static inline void ShowPrompt(OrderMenu* self, const OrderStep& step, s32 argument) {
#ifdef AWL_HOST
    self->Close();
    self->Queue(orderPages[step.kind].message, argument, 0);
    self->choices.Center();
#else
    self->prompt->Clear();
    self->prompt->Show(orderPages[step.kind].message, argument, 0);
    CenterListMenu(&self->choices);
#endif
}

static inline void RestorePrompt(OrderMenu* self, const OrderStep& step) {
#ifdef AWL_HOST
    if (!self->choices.active) {
#else
    if (!self->choices.open) {
#endif
        SetListMenuSelection(&self->choices, step.selection);
        OpenListMenu(&self->choices);
    }
    s32 argument;
    GetPromptArgument(self, step, argument);
    ShowPrompt(self, step, argument);
}

static inline void PushStep(OrderMenu* self, const OrderStep& next) {
    ++self->depth;
    if (self->depth >= 16) {
        --self->depth;
        return;
    }
    self->previous = self->depth - 1;
    self->previous = self->previous < 0 ? 0 : self->previous;
    OrderStep* step = &self->steps[self->depth];
    *step = next;
    if (step->kind == Closed || DispatchOrderMenuStep(self, step)) {
        return;
    }
    s32 argument;
    GetPromptArgument(self, *step, argument);
    ShowPrompt(self, *step, argument);
    self->state = 1;
}

extern "C" {
s32 PopOrderMenuStep(OrderMenu* self) {
    s32 hasParent;
    --self->depth;
    if (self->depth <= 0) {
        self->depth = 0;
        CloseListMenu(&self->choices);
#ifdef AWL_HOST
        self->Close();
        self->item = 0;
        self->amount = 0;
        SelectOrderMenuButton(self, self->selected->id);
#else
        self->prompt->Clear();
        self->item = 0;
        self->amount = 0;
        OrderButton* last = self->selected;
        u32 id = last->id;
        if (id < 8) {
            OrderPoint position;
            self->selected = &self->buttons[id];
            self->selected->icon->GetPosition(position);
            self->cursor.SetPosition(position);
        }
        if (self->selected != last) {
            if (last) {
                last->focus(self, last->icon, false);
            }
            if (self->selected) {
                self->selected->focus(self, self->selected->icon, true);
            }
        }
        UpdateLabel(self);
#endif
        hasParent = 0;
    } else {
        self->previous = self->depth - 1;
        self->previous = self->previous < 0 ? 0 : self->previous;
        s32 depth = self->depth;
        if (self->steps[depth].kind == Closed) {
            return 1;
        }
        if (DispatchOrderMenuStep(self, &self->steps[depth])) {
            return 1;
        }
        RestorePrompt(self, self->steps[depth]);
        self->state = hasParent = 1;
    }
    return hasParent;
}

void AdvanceOrderMenuStep(OrderMenu* self) {
    u32 choice = GetListMenuSelection(&self->choices);
    self->steps[self->depth].selection = choice;
    OrderDefinition* page = &self->page;
    if (page->next[choice] == ConfirmOrder) {
        self->confirmed = self->depth;
        self->previous = self->depth - 1;
        self->previous = self->previous < 0 ? 0 : self->previous;
    }
    OrderStep next;
    next.Open(page->next[choice]);
    next.message = page->message;
    PushStep(self, next);
}

void OpenAnimalOrderChoices(OrderMenu* self) {
    OrderStep next;
    if (self->active.data.purchase != OrderList::NoKind) {
        next.Open(ReviewPurchase);
    } else if (self->active.data.service.slot != -1) {
        next.Open(ReviewBreeding);
    } else {
        next.Open(AnimalCategories);
    }
    PushStep(self, next);
}

void OpenOrderItemSlotChoices(OrderMenu* self) {
    OrderStep next;
    if (IsOrderSelectionSlotActive(&self->active, self->selected->id - 1)) {
        next.Open(ReviewItem);
    } else {
        next.Open(ItemCategories);
    }
    PushStep(self, next);
}

void OpenFacilityOrderChoices(OrderMenu* self) {
    OrderStep next;
    if (self->active.data.flags != 0) {
        next.Open(ReviewFacility);
    } else {
        next.Open(Facilities);
    }
    PushStep(self, next);
}

void OpenAnimalSaleChoices(OrderMenu* self) {
    OrderStep next;
    if (self->active.data.sale.slot != -1) {
        next.Open(ReviewSale);
    } else {
        next.Open(SaleCategories);
    }
    PushStep(self, next);
}
}

} // namespace OrderChoices
