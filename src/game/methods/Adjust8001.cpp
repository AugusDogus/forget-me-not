#include "game/ThisAdjust.h"

VIRTUAL_ENTRY(Entry_800113C4, 0x18, 0x10) // ReceiveMissingActorMessage
VIRTUAL_ENTRY(Entry_800113D8, 0x18, 0x10) // DestroyMissingActor
SECONDARY_ENTRY(Entry_80011C28, 0x18) // DestroyTimerActor
VIRTUAL_ENTRY(Entry_80011C30, 0xC4, 0x10) // HandleTimerActorMessage
SECONDARY_ENTRY(Entry_8001A7AC, 0x18) // DrawMapObjects
SECONDARY_ENTRY(Entry_8001A7B4, 0x18) // DestroyMapObjects
SECONDARY_ENTRY(Entry_8001A7BC, 0x30) // LateUpdateMapObjects
SECONDARY_ENTRY(Entry_8001A7C4, 0x30) // DestroyMapObjects
SECONDARY_ENTRY(Entry_8001A7CC, 0x48) // DestroyMapObjects
SECONDARY_ENTRY(Entry_8001A7D4, 0x4C) // ClearMapObjectPalette
SECONDARY_ENTRY(Entry_8001A7DC, 0x4C) // BindMapObjectPalette
SECONDARY_ENTRY(Entry_8001A7E4, 0x4C) // DestroyMapObjects
SECONDARY_ENTRY(Entry_8001B954, 0x18) // DrawMapParticles
SECONDARY_ENTRY(Entry_8001B95C, 0x18) // DestroyMapParticleTask
SECONDARY_ENTRY(Entry_8001B964, 0x30) // LateUpdateMapParticles
SECONDARY_ENTRY(Entry_8001B96C, 0x30) // DestroyMapParticleTask
SECONDARY_ENTRY(Entry_8001B974, 0x48) // DestroyMapParticleTask
