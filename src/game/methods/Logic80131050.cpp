#include "game/OrderCatalog.h"

namespace FarmOrders {
extern "C" bool CanSellCatalogAnimal(s32 kind) {
    return (orderCatalog[kind].flags & Sell) == Sell;
}
} // namespace FarmOrders
