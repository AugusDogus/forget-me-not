#include "game/ThisAdjust.h"

VIRTUAL_ENTRY(Entry_8013245C, 0x10, 0x4) // SerializeUpgradeOrder
VIRTUAL_ENTRY(Entry_80132470, 0x10, 0x4) // DestroyUpgradeOrder
VIRTUAL_ENTRY(Entry_80132D48, 0x64, 0x4) // SerializeAnimalOrders
VIRTUAL_ENTRY(Entry_80132D5C, 0x64, 0x4) // DestroyAnimalOrders
VIRTUAL_ENTRY(Entry_801368A8, 0x20, 0x4) // SerializePendingAnimalOrder
VIRTUAL_ENTRY(Entry_801368BC, 0x20, 0x4) // DestroyPendingOrder
VIRTUAL_ENTRY(Entry_801368D0, 0x48, 0x4) // SerializeOrderSchedule
VIRTUAL_ENTRY(Entry_801368E4, 0x48, 0x4) // DestroyOrderSchedule
SECONDARY_ENTRY(Entry_801368F8, 0x18) // DestroyOrderManager
SECONDARY_ENTRY(Entry_80136900, 0x30) // DestroyOrderManager
SECONDARY_ENTRY(Entry_80136908, 0x48) // DestroyOrderManager
SECONDARY_ENTRY(Entry_80139A9C, 0x18) // DrawLeafEffect
SECONDARY_ENTRY(Entry_80139AA4, 0x18) // DestroyLeafEffect
SECONDARY_ENTRY(Entry_80139AAC, 0x30) // UpdateLeafEffect
SECONDARY_ENTRY(Entry_80139AB4, 0x30) // DestroyLeafEffect
SECONDARY_ENTRY(Entry_80139ABC, 0x48) // DestroyLeafEffect
SECONDARY_ENTRY(Entry_80139AC4, 0x18) // DestroyLeafManager
SECONDARY_ENTRY(Entry_80139ACC, 0x30) // DestroyLeafManager
SECONDARY_ENTRY(Entry_80139AD4, 0x48) // DestroyLeafManager
