#include "game/ThisAdjust.h"

SECONDARY_ENTRY(Entry_800F71AC, 0x18) // DrawMapMenuHook
SECONDARY_ENTRY(Entry_800F71B4, 0x18) // DestroyMapMenu
SECONDARY_ENTRY(Entry_800F71BC, 0x30) // DestroyMapMenu
SECONDARY_ENTRY(Entry_800F71C4, 0x48) // DestroyMapMenu
VIRTUAL_ENTRY(Entry_800F71CC, 0xD3C, 0x20) // OnMapMenuDialogClose
VIRTUAL_ENTRY(Entry_800F71E0, 0xD3C, 0x20) // HandleMapMenuRequest
VIRTUAL_ENTRY(Entry_800F71F4, 0xD3C, 0x20) // DestroyMapMenu
VIRTUAL_ENTRY(Entry_800F851C, 0x14, 0x4) // SerializeSavedDishes
VIRTUAL_ENTRY(Entry_800F8530, 0x14, 0x4) // DestroySavedDishes
VIRTUAL_ENTRY(Entry_800F960C, 0x20, 0x4) // SerializeToolRackFlags
VIRTUAL_ENTRY(Entry_800F9620, 0x20, 0x4) // DestroySavedFlags
VIRTUAL_ENTRY(Entry_800F9634, 0xAC, 0x4) // SerializeItemStorage
VIRTUAL_ENTRY(Entry_800F9648, 0xAC, 0x4) // DestroyItemStorage
SECONDARY_ENTRY(Entry_800FAFB4, 0x18) // SkipMapLampDraw
SECONDARY_ENTRY(Entry_800FAFBC, 0x18) // DestroyMapLamp
SECONDARY_ENTRY(Entry_800FAFC4, 0x30) // DestroyMapLamp
SECONDARY_ENTRY(Entry_800FAFCC, 0x48) // DestroyMapLamp
VIRTUAL_ENTRY(Entry_800FF910, 0x370, 0x4) // SerializeSavedNames
VIRTUAL_ENTRY(Entry_800FF924, 0x370, 0x4) // DestroySavedNames
