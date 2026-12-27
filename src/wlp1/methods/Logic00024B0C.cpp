#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" const u8* GetItemName(s32);

extern "C" void FormatSavedOrderSummary(OrderMenu*, MenuTextBuffer* output) {
    const OrderList::Data& orders = gSaveGame->statement.orders.data;
    TemporaryMenuText animal;
    MenuFormatter args;
    s32 count = 0;
    if (orders.purchase != OrderList::NoKind) {
        args.arguments[count] = 12;
        GetOrderAnimalDisplayName(&animal, orders.purchase);
        args.text[count++] = GetTextBufferData(&animal);
    }
    // The order form has one animal and three shared slots for tools and supplies.
    for (u16 i = 0; i < 3; ++i) {
        if (orders.supplies[i] > 0) {
            args.arguments[count] = count + 13;
            args.text[count] = GetItemName(AnimalSupplyId(i));
            args.numbers[count++] = orders.supplies[i];
        }
    }
    for (u16 i = 0; i < 8 && count < 4; ++i) {
        if (orders.tools & (1 << i)) {
            args.arguments[count] = count + 17;
            args.text[count++] = GetItemName(FarmToolId(i));
        }
    }
    if (count) {
        TemporaryMenuText format(GetMessageText(gMessageBank, 0x33, count + 0xBE));
        args.Format(*output, format);
    } else {
        AssignTextBufferMessage(output, GetMessageText(gMessageBank, 0x33, 0xC3));
    }
}
} // namespace OrderChoices
#else
#include "game/Field.h"
#include "game/Storage.h"

namespace OrderMessages {
struct OrderMessageMenu;

struct OrderText {
    OrderText();
    explicit OrderText(const u8* text);
    virtual ~OrderText();
    u8* Data() const;
    void Reserve(u32 size);
    void Assign(const u8* message);
    u32 size;
    u8* data;
};

struct OrderFormat {
    OrderFormat();

    virtual ~OrderFormat() {}

    u32 Size(const u8* format);
    u8* Write(u8* dest, const u8* format);

    const u8* names[8];
    s32 counts[8];
    s32 messages[8];
    s32 field64;
};

struct OrderList {
    u8 field00[0x2E];
    u8 animalKind;
    s16 supplies[3];
    u16 tools;
};

struct Records {
    u8 data[0x1508];
    OrderList orders;
};

extern "C" {
extern u8* gSaveGame;
extern void* gMessageBank;
const u8* GetMessageText(void*, u8, u32);
const u8* GetItemName(s32);
void GetOrderAnimalDisplayName(OrderText*, s32);
s16 GetOrderedSupplyQuantity(const OrderList*, u16);
bool HasAnimalSupplyOrders(const OrderList*);
}

static inline void* GetMessages() {
    return gMessageBank;
}

extern "C" void FormatSavedOrderSummary(OrderMessageMenu*, OrderText* output) {
    void* messages;
    s32 i;
    s32 quantity;
    u16 tools;

    Records* records = &Field<Records>(gSaveGame, 0x10000);
    OrderList* list = &records->orders;
    messages = GetMessages();
    OrderText animal;
    OrderFormat args;
    s32 count = 0;
    if (list->animalKind != 31) {
        args.messages[count] = 12;
        GetOrderAnimalDisplayName(&animal, list->animalKind);
        args.names[count] = animal.Data();
        ++count;
    }
    if (HasAnimalSupplyOrders(list)) {
        for (i = 0; i < 3; ++i) {
            quantity = GetOrderedSupplyQuantity(list, i);
            if (quantity > 0) {
                args.messages[count] = count + 13;
                args.names[count] = GetItemName(AnimalSupplyId(i));
                args.counts[count] = quantity;
                ++count;
            }
        }
    }
    if (list->tools != 0) {
        tools = list->tools;
        for (s32 j = 0; j < 8; ++j) {
            if (tools & (1 << j)) {
                args.messages[count] = count + 17;
                args.names[count] = GetItemName(FarmToolId(j));
                ++count;
            }
        }
    }

    if (count > 0) {
        OrderText format(GetMessageText(messages, 0x33, count + 0xBE));
        output->Reserve(args.Size(format.Data()));
        args.Write(output->Data(), format.Data());
    } else {
        output->Assign(GetMessageText(messages, 0x33, 0xC3));
    }
}

} // namespace OrderMessages
#endif
