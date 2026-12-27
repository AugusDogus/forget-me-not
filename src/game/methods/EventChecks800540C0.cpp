#include "game/Field.h"
#include "game/OrderCatalog.h"

extern "C" void* SetAnimalPurchaseOrder(void* order, s32 animalKind) {
    if (animalKind < FarmOrders::FirstBreeding) {
        Field<u8>(order, 0x2E) = animalKind;
    }
    return order;
}
