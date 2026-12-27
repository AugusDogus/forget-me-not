#include "game/OrderCatalog.h"

namespace FarmOrders {
extern "C" u8 IsOrderAnimalFemale(s32 kind) {
    return orderCatalog[kind].female;
}
} // namespace FarmOrders
