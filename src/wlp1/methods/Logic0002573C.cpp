#include "game/Barn.h"
#include "game/Field.h"
#include "game/Ingredients.h"
#include "game/Storage.h"

struct OrderEditor {
    struct Data {
        u8 fields[0x2E];
        u8 animalKind;
    };

    struct Selection {
        Data* data;
        u8 fields[0x68 - 4];
    };

    struct Frame {
        s8 options[8];
        s32 value;
        u16 kind;
        u8 count;
        u8 cursor;
    };

    u8 prefix[0x218];
    u8* selected;
    Selection current;
    Selection pending;
    u8 field2EC[0x459C - 0x2EC];
    s32 mode;
    u8 field45A0[0x4670 - 0x45A0];
    Frame stack[16];
    u16 tools[8];
    s32 depth;
    s32 confirmed;
    s32 previous;
    s32 item;
    s32 amount;
    s32 next;
    s32 after;
    s32 field479C;
    s32 timer;
};

struct OrderResult {
    u8 prefix[0x58];
    s32 state;
    u8 field5C[0x1C0 - 0x5C];
    s32 choice;
};

struct OrderMessage {
    s32 id;
    s32 argument;
    s32 value;
};

extern "C" {
extern OrderResult* gDialogTask;
extern void* gRuntimeState;
extern void* gSaveGame;
void CopyOrderSelection(OrderEditor::Selection*, const OrderEditor::Selection*);
void RefreshOrderSlotsAndBalance(OrderEditor*);
void ResetOrderMenuChoices(OrderEditor*);
void PopOrderMenuStep(OrderEditor*);
bool IsLivestockOrderKind(s32);
void ClearOrderSelectionSlot(OrderEditor::Selection*, u16);
s32 GetOrderSelectionItem(const OrderEditor::Selection*, u16);
s16 GetOrderedSupplyQuantity(const OrderEditor::Data*, u16);
void SetOrderSelectionSlot(OrderEditor::Selection*, s32, s16, u16);
void ClearAnimalPurchaseOrder(OrderEditor::Data*);
void ClearBreedingOrder(OrderEditor::Data*);
void RemoveFarmToolOrder(OrderEditor::Data*, s32);
void RemoveAnimalSupplyOrder(OrderEditor::Data*, s32);
void ClearFacilityUpgradeOrders(OrderEditor::Data*);
void ClearAnimalSaleOrder(OrderEditor::Data*);

static inline void RefreshOrder(OrderEditor* self) {
    RefreshOrderSlotsAndBalance(self);
    ResetOrderMenuChoices(self);
}

void HandleOrderMenuChoice(OrderEditor* self, const OrderMessage* message) {
    OrderResult* result = gDialogTask;
    switch (message->id) {
    case 11:
        switch (result->choice) {
        case 0:
            CopyOrderSelection(&self->current, &self->pending);
            RefreshOrder(self);
            if (IsLivestockOrderKind(self->current.data->animalKind)) {
                Field<s32>(gRuntimeState, 0x24) = 0x42;
                self->next = 6;
                self->after = 7;
                self->timer = 0;
                self->mode = 4;
            }
            break;
        case 1:
            PopOrderMenuStep(self);
            break;
        }
        break;
    case 10:
    case 18:
        switch (result->choice) {
        case 0:
            CopyOrderSelection(&self->current, &self->pending);
            RefreshOrder(self);
            break;
        case 1:
            PopOrderMenuStep(self);
            break;
        }
        break;
    case 13:
        switch (result->choice) {
        case 0: {
            CopyOrderSelection(&self->current, &self->pending);
            int i;
            s32 slot;
            s32 item;
            OrderEditor::Frame* frame = &self->stack[self->confirmed];
            slot = *self->selected - 1;
            if (frame->kind == 9) {
                item = FarmToolId(self->tools[frame->cursor]);
            } else {
                item = self->item;
            }
            ClearOrderSelectionSlot(&self->current, slot);
            for (i = 0; i < 3; ++i) {
                if (item == GetOrderSelectionItem(&self->current, i)) {
                    ClearOrderSelectionSlot(&self->current, i);
                }
            }
            // This prompt is entered only for animal supplies and farm tools.
            s32 quantity;
            if (IsAnimalSupply(item)) {
                quantity = GetOrderedSupplyQuantity(self->current.data, FindAnimalSupply(item));
            } else if (IsFarmTool(item)) {
                quantity = 1;
            }
            SetOrderSelectionSlot(&self->current, item, quantity, slot);
            RefreshOrder(self);
            self->item = 0;
            self->amount = 0;
            break;
        }
        case 1:
            PopOrderMenuStep(self);
            break;
        }
        break;
    case 17:
        switch (result->choice) {
        case 0:
            CopyOrderSelection(&self->current, &self->pending);
            RefreshOrder(self);
            break;
        case 1:
            PopOrderMenuStep(self);
            break;
        }
        break;
    case 15:
        switch (result->choice) {
        case 0:
            CopyOrderSelection(&self->current, &self->pending);
            RefreshOrder(self);
            break;
        case 1:
            PopOrderMenuStep(self);
            break;
        }
        break;
    case 7:
        switch (result->choice) {
        case 0:
            if (IsLivestockOrderKind(self->current.data->animalKind)) {
                Field<Barn>(gSaveGame, 0x123D0).Remove(0x42);
            }
            ClearAnimalPurchaseOrder(self->current.data);
            RefreshOrder(self);
            break;
        case 1:
            PopOrderMenuStep(self);
            break;
        }
        break;
    case 8:
    case 9:
        switch (result->choice) {
        case 0:
            ClearBreedingOrder(self->current.data);
            RefreshOrder(self);
            break;
        case 1:
            PopOrderMenuStep(self);
            break;
        }
        break;
    case 12:
        switch (result->choice) {
        case 0: {
            s32 item;
            s32 slot = *self->selected - 1;
            item = GetOrderSelectionItem(&self->current, slot);
            RemoveFarmToolOrder(self->current.data, item);
            RemoveAnimalSupplyOrder(self->current.data, item);
            ClearOrderSelectionSlot(&self->current, slot);
            RefreshOrder(self);
            break;
        }
        case 1:
            PopOrderMenuStep(self);
            break;
        }
        break;
    case 16:
        switch (result->choice) {
        case 0:
            ClearFacilityUpgradeOrders(self->current.data);
            RefreshOrder(self);
            break;
        case 1:
            PopOrderMenuStep(self);
            break;
        }
        break;
    case 14:
        switch (result->choice) {
        case 0:
            ClearAnimalSaleOrder(self->current.data);
            RefreshOrder(self);
            break;
        case 1:
            PopOrderMenuStep(self);
            break;
        }
        break;
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3A:
    case 0x3B:
    case 0x3D:
    case 0x3E:
    case 0x3F:
    case 0x40:
    case 0x41:
    case 0x42:
    case 0x43:
    case 0x44:
    case 0x46:
    case 0x51:
    case 0xB2:
    case 0xB4:
    case 0xF4:
    case 0xF6:
    case 0xF8:
        PopOrderMenuStep(self);
        break;
    }
    gDialogTask->state = 0;
}
}
