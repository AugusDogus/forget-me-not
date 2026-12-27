#ifndef WLP1_SHOP_RECORDS_H
#define WLP1_SHOP_RECORDS_H

#include "game/OrderList.h"

namespace Register {
enum Category { Daily, Seasonal, Overall };
enum RecordType { Empty, Product, Purchase, Order, Supply, Upgrade, Sale };

struct Record {
    Record(RecordType type = Empty, s32 id = 0, s16 quantity = 0)
        : id(id), name(), quantity(quantity), type(type), waived(false) {}

    void SetName(const OrderName& source) {
        for (u32 i = 0; i < sizeof(name); ++i) name[i] = source.text[i];
    }

    s32 id;
    u8 name[sizeof(OrderName)];
    s16 quantity;
    RecordType type;
    bool waived;
};
} // namespace Register

#endif
