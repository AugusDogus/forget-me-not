#include "game/Field.h"
#ifdef AWL_HOST
#include "sdk/modules.h"
#endif

extern "C" {

extern uaddr gClock;
extern uaddr gTasks;
extern uaddr gWeather;
extern uaddr roomActorsAlias;
extern uaddr gMapSoundListener;
extern uaddr gRoomObjects;
extern uaddr gRuntimeState;
extern uaddr gAnimalActors;
extern uaddr gEraseManager;
extern uaddr gScreenEffectsAlias;
extern uaddr gEventManager;
extern uaddr gDialogTask;
extern uaddr gSaveGame;
extern uaddr gSoundManager;
extern uaddr gIconManager;
extern uaddr gOrderManager;
extern uaddr gMessageBank;
extern uaddr gMapItemObjects;
extern uaddr gCropField;
extern uaddr gMapWorldAlias;
extern uaddr gSceneController;
extern uaddr gScreenProjection;
extern uaddr gFieldView;
extern uaddr gEffectManager;

#ifndef AWL_HOST
u32 GetEventTriggerType(const void* self) { return Field<u32>(self, 0x4568); }
#endif

uaddr EventMessageBank() { return gMessageBank; }

uaddr EventTasks() { return gTasks; }

uaddr EventRoomObjects() { return gRoomObjects; }

uaddr EventIconManager() { return gIconManager; }

uaddr EventEffectManager() { return gEffectManager; }

uaddr EventWorld() { return gMapWorldAlias; }

uaddr EventClock() { return gClock; }

uaddr EventMapSoundListener() { return gMapSoundListener; }

uaddr EventSound() { return gSoundManager; }

uaddr EventWeather() { return gWeather; }

uaddr EventEraseManager() { return gEraseManager; }

uaddr EventScreenProjection() { return gScreenProjection; }

#ifdef AWL_HOST
// The native task links precede the OrbitView used by the event camera.
const OrbitView* EventFieldView() { return AwlFieldOrbitView(); }
#else
uaddr EventFieldView() { return gFieldView; }
#endif

uaddr EventScreenFade() { return gScreenEffectsAlias; }

uaddr EventManagerInstance() { return gEventManager; }

uaddr EventMessages() { return gDialogTask; }

uaddr EventCropField() { return gCropField; }

uaddr EventRoomActors() { return roomActorsAlias; }

uaddr EventMapItemObjects() { return gMapItemObjects; }

uaddr EventAnimalActors() { return gAnimalActors; }

uaddr EventOrderManager() { return gOrderManager; }

uaddr EventScenes() { return gSceneController; }

uaddr EventRuntimeState() { return gRuntimeState; }

uaddr EventSaveGame() { return gSaveGame; }

#ifndef AWL_HOST
u8 GetUnlockedRecordCount(const void* self) { return Field<u8>(self, 0x12); }

u8 GetResidentScheduleIndex(const void* self) { return Field<u8>(self, 0x24); }

u8* GetEventFacilityInventory(u8* self) { return self + 0x118C8; }

u8* GetEventMoneyAccount(u8* self) { return self + 0x11A14; }

u8* GetSavedEventFlags(u8* self) { return self + 0x12078; }

u32 GetEventSpouseId(const void* self) { return Field<u32>(self, 0x27E54); }

u8* GetEventRucksack(u8* self) { return self + 0x50; }

u8* GetEventPlayerData(u8* self) { return self + 0x11B80; }

u8* GetEventDairyStorage(u8* self) { return self + 0x1119C; }

u8* GetEventCropStorage(u8* self) { return self + 0x111BC; }

u8* GetEventShelfStorage(u8* self) { return self + 0x14D0; }

u8* GetEventFoodStock(u8* self) { return self + 0x14A8; }

u8* GetEventToolRack(u8* self) { return self + 0x1550; }

u8* GetEventDigRecord(u8* self) { return self + 0x14C04; }

u8* GetEventUpgradeOrder(u8* self) { return self + 0x11A84; }

u8* GetEventBarn(u8* self) { return self + 0x123D0; }

u8* GetEventMapItemRecords(u8* self) { return self + 0x27E58; }

u8* GetEventIncubator(u8* self) { return self + 0x124B4; }

u8* GetEventAnimalData(u8* self) { return self + 0x27E60; }

u8* GetEventAnimalSaleFlags(u8* self) { return self + 0x11A9C; }

u32 GetEventMoneyBalance(const void* self) { return Field<u32>(self, 4); }

u32 GetEventCarriedModel(const void* self) { return Field<u32>(self, 0x3EC); }

u8* GetEventFishingData(u8* self) { return self + 0x50; }

u8 IsEventFishingActive(const void* self) { return Field<u8>(self, 0x3F1); }

void SetEventCabinetRequest(void* self, u32 value) { Field<u32>(self, 0x24) = value; }

u32 GetEventCabinetRequest(const void* self) { return Field<u32>(self, 0x24); }

void SetEventNameSlot(void* self, u32 value) { Field<u32>(self, 0x1C) = value; }

u32 GetEventNameSlot(const void* self) { return Field<u32>(self, 0x1C); }

void SetNameEntryEventMode(void* self, u32 value) { Field<u32>(self, 0x20) = value; }

void SetEventChapterLoadBypass(void* self, u8 value) { Field<u8>(self, 0x56C) = value; }

u32 GetEventSceneMode(const void* self) { return Field<u32>(self, 0x68); }

u32 GetEventSceneId(const void* self) { return Field<u32>(self, 0x5C); }
#endif

u32 GetEventLinkRank(const void* self) { return Field<u32>(self, 0x60); }

u32 GetEventLinkResult(const void* self) { return Field<u32>(self, 0x5C); }

u8 IsEventLinkFinished(const void* self) { return Field<u8>(self, 0x58); }

#ifndef AWL_HOST
u8 IsRoomObjectAnimationFinished(const void* self) { return Field<u8>(self, 0xA4); }

u32 GetEventAnimalSex(const void* self) { return Field<u32>(self, 0xC); }

u32 GetEventAnimalVariant(const void* self) { return Field<u32>(self, 4); }

u32 GetEventAnimalKind(const void* self) { return Field<u32>(self, 0); }

u8 GetEventAffectionPoints(const void* self) { return Field<u8>(self, 0x1D); }

void SetEventActorAnimationCheck(void* self, u8 value) { Field<u8>(self, 0xF0) = value; }

void SetEventActorId(void* self, u32 value) { Field<u32>(self, 0xD0) = value; }

u32 GetEventActorId(const void* self) { return Field<u32>(self, 0xD0); }

u8* GetEventActorDirection(u8* self) { return self + 0x28; }

u8* GetEventActorPosition(u8* self) { return self + 0x1C; }
#endif

u8* GetEventMapChangePosition(const void* self) { return static_cast<u8*>(Field<void*>(self, 0)) + 8; }

#ifndef AWL_HOST
u32 GetEventCarriedActor(const void* self) { return Field<u32>(self, 0x148); }

u32 GetEventHeldItem(const void* self) { return Field<u32>(self, 0x144); }

u8 IsEventDiscStreamPlaying(const void* self) { return Field<u8>(self, 0x15C); }

u8* GetEventDiscStream(u8* self) { return self + 0x80; }

f32 GetEventCameraDistance(const void* self) { return Field<f32>(self, 0x28); }

void SetEventCameraFlags(void* self, u32 value) { Field<u32>(self, 0x38) = value; }

u32 GetEventFishingActor(const void* self) { return Field<u32>(self, 0xC); }

u32 GetEventMessageAnswer(const void* self) { return Field<u32>(self, 0x1C0); }

bool IsEventMessageFinished(const void* self) { return Field<u32>(self, 0x48) == 0; }

u32 GetBirdEggItemId(const void* self) { return Field<u32>(self, 0x128); }
#endif

} // extern "C"
