#include "game/Field.h"

extern "C" {

extern u32 gClock;
extern u32 gTasks;
extern u32 gWeather;
extern u32 roomActorsAlias;
extern u32 gMapSoundListener;
extern u32 gRoomObjects;
extern u32 gRuntimeState;
extern u32 gAnimalActors;
extern u32 gEraseManager;
extern u32 gScreenEffectsAlias;
extern u32 gEventManager;
extern u32 gDialogTask;
extern u32 gSaveGame;
extern u32 gSoundManager;
extern u32 gIconManager;
extern u32 gOrderManager;
extern u32 gMessageBank;
extern u32 gMapItemObjects;
extern u32 gCropField;
extern u32 gMapWorldAlias;
extern u32 gSceneController;
extern u32 gScreenProjection;
extern u32 gFieldView;
extern u32 gEffectManager;

u32 GetEventTriggerType(const void* self) { return Field<u32>(self, 0x4568); }

u32 EventMessageBank() { return gMessageBank; }

u32 EventTasks() { return gTasks; }

u32 EventRoomObjects() { return gRoomObjects; }

u32 EventIconManager() { return gIconManager; }

u32 EventEffectManager() { return gEffectManager; }

u32 EventWorld() { return gMapWorldAlias; }

u32 EventClock() { return gClock; }

u32 EventMapSoundListener() { return gMapSoundListener; }

u32 EventSound() { return gSoundManager; }

u32 EventWeather() { return gWeather; }

u32 EventEraseManager() { return gEraseManager; }

u32 EventScreenProjection() { return gScreenProjection; }

u32 EventFieldView() { return gFieldView; }

u32 EventScreenFade() { return gScreenEffectsAlias; }

u32 EventManagerInstance() { return gEventManager; }

u32 EventMessages() { return gDialogTask; }

u32 EventCropField() { return gCropField; }

u32 EventRoomActors() { return roomActorsAlias; }

u32 EventMapItemObjects() { return gMapItemObjects; }

u32 EventAnimalActors() { return gAnimalActors; }

u32 EventOrderManager() { return gOrderManager; }

u32 EventScenes() { return gSceneController; }

u32 EventRuntimeState() { return gRuntimeState; }

u32 EventSaveGame() { return gSaveGame; }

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

u32 GetEventLinkRank(const void* self) { return Field<u32>(self, 0x60); }

u32 GetEventLinkResult(const void* self) { return Field<u32>(self, 0x5C); }

u8 IsEventLinkFinished(const void* self) { return Field<u8>(self, 0x58); }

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

u8* GetEventMapChangePosition(const void* self) { return static_cast<u8*>(Field<void*>(self, 0)) + 8; }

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

} // extern "C"
