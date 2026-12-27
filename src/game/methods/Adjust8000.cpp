#include "game/ThisAdjust.h"

SECONDARY_ENTRY(Entry_80009FEC, 0x18) // DestroyMapItemActor
VIRTUAL_ENTRY(Entry_80009FF4, 0x88, 0x10) // DestroyMapItemActor
SECONDARY_ENTRY(Entry_8000A008, 0x30) // DestroyMapItemActor
SECONDARY_ENTRY(Entry_8000A010, 0x70) // DestroyMapItemActor
SECONDARY_ENTRY(Entry_8000A028, 0x18) // DestroyPositionedActor
VIRTUAL_ENTRY(Entry_8000A030, 0x70, 0x10) // DestroyPositionedActor
SECONDARY_ENTRY(Entry_8000A044, 0x30) // DestroyPositionedActor
SECONDARY_ENTRY(Entry_8000A04C, 0x18) // DestroyLinkedActor
VIRTUAL_ENTRY(Entry_8000A054, 0x70, 0x10) // DestroyLinkedActor
SECONDARY_ENTRY(Entry_8000A068, 0x30) // DestroyLinkedActor
VIRTUAL_ENTRY(Entry_8000A070, 0x40, 0x10) // DestroyActorAreaLink
VIRTUAL_ENTRY(Entry_8000A084, 0x18, 0x10) // DestroyActorTypeLink
VIRTUAL_ENTRY(Entry_8000A098, 0x18, 0x10) // DestroyActorIdLink
SECONDARY_ENTRY(Entry_8000A0AC, 0x18) // DestroyMapItemEntity
VIRTUAL_ENTRY(Entry_8000A0B4, 0x118, 0x10) // ReceiveMapItemEntityMessage
VIRTUAL_ENTRY(Entry_8000A0C8, 0x118, 0x10) // GetMapItemEntityTarget
VIRTUAL_ENTRY(Entry_8000A0DC, 0x118, 0x10) // DestroyMapItemEntity
SECONDARY_ENTRY(Entry_8000A0F0, 0x30) // DestroyMapItemEntity
SECONDARY_ENTRY(Entry_8000A0F8, 0x70) // DestroyMapItemEntity
SECONDARY_ENTRY(Entry_8000A100, 0x88) // TickMapItemEntity
SECONDARY_ENTRY(Entry_8000A108, 0x88) // EndMapItemEntityUpdate
SECONDARY_ENTRY(Entry_8000A110, 0x88) // BeginMapItemEntityUpdate
SECONDARY_ENTRY(Entry_8000A118, 0xA0) // DrawMapItemEntity
SECONDARY_ENTRY(Entry_8000A120, 0xA0) // DestroyMapItemEntity
SECONDARY_ENTRY(Entry_8000A128, 0xB8) // QueueMapItemEntityDraw
SECONDARY_ENTRY(Entry_8000A130, 0xB8) // DestroyMapItemEntity
SECONDARY_ENTRY(Entry_8000A138, 0x88) // DestroyMapItemEntity
SECONDARY_ENTRY(Entry_8000A140, 0x18) // DestroyStoredItem
VIRTUAL_ENTRY(Entry_8000A148, 0xDC, 0x10) // ReceiveStoredItemMessage
VIRTUAL_ENTRY(Entry_8000A15C, 0xDC, 0x10) // GetStoredItemTarget
VIRTUAL_ENTRY(Entry_8000A170, 0xDC, 0x10) // DestroyStoredItem
SECONDARY_ENTRY(Entry_8000A184, 0x30) // DestroyStoredItem
SECONDARY_ENTRY(Entry_8000A18C, 0x70) // DestroyStoredItem
SECONDARY_ENTRY(Entry_8000A194, 0x88) // TickStoredItem
SECONDARY_ENTRY(Entry_8000A19C, 0x88) // EndStoredItemUpdate
SECONDARY_ENTRY(Entry_8000A1A4, 0x88) // BeginStoredItemUpdate
SECONDARY_ENTRY(Entry_8000A1AC, 0xA0) // DrawStoredItem
SECONDARY_ENTRY(Entry_8000A1B4, 0xA0) // DestroyStoredItem
SECONDARY_ENTRY(Entry_8000A1BC, 0xB8) // QueueStoredItemDraw
SECONDARY_ENTRY(Entry_8000A1C4, 0xB8) // DestroyStoredItem
SECONDARY_ENTRY(Entry_8000A1CC, 0x88) // DestroyStoredItem
SECONDARY_ENTRY(Entry_8000F728, 0x18) // DestroySaveGame
SECONDARY_ENTRY(Entry_8000F730, 0x30) // DestroySaveGame
SECONDARY_ENTRY(Entry_8000F738, 0x48) // DestroySaveGame
SECONDARY_ENTRY(Entry_8000F740, 0x4C) // TransferSaveGameFields
SECONDARY_ENTRY(Entry_8000F748, 0x4C) // DestroySaveGame
