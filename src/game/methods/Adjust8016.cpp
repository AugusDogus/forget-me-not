#include "game/ThisAdjust.h"

VIRTUAL_ENTRY(Entry_80160B40, 0x8C, 0x4) // SerializePetSave
VIRTUAL_ENTRY(Entry_80160B54, 0x8C, 0x4) // DestroyPetSave
SECONDARY_ENTRY(Entry_80160B68, 0x18) // DestroyCatActor
VIRTUAL_ENTRY(Entry_80160B70, 0x208, 0x10) // HandleCatActorEvent
VIRTUAL_ENTRY(Entry_80160B84, 0x208, 0x10) // DescribeCatInteraction
VIRTUAL_ENTRY(Entry_80160B98, 0x208, 0x10) // DestroyCatActor
SECONDARY_ENTRY(Entry_80160BAC, 0x30) // DestroyCatActor
SECONDARY_ENTRY(Entry_80160BB4, 0x70) // TickCatActor
SECONDARY_ENTRY(Entry_80160BBC, 0x70) // EndCatActorUpdate
SECONDARY_ENTRY(Entry_80160BC4, 0x70) // BeginCatActorUpdate
SECONDARY_ENTRY(Entry_80160BCC, 0x88) // DrawCatActor
SECONDARY_ENTRY(Entry_80160BD4, 0x88) // DestroyCatActor
SECONDARY_ENTRY(Entry_80160BDC, 0xA0) // PrepareCatActorDraw
SECONDARY_ENTRY(Entry_80160BE4, 0xA0) // DestroyCatActor
SECONDARY_ENTRY(Entry_80160BEC, 0xB8) // DestroyCatActor
SECONDARY_ENTRY(Entry_80160BF4, 0x70) // DestroyCatActor
VIRTUAL_ENTRY(Entry_80168964, 0x98, 0x4) // TransferDogMotionRecord
VIRTUAL_ENTRY(Entry_80168978, 0x98, 0x4) // DestroyDogMotionRecord
SECONDARY_ENTRY(Entry_8016898C, 0x18) // DestroyDogActor
VIRTUAL_ENTRY(Entry_80168994, 0x210, 0x10) // HandleDogActorEvent
VIRTUAL_ENTRY(Entry_801689A8, 0x210, 0x10) // GetDogTargetId
VIRTUAL_ENTRY(Entry_801689BC, 0x210, 0x10) // DestroyDogActor
SECONDARY_ENTRY(Entry_801689D0, 0x30) // DestroyDogActor
SECONDARY_ENTRY(Entry_801689D8, 0x70) // TickDogActor
SECONDARY_ENTRY(Entry_801689E0, 0x70) // EndDogActorUpdate
SECONDARY_ENTRY(Entry_801689E8, 0x70) // BeginDogActorUpdate
SECONDARY_ENTRY(Entry_801689F0, 0x88) // DrawDogActor
SECONDARY_ENTRY(Entry_801689F8, 0x88) // DestroyDogActor
SECONDARY_ENTRY(Entry_80168A00, 0xA0) // QueueDogActorDraw
SECONDARY_ENTRY(Entry_80168A08, 0xA0) // DestroyDogActor
SECONDARY_ENTRY(Entry_80168A10, 0xB8) // DestroyDogActor
SECONDARY_ENTRY(Entry_80168A18, 0x70) // DestroyDogActor
SECONDARY_ENTRY(Entry_8016FA70, 0x18) // DestroyInteractionTask
VIRTUAL_ENTRY(Entry_8016FA78, 0xD8, 0x10) // HandleInteractionDialogueEvent
VIRTUAL_ENTRY(Entry_8016FA8C, 0xD8, 0x10) // GetInteractionTaskTargetId
VIRTUAL_ENTRY(Entry_8016FAA0, 0xD8, 0x10) // DestroyInteractionTask
SECONDARY_ENTRY(Entry_8016FAB4, 0x30) // DestroyInteractionTask
SECONDARY_ENTRY(Entry_8016FABC, 0x70) // DestroyInteractionTask
SECONDARY_ENTRY(Entry_8016FAC4, 0x84) // TickInteractionTask
SECONDARY_ENTRY(Entry_8016FACC, 0x84) // EndInteractionTaskUpdate
SECONDARY_ENTRY(Entry_8016FAD4, 0x84) // BeginInteractionTaskUpdate
SECONDARY_ENTRY(Entry_8016FADC, 0x9C) // DestroyInteractionTask
SECONDARY_ENTRY(Entry_8016FAE4, 0xB4) // DestroyInteractionTask
SECONDARY_ENTRY(Entry_8016FAEC, 0xCC) // DestroyInteractionTask
SECONDARY_ENTRY(Entry_8016FAF4, 0x84) // DestroyInteractionTask
