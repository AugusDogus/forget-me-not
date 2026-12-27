#include "game/ActorModel.h"
#include "game/Barn.h"
#include "game/Directions.h"
#include "game/Dvd.h"
#include "game/EventCommands.h"
#include "game/Field.h"
#include "game/Frame.h"
#include "game/GameTime.h"
#include "game/Item.h"
#include "game/MapCondition.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/ObjectBoxStorage.h"
#include "game/Room.h"
#include "game/RoomActors.h"
#include "game/Rucksack.h"
#include "game/Scene.h"
#include "game/ScreenFade.h"
#include "game/TaskCallbacks.inl"
#include "game/ToolRack.h"
#include "game/Virtual.h"

#ifndef AWL_HOST
struct ActorBit : PackedValue {
    virtual ~ActorBit();
    void operator=(bool value);
};

struct ActorMask : BitMask<9> {
    ActorBit operator[](u32 index);
};

struct EventState {
    CommandStack interpreter;
    u8 fieldStack[0x530 - sizeof(CommandStack)];
    s32 message;
    s32 reply;
    u8 field538[0x550 - 0x538];
    u8 view[0x59C - 0x550];
    u8 camera[0x620 - 0x59C];
    s32 pending;
    s32 parameter;
    u8 field628[0x658 - 0x628];
    ActorMask actorMask;
    bool soundLoaded;
    u8 field67D[3];
    u8 soundBuffer[0x4480 - 0x680];
};

#endif

#ifdef AWL_HOST
#include "game/EventCharacter.h"

static inline OrbitCamera* CommandCamera(EventState* event) { return &event->view; }
static inline ItemGroup59* ActorPlacement(void* actor) {
    return static_cast<Cast::Actor*>(actor);
}
#else
#define CommandCamera(event) ((event)->camera)
#define ActorPlacement(actor) ((actor) + 0x30)
#endif

#ifdef AWL_HOST
#include "game/LinkManager.h"
typedef LinkManager EventTask;
#else
struct EventTask : Task {
    EventTask();
    virtual ~EventTask();
    s32 BeginUpdate(u32 events);
    u8 data[0x6C - 0x4C];
};
#endif

struct RoomChange {
    s32 room;
    Vec position;
    Vec direction;
    u8 flag;
};

struct DoorMotion {
    f32 angle;
    f32 speed;
    u8 flag;
};

struct EventAction {
    EventAction(s32 actor, s32 mode, s32 action, uaddr arg, u32 value);
    s32 Send();

    s32 mode;
    s32 action;
    uaddr arg;
    u32 value;
    s32 actor;
    s32 field14;
    s32 field18;
    void* target;
    Vec position;
    f32 direction;

    virtual ~EventAction();
};

struct ItemMenuDraw : DrawTask {
    virtual ~ItemMenuDraw();
    virtual s32 Draw(u32);
};

struct QuantityMenuDraw : DrawTask {
    virtual ~QuantityMenuDraw();
    virtual s32 Draw(u32);
};

#ifdef AWL_HOST
#include "game/ItemMenu.h"
#include "game/QuantityMenu.h"
typedef PagedMenu ItemMenu;
#else
struct ItemMenu {
    u8 state[0x23C];
    ItemMenu();
    ~ItemMenu();
};

struct QuantityMenu {
    u8 state[0x19C];
    QuantityMenu();
    ~QuantityMenu();
};
#endif

struct EventPoint {
    s32 active;
    Vec position;
    Vec direction;
    f32 field1C;
};

static Vec north = axisNorth;
static Vec south = axisSouth;
static Vec west = axisWest;
static Vec east = axisEast;

#include "game/EventArguments.inl"

u32 eventReply;
u32 pendingMinutes;
u32 menuItemCount;
s32 headingDegrees;
EventTask* eventTask;

// Each menu and its draw task are constructed and registered for destruction at startup.
static ItemMenu itemMenu;
static ItemMenuDraw itemDraw;
static s32 menuItems[22];
static QuantityMenu quantityMenu;
static QuantityMenuDraw quantityDraw;

// Placement points used when restoring the two assigned animals.
#ifdef AWL_HOST
__attribute__((used))
#endif
static EventPoint firstPoint = {1, {169.995697f, 0.0f, 119.068901f}, unitZ, 0.0f};
#ifdef AWL_HOST
__attribute__((used))
#endif
static EventPoint secondPoint = {1, {167.845795f, 0.0f, 122.049896f}, unitZ, 0.0f};

extern "C" {
extern u8 showDialogueMoneyPanel;

s32 IntArg(const EventArgs*, u32);
f32 FloatArg(const EventArgs*, u32);
f32 PerFrame(f32);
void PushInt(EventState*, s32);
void PushUnsigned(EventState*, u32);
void PushFloat(EventState*, f32);
void PushBool(EventState*, bool);
void PushItem(EventState*, s32);
void PushAmount(EventState*, s32);
void PushEventTriggerType(EventState*, s32);
void PushActorId(EventState*, s32);
void PushActorRoom(EventState*, s32);
void PushAffectionPoints(EventState*, u8);
void PushAnimalType(EventState*, s32);
void PushAnimalSex(EventState*, s32);
void* EventSave();
GameTime* EventClock();
SceneController* EventScenes();
TaskManager* EventTasks();
MapWorld* EventWorld();
void* EventMessages();
void* EventSound();
u8* EventActor(EventState*, s32);
Vec* ActorPosition(void*);
Vec* ActorDirection(void*);
void SetEventMoneyPanelVisible(EventState*, s32);
u32 RandomEventIntegerInclusive(u32*, u32*);

void* EventRuntimeState();
void* EventOrderManager();
void* EventAnimalActors();
void* EventMapItemObjects();
RoomActors* EventRoomActors();
void* EventCropField();
void* EventManagerInstance();
ScreenFade* EventScreenFade();
void* EventFieldView();
void* EventMessageBank();
void SetEventChapterLoadBypass(void*, u8);
void TryDeliverOrderedAnimal(void*);
void TryDeliverDeferredAnimal(void*);
void FulfillBreedingOrder(void*);
void FulfillDeferredBreedingOrder(void*);
s32 GetDeliveredAnimalId(void*);
void* GetEventAnimalSaleFlags(void*);
void ClearAnimalOrderNotices(void*, s32);
s32 GetActorIdForAnimal(void*, s32);
bool IsCoopActorId(s32);
s32 HatchBirdActor(void*, s32);
s32 ResolveActorSlot(s32);
void* GetEventAnimalData(void*);
void* FindBirdRecordById(void*, s32, s32);
void* GetEventIncubator(void*);
void ResetEggIncubation(void*);
s32 GetBirdEggItemId(void*);
s32 FindMapDropActorId(void*, s32);
void* GetEventMapItemRecords(void*);
void* FindMapDropByStamp(void*, s32);
void ReleaseMapDropRecord(void*, void*);
void ClearBirdEggTimer(void*);
Barn* GetEventBarn(void*);
s32 SpawnCalfActor(void*, s32);
void SetCalfAreaActive(void*, s8);
void* FindCowRecordById(void*, s32);
void ResetCowAfterCalving(void*);
void RestoreRoomAnimalPlacements(s32);
void MoveAnimalToBarnStall(Barn*, s32);
s32 FindCalfId(void*);
void SetCalfFeedPending(void*, s8);
void AdvanceCowGrowthStage(void*);
void SetEventAnimalModelChanged(void*, s32, s8);
void* GetEventUpgradeOrder(void*);
void FinishFacilityUpgrade(void*);
void* GetEventDigRecord(void*);
void FinishReportSession(void*);
void UnlockReportResult(void*);
void SetResident4Bedtime(RoomActors*);
void ClearTreeFromPlot(void*, s32);
void SetSavedDogId(void*, s32);
void SetSavedCatId(void*, s32);
s32 ResolveEventActorId(s32);
ToolRack* GetEventToolRack(void*);
void StoreEventDialogueReply(u32);
bool StartEventMessage(void*, s32, s32, s32, void (*)(u32));
bool IsEventMessageFinished(void*);
s32 GetEventMessageAnswer(void*);
void SetDialogueArgument(void*, s32, s32);
void ResumeEventMessage(void*);
s32 GetEventTriggerType(void*);
s32 GetEventTriggerArgument(void*, s32);
void GetEventFadeColor(GXColor*, s32, u8);
s32 ResolveSavedNameIndex(s32);
void SetNameEntryEventMode(void*, s32);
s32 GetEventNameSlot(void*);
s32 GetEventSceneId(SceneController*);
void ResetAllEventItemModels(EventState*);
void RemoveTemporaryEventActors(EventState*);
void SetEventNameSlot(void*, s32);
s32 GetEventCabinetRequest(void*);
void SetEventCabinetRequest(void*, s32);
bool IsEventFishingActive(void*);
void* GetEventFishingData(void*);
void* GetEventFishingActor(void*);
void ApplyOrbitCameraState(void*, void*);
void ActivateCameraTask(void*, s32);
void SetEventCameraFlags(void*, s32);
f32 GetCharacterEyeHeight(s32);
void SetEventCameraEye(void*, Vec*);
void BindOrbitCameraTarget(void*, Vec*);
void SetEventCameraOffset(void*, Vec*);
void SetOrbitCameraCenter(void*, Vec*);
#ifndef AWL_HOST
void SetOrbitCameraDistance(void*, f32);
#endif
void SetOrbitCameraDistanceFromEye(void*, f32);
void SetOrbitCameraAngles(void*, f32, f32);
void SetOrbitCameraAnglesFromEye(void*, f32, f32);
bool MoveOrbitCameraEyeToward(void*, Vec*, f32);
bool MoveOrbitCameraCenterToward(void*, Vec*, f32);
f32 GetEventCameraDistance(void*);
#ifdef AWL_HOST
f64 CObjFabs(f64);
#else
f32 CObjFabs(f32);
#endif
void AdjustEventCameraDistance(void*, f32);
bool StepOrbitCameraPitch(void*, f32, f32);
bool StepOrbitCameraYaw(void*, f32, f32);
bool StepOrbitCameraPitchFromEye(void*, f32, f32);
bool StepOrbitCameraYawFromEye(void*, f32, f32);
void TranslateOrbitCameraVertically(void*, f32);
void StrafeOrbitCamera(void*, f32);
bool IsPagedItemMenuIdle(ItemMenu*);
void UpdatePagedItemMenu(ItemMenu*);
s32 GetPagedItemMenuSelection(ItemMenu*);
const char* GetMessageText(void*, s32, s32);
void SetDialogueString(void*, s32, const char*);
ObjectBoxStorage* GetEventFacilityInventory(void*);
ObjectBoxStorage* GetEventShelfStorage(void*);
Rucksack* GetEventRucksack(void*);
void* GetSavedEventFlags(void*);
u8 IsEventCompleted(void*, s32);
bool TestActiveEventFlag(void*, s32);
s32 CheckBarnOrderCapacity(s32);
u8 GetUnlockedRecordCount(ResidentSave*);
void TryOpenPagedItemMenu(ItemMenu*, u32, s32*, s32, s32, s32, f32, f32);
void TryOpenQuantityMenu(QuantityMenu*, s32, s32, s32, s32, f32, f32);
bool IsQuantityMenuIdle(QuantityMenu*);
void UpdateQuantityMenu(QuantityMenu*);
s32 GetQuantityMenuValue(QuantityMenu*);

void* EventScreenProjection();
void* EventEraseManager();
void* EventWeather();
void* EventMapSoundListener();
void OffsetScreenProjectionBounds(void*, f32, f32);
void SetEraseTargetCheck(void*, u32);
Vec* GetSavedActorPosition(void*, s32);
Vec* GetSavedActorDirection(void*, s32);
void SetWeatherImmediately(void*, s32);
bool IsEventSoundGroupLoaded(void*, u16);
void PopEventSoundGroup(void*);
void GetEventSoundGroupPath(void*, u16, char*);
s32 ReadEventDvdFile(DvdFile*, void*);
u8 LoadEventSoundGroup(void*, u16, void*);
#ifdef AWL_HOST
s32 PlaySoundEffect(void*, u16, u32*);
s32 PlaySoundSequence(void*, u16, u8, u32*);
s32 PlaySoundSequenceWithVolume(void*, u16, s32, u8, u32*);
s32 PlaySoundStream(void*, s32, s32, u32*, void**);
#else
u32 PlaySoundEffect(void*, u16, u32);
u32 PlaySoundSequence(void*, u16, u8, u32);
u32 PlaySoundSequenceWithVolume(void*, u16, s32, u8, u32);
u32 PlaySoundStream(void*, s32, u32, u32, u32);
#endif
bool RequestDiscStreamByIndex(void*, s32);
void* GetEventDiscStream(void*);
void SetDiscStreamVolume(void*, u8, s32);
void* FindEventSoundEffect(void*, s32);
void* FindEventSoundSequence(void*, s32);
void* FindEventStreamGroup(void*, s32);
bool StopEventSoundEffect(void*);
void StopSongSequence(void*);
bool StopStreamChannels(void*);
bool StopManagedDiscStream(void*);
bool IsEventEffectPlaying(void*);
bool IsEventSequenceValid(void*);
bool AreAllStreamChannelsNonIdle(void*);
bool IsEventDiscStreamPlaying(void*);
#ifdef AWL_HOST
void SetEventMasterVolume(void*, s32, s32);
#else
void SetEventMasterVolume(void*, u8, s32);
#endif
bool IsEventMasterVolumeFading(void*);
bool IsDiscStreamVolumeFading(void*);
void FadeMapSoundVolume(void*, f32, f32);
void SetEventSoundGroupVolume(void*, s32, u8, s32);
void AdvanceEventMinutes(EventState*, s32);
f32* SwapEventBounds(f32*, f32*);
void ConstructDialogueItem(const ItemInfo**, s32);
bool TestEventItemGroup(const ItemInfo**, s32);
ObjectBoxStorage* GetEventFoodStock(void*);
#ifdef AWL_HOST
BoxOwner* GetEventCropStorage(void*);
BoxOwner* GetEventDairyStorage(void*);
#else
Method3<4, 0x1C, bool, s32, s32, s32>* GetEventCropStorage(void*);
Method3<4, 0x1C, bool, s32, s32, s32>* GetEventDairyStorage(void*);
#endif

void* GetEventPlayerData(void*);
s32 GetEventHeldItem(void*);
s32 GetEventCarriedActor(void*);
u8* FindEventSceneActor(EventState*, s32);
void SetEventActorItemModel(void*, s32);
void SetEventActorAttachment(void*, s32, s32);
s32 ResetEventActorMovement(void*);
Vec* GetEventMapChangePosition(const MapChangePoint&);
Vec* CopyEventVector(Vec*, const Vec*);
void PlaceEventActor(void*, Vec*);
void ClearResidentLookTarget(RoomActors*, s32);
void SetEventActorHeading(void*, f32);
void DisableEventActor(void*);
bool IsEventActorInInitState(void*);
void EnableEventActor(void*);
bool AppendEventActorWaypoint(void*, Vec*);
void ClearEventActorPath(void*);
f32 GetEventActorHorizontalDistance(void*, Vec*);
bool CanStartEventActorMovement(void*);
void StartEventActorAtNormalSpeed(void*);
void StartEventActorPath(void*, f32);
void StartEventActorPathAtScaledSpeed(void*, f32);
void StartEventActorPathWithSpeedId(void*, s32);
u32 CountRemainingEventActorWaypoints(void*);
Vec* GetEventSceneActorPosition(EventState*, s32);
s32 GetSavedActorRoom(void*, s32);
f32 GetEventActorYaw(void*);
void StartEventActorTurn(void*, f32, f32);
f32 GetEventActorBearing(void*, Vec*);
bool IsEventActorTurnComplete(void*);
void PlayEventActorAction(void*, s32);
s32 GetEventActorId(void*);
void SetEventActorId(void*, s32);
void PlayEventActorAnimation(void*, s32);
void StartEventActorClip(void*, s32);
void OverrideEventActorMotion(void*, s32, u8);
void SetEventActorMotionDuration(void*, u32);
void SetEventActorMotionCycles(void*, s32);
bool IsEventActorActionFinished(void*);
void SetEventActorAnimationCheck(void*, u8);
void SetEventActorMotion(void*, s32);
void SetEventActorEyes(void*, s32);
void SetEventActorMouth(void*, s32);
f32 GetCharacterModelHeight(s32);
void* EventEffectManager();
void* EventIconManager();
void CreateWorldEffect(void*, s32, Vec*, Vec*, Vec*, Vec*, f32);
void CreateCurrentRoomObjectIcon(void*, s32, Vec*, s32, f32, f32);
void SetEventActorHeldItem(void*, s32);
void SetCarriedEventActor(void*, void*);
void SelectEventActorModelVariant(void*, s32);

s32 GetSavedOrderNoticeAnimalId(void*, s32);
s32 GetAnimalIdForSaleOrder(void*);
#ifdef AWL_HOST
s32 GetBreedingOrderAnimalId(void*, s32);
s32 GetBreedingEventAnimalId(void*, s32);
#else
s32 GetBreedingOrderAnimalId(void*, bool);
s32 GetBreedingEventAnimalId(void*, bool);
#endif
s32 FindFlaggedAnimalId(s32, s32, s32);
s32 GetEventSpouseId(void*);
void RemoveEventActor(EventState*, s32);
void ChangeResidentValue(ResidentSave*, s32, s32);
u32 ResidentProfileValue(const ResidentSave*, s32);
s32 SpouseIndex(s32);
void* GetSavedPartnerAffection(void*, s32);
void AdjustPartnerAffection(void*, s8);
u8 GetEventAffectionPoints(void*);
#ifdef AWL_HOST
u8 GetResidentScheduleIndex(const ResidentSave*);
#else
u32 GetResidentScheduleIndex(ResidentSave*);
#endif
void* FindAnimalRecord(void*, s32);
bool IsBarnActorId(s32);
s32 GetEventAnimalKind(void*);
s32 GetEventAnimalVariant(void*);
s32 GetEventAnimalSex(void*);
void* CreateEventBarnActor(EventState*, s32);
void* CreateEventCoopActor(EventState*, s32);
s32 GetAnimalIdForActor(void*, s32);
s32 SpawnLivestockActor(void*, s32);
s32 SpawnBirdActor(void*, s32, s32, s32, s32);
void* EventRoomObjects();
void* FindRoomObjectById(void*, s32);
bool TestEventRoomObjectFlag(void*, s32);
void SetEventRoomObjectFlag(void*, s32, u8);
#ifdef AWL_HOST
void SetRoomObjectAnimationRate(void*, f32, u8);
#else
void SetRoomObjectAnimationRate(void*, s32, f32);
#endif
bool IsRoomObjectAnimationFinished(void*);
void PlaceEventItemModel(EventState*, s32, s32, Vec*, f32);
void ResetEventItemModel(EventState*, s32);
void SetEventCounter(void*, s32, s32);
void ClearActiveEventFlag(void*, s32);
void SetActiveEventFlag(void*, s32);
s32 GetEventCounter(void*, s32);
void SetEventProperty(s32, s32, s32);
s32 GetEventProperty(s32, s32);
bool IsEventLinkFinished(EventTask*);
u32 GetEventLinkResult(EventTask*);
u32 GetEventLinkRank(EventTask*);
bool TestEventLinkCategory(EventTask*, s32);
void PrepareResidentDialogue(s32, s32);

s32 GetEventSceneMode(SceneController*);
ActorModel* GetEventCarriedModel(void*);
u8 IsResidentAction22Active(void*);
u8 IsResidentAction27Active(void*);
f32 ComputeDistanceSquareRoot(f32);
f32 EventAtan2(f32, f32);
f32 EventCos(f32);
f32 EventSin(f32);
u8 UsesLowInteractionCamera(s32, u32);
void SetEraseTargetActor(void*, s32);
extern s32 lbl_80349350;

s32 SelectResidentOpeningDialogue(s32, s32*, s32*);
s32 SelectResidentTimeGreeting(s32, s32*, s32*);
s32 SelectResidentConversation(s32, s32*, s32*);
void ResolveFirstDialogueReply(s32, s32, s32*, s32*);
void ResolveSecondDialogueReply(s32, s32, s32*, s32*);
void ResolveThirdDialogueReply(s32, s32, s32*, s32*);
s32 RunResidentDialogueLineAction(s32, s32, void*, void*);
s32 RunFirstDialogueReplyAction(s32, s32, void*, void*);
s32 RunSecondDialogueReplyAction(s32, s32, void*, void*);
s32 RunThirdDialogueReplyAction(s32, s32, void*, void*);
bool UpdateResidentDialogueAction(s32, s32, void*, void*);
#ifdef AWL_HOST
u8 HasHeldItemOrCarriedAnimal();
#else
s32 HasHeldItemOrCarriedAnimal();
#endif
s32 SelectChildGreeting(s32*, s32*);
s32 SelectChildShopOrGiftDialogue(s32*, s32*);
s32 SelectChildItemOrAnimalReaction(s32*, s32*);
s32 SelectChildAffinityDialogue(s32*, s32*);
s32 SelectChildConversationTopic(s32*, s32*);
void SelectFirstChildReply(s32, s32*, s32*);
void SelectSecondChildReply(s32, s32*, s32*);
void SelectThirdChildReply(s32, s32*, s32*);
s32 RunChildDialogueLineAction(s32, void*, void*);
s32 RunFirstChildReplyAction(s32, void*, void*);
s32 RunSecondChildReplyAction(s32, void*, void*);
s32 RunThirdChildReplyAction(s32, void*, void*);
bool UpdateEventItemHandoff(s32, void*, void*);
#ifdef AWL_HOST
u8 CanStartResidentLocationInteraction(s32);
#else
bool CanStartResidentLocationInteraction(s32);
#endif
void AdjustResidentAffinity(s32, s32);
s32 GetEventResidentAffinity(s32);
void* GetEventMoneyAccount(void*);
void AdjustEventMoneyBalance(void*, s32);
s32 GetEventMoneyBalance(void*);
void AssignDialogueItem(const ItemInfo**, s32);
s32 GetEventItemPrice(const ItemInfo**);
s32 GetDialogueItemPrice(const ItemInfo**);

void ClearGreetingAndLinkFlag(void*, s32);
void SetGreetingAndLinkFlag(void*, s32);
bool TestGreetingAndLinkFlag(void*, s32);
void SetDialogueNumber(void*, s32, s32);
void ResetManagedEventScript(void*);
void TryStartEventById(void*, s32, s32, s32);
void MarkEventCompleted(void*, s32);
bool CanStartResidentDialogue(RoomActors*, s32);
}

// These event tables precede the command literals in the read-only data pool.
static const u32 eventConstants[23] = {
    3, 2, 7, 3, 1, 2, 2, 3, 3, 2, 2, 2, 3, 3, 2, 3, 3, 7, 7, 1, 0, 0, 0,
};
const f32 radians = 0.017453292f;
const f32 degrees = 57.29578f;

// Script calls supply eight argument slots or pop them from the interpreter.
extern "C" s32 DispatchEventCommand(EventState* event, s32 command, const EventArgs* args) {
    EventArgs local;
    s32 turnDone;
    if (!args) {
#ifdef AWL_HOST
        ReadEventArgs(event, command, &local);
#else
        ReadEventArgs(&event->interpreter, command, &local);
#endif
        args = &local;
    }

    switch (command) {

    case 0:
        return 1;
    case 1:
        event->pending = IntArg(args, 0);
        event->parameter = IntArg(args, 1);
        return 1;
    case 2: {
        u32 low = IntArg(args, 0);
        u32 high = IntArg(args, 1);
        PushInt(event, RandomEventIntegerInclusive(&low, &high));
        break;
    }
    case 3: {
        s32 action = IntArg(args, 0);
        void* save = EventSave();
        void* state = EventRuntimeState();
        s32 id = IntArg(args, 1);
        s32 result = 0;
        switch (action) {
        case 0:
            SetEventChapterLoadBypass(EventRuntimeState(), 1);
            EventScenes()->Request(2, false);
            break;
        case 1: {
            void* animals = EventOrderManager();
            if (id == 0) {
                TryDeliverOrderedAnimal(animals);
            } else {
                TryDeliverDeferredAnimal(animals);
            }
            result = GetDeliveredAnimalId(animals);
            break;
        }
        case 2: {
            void* animals = EventOrderManager();
            if (id == 0) {
                FulfillBreedingOrder(animals);
            } else {
                FulfillDeferredBreedingOrder(animals);
            }
            break;
        }
        case 7: {
            ClearAnimalOrderNotices(GetEventAnimalSaleFlags(save), id);
            result = EventAction(GetActorIdForAnimal(EventAnimalActors(), id), 0, 0x28, 0, 0).Send();
            break;
        }
        case 5: {
            if (!IsCoopActorId(id)) {
                id = 0;
            }
            result = ResolveActorSlot(HatchBirdActor(EventAnimalActors(), id));
            void* animal = FindBirdRecordById(GetEventAnimalData(save), 1, id);
            if (!animal) {
                ResetEggIncubation(GetEventIncubator(save));
            } else {
                EventAction(FindMapDropActorId(EventMapItemObjects(), GetBirdEggItemId(animal)), 0, 0x28, 0, 0).Send();
                void* entries = GetEventMapItemRecords(EventSave());
                void* entry = FindMapDropByStamp(entries, GetBirdEggItemId(animal));
                if (entry) {
                    ReleaseMapDropRecord(entries, entry);
                }
                ClearBirdEggTimer(animal);
            }
            break;
        }
        case 4: {
            Barn* barn = GetEventBarn(save);
            result = ResolveActorSlot(SpawnCalfActor(EventAnimalActors(), id));
            SetCalfAreaActive(save, 1);
            ResetCowAfterCalving(FindCowRecordById(GetEventAnimalData(save), id));
            RestoreRoomAnimalPlacements(1);
            barn->SetEnabled(barn->Find(id), 0);
            break;
        }
        case 3: {
            Barn* barn = GetEventBarn(save);
            barn->SetEnabled(barn->Find(id), 1);
            RestoreRoomAnimalPlacements(7);
            MoveAnimalToBarnStall(barn, id);
            break;
        }
        case 6: {
            Barn* barn = GetEventBarn(save);
            id = FindCalfId(GetEventAnimalData(save));
            SetCalfAreaActive(save, 0);
            SetCalfFeedPending(save, 0);
            AdvanceCowGrowthStage(FindCowRecordById(GetEventAnimalData(save), id));
            SetEventAnimalModelChanged(state, id, 1);
            RestoreRoomAnimalPlacements(7);
            MoveAnimalToBarnStall(barn, id);
            break;
        }
        case 8:
            FinishFacilityUpgrade(GetEventUpgradeOrder(EventSave()));
            RestoreRoomAnimalPlacements(1);
            break;
        case 9:
            FinishReportSession(GetEventDigRecord(EventSave()));
            break;
        case 10:
            UnlockReportResult(GetEventDigRecord(EventSave()));
            break;
        case 11:
            SetResident4Bedtime(EventRoomActors());
            break;
        case 12:
            ClearTreeFromPlot(EventCropField(), id);
            break;
        case 13:
            SetSavedDogId(EventSave(), id);
            result = id;
            break;
        case 14:
            SetSavedCatId(EventSave(), id);
            result = id;
            break;
        case 15: {
            EventAction(ResolveEventActorId(id), 0, 0x25, 0, 0).Send();
            break;
        }
        case 16:
            GetEventToolRack(EventSave())->ClearUpgrades();
            break;
        }
        PushInt(event, result);
        break;
    }
    case 4: {
        s32 message = IntArg(args, 0);
        s32 reply = IntArg(args, 1);
        s32 actor = IntArg(args, 2);
        void* messages = EventMessages();
        s32 answer;
        if (event->message != message || event->reply != reply) {
            event->message = message;
            event->reply = reply;
            if (!StartEventMessage(messages, message, reply, actor, StoreEventDialogueReply)) {
                answer = -1;
            } else {
                answer = 0;
            }
        } else if (!IsEventMessageFinished(messages)) {
            answer = 0;
        } else {
            event->message = -1;
            event->reply = -1;
            answer = GetEventMessageAnswer(messages);
            if (answer != -1) {
                ++answer;
            }
        }
        PushInt(event, answer);
        break;
    }
    case 5: {
        s32 message = IntArg(args, 0);
        s32 reply = IntArg(args, 1);
        SetDialogueArgument(EventMessages(), message, reply);
        break;
    }
    case 6:
        PushUnsigned(event, eventReply);
        break;
    case 7:
        ResumeEventMessage(EventMessages());
        break;
    case 8:
        PushEventTriggerType(event, GetEventTriggerType(EventManagerInstance()));
        break;
    case 9: {
        s32 index = IntArg(args, 0);
        PushAmount(event, GetEventTriggerArgument(EventManagerInstance(), index));
        break;
    }
    case 10:
        PushFloat(event, GetFrameTime() / 1000.0f);
        break;
    case 11: {
        ScreenFade* fade = EventScreenFade();
        s32 color = IntArg(args, 0);
        f32 seconds = FloatArg(args, 1);
        GXColor from, to;
        GetEventFadeColor(&from, color, 0);
        GetEventFadeColor(&to, color, 255);
        fade->Start(from, to, seconds, true, false);
        break;
    }
    case 12: {
        ScreenFade* fade = EventScreenFade();
        s32 color = IntArg(args, 0);
        f32 seconds = FloatArg(args, 1);
        GXColor from, to;
        GetEventFadeColor(&from, color, 255);
        GetEventFadeColor(&to, color, 0);
        fade->Start(from, to, seconds, false, false);
        break;
    }
    case 13:
        PushBool(event, EventScreenFade()->IsFading());
        break;
    case 14: {
        void* state = EventRuntimeState();
        s32 next = ResolveSavedNameIndex(IntArg(args, 0));
        SetNameEntryEventMode(EventRuntimeState(), 1);
        s32 done;
        if (next == GetEventNameSlot(state)) {
            done = GetEventSceneId(EventScenes()) != 40;
        } else {
            ResetAllEventItemModels(event);
            RemoveTemporaryEventActors(event);
            SetEventNameSlot(EventRuntimeState(), next);
            EventScenes()->Request(40, false);
            done = 0;
        }
        PushInt(event, done);
        break;
    }
    case 15: {
        void* state = EventRuntimeState();
        s32 next = IntArg(args, 0);
        s32 done;
        if (next == GetEventCabinetRequest(state)) {
            done = GetEventSceneId(EventScenes()) != 24;
        } else {
            ResetAllEventItemModels(event);
            RemoveTemporaryEventActors(event);
            SetEventCabinetRequest(EventRuntimeState(), next);
            EventScenes()->Request(24, false);
            done = 0;
        }
        PushInt(event, done);
        break;
    }
    case 16:
        if (IsEventFishingActive(EventRuntimeState())) {
            ApplyOrbitCameraState(&event->view, GetEventFishingActor(GetEventFishingData(EventRuntimeState())));
        } else {
            ApplyOrbitCameraState(&event->view, EventFieldView());
        }
        ActivateCameraTask(&event->view, 3);
        break;
    case 17: {
        s32 mode = IntArg(args, 0);
        SetEventCameraFlags(CommandCamera(event), mode);
        break;
    }
    case 18: {
        s32 actor = IntArg(args, 0);
        Vec eye = {0, 0, 0};
        eye.y = GetCharacterEyeHeight(actor);
        PSVECAdd(&eye, ActorPosition(ActorPlacement(EventActor(event, actor))), &eye);
        SetEventCameraEye(CommandCamera(event), &eye);
        break;
    }
    case 19: {
        s32 actor = IntArg(args, 0);
        Vec offset = {0, 0, 0};
        offset.y = GetCharacterEyeHeight(actor);
        BindOrbitCameraTarget(CommandCamera(event), ActorPosition(ActorPlacement(EventActor(event, actor))));
        SetEventCameraOffset(CommandCamera(event), &offset);
        break;
    }
    case 20: {
        Vec value = (Vec){FloatArg(args, 0), FloatArg(args, 1), FloatArg(args, 2)};
        SetEventCameraEye(CommandCamera(event), &value);
        break;
    }
    case 21: {
        Vec value = (Vec){FloatArg(args, 0), FloatArg(args, 1), FloatArg(args, 2)};
        SetOrbitCameraCenter(CommandCamera(event), &value);
        break;
    }
    case 22:
        SetOrbitCameraDistance(CommandCamera(event), FloatArg(args, 0));
        break;
    case 23:
        SetOrbitCameraDistanceFromEye(CommandCamera(event), FloatArg(args, 0));
        break;
    case 24: {
        f32 angle = radians * FloatArg(args, 0);
        f32 pitch = radians * FloatArg(args, 1);
        SetOrbitCameraAngles(CommandCamera(event), angle, pitch);
        break;
    }
    case 25: {
        f32 angle = radians * FloatArg(args, 0);
        f32 pitch = radians * FloatArg(args, 1);
        SetOrbitCameraAnglesFromEye(CommandCamera(event), angle, pitch);
        break;
    }
    case 26: {
        Vec value = (Vec){FloatArg(args, 0), FloatArg(args, 1), FloatArg(args, 2)};
        f32 step = PerFrame(FloatArg(args, 3));
        PushBool(event, MoveOrbitCameraEyeToward(CommandCamera(event), &value, step));
        break;
    }
    case 27: {
        s32 actor = IntArg(args, 0);
        f32 step = PerFrame(FloatArg(args, 1));
        Vec offset = {0, 0, 0};
        offset.y = GetCharacterEyeHeight(actor);
        Vec target;
        PSVECAdd(ActorPosition(ActorPlacement(EventActor(event, actor))), &offset, &target);
        bool done = MoveOrbitCameraCenterToward(CommandCamera(event), &target, step);
        if (done) {
            BindOrbitCameraTarget(CommandCamera(event), ActorPosition(ActorPlacement(EventActor(event, actor))));
            SetEventCameraOffset(CommandCamera(event), &offset);
        }
        PushBool(event, done);
        break;
    }
    case 28: {
        Vec value = (Vec){FloatArg(args, 0), FloatArg(args, 1), FloatArg(args, 2)};
        f32 step = PerFrame(FloatArg(args, 3));
        PushBool(event, MoveOrbitCameraCenterToward(CommandCamera(event), &value, step));
        break;
    }
    case 29: {
        f32 target = FloatArg(args, 0);
        f32 step = PerFrame(FloatArg(args, 1));
        bool done = false;
        f32 current = GetEventCameraDistance(CommandCamera(event));
        if (0.0f == step) {
            SetOrbitCameraDistance(CommandCamera(event), current);
            done = true;
        } else {
            f32 change;
            if (CObjFabs(current - target) <= step) {
                change = current - f32(target);
                done = true;
            } else if (current < target) {
                change = step;
            } else {
                change = -step;
            }
            AdjustEventCameraDistance(CommandCamera(event), change);
        }
        PushBool(event, done);
        break;
    }
    case 30: {
        f32 angle = radians * FloatArg(args, 0);
        f32 step = PerFrame(radians * FloatArg(args, 1));
        bool done = StepOrbitCameraPitch(CommandCamera(event), angle, step);
        PushBool(event, done);
        break;
    }
    case 31: {
        f32 angle = radians * FloatArg(args, 0);
        f32 step = PerFrame(radians * FloatArg(args, 1));
        bool done = StepOrbitCameraYaw(CommandCamera(event), angle, step);
        PushBool(event, done);
        break;
    }
    case 32: {
        f32 angle = radians * FloatArg(args, 0);
        f32 step = PerFrame(radians * FloatArg(args, 1));
        bool done = StepOrbitCameraPitchFromEye(CommandCamera(event), angle, step);
        PushBool(event, done);
        break;
    }
    case 33: {
        f32 angle = radians * FloatArg(args, 0);
        f32 step = PerFrame(radians * FloatArg(args, 1));
        bool done = StepOrbitCameraYawFromEye(CommandCamera(event), angle, step);
        PushBool(event, done);
        break;
    }
    case 34:
        TranslateOrbitCameraVertically(CommandCamera(event), PerFrame(FloatArg(args, 0)));
        break;
    case 35:
        StrafeOrbitCamera(CommandCamera(event), PerFrame(FloatArg(args, 0)));
        break;
    case 39: {
        f32 x = FloatArg(args, 0);
        f32 y = FloatArg(args, 1);
        OffsetScreenProjectionBounds(EventScreenProjection(), x, y);
        break;
    }
    case 40: {
        s32 enabled = (bool)IntArg(args, 0);
        SetEraseTargetCheck(EventEraseManager(), enabled);
        break;
    }
    case 44: {
        s32 room = IntArg(args, 0);
        SceneController* scenes = EventScenes();
        void* save = EventSave();
        switch (room) {
        case -1:
        case 0:
        case 1:
        case 2:
        case 82:
            scenes->Request(4, false);
            break;
        default:
            scenes->Request(6, room, false);
            break;
        }
        RoomChange change = {room, *GetSavedActorPosition(save, 0), *GetSavedActorDirection(save, 0), false};
        EventAction(1, 0, 0x1F, reinterpret_cast<uaddr>(&change), 0).Send();
        ResetAllEventItemModels(event);
        RemoveTemporaryEventActors(event);
        break;
    }
    case 45: {
        s32 door = IntArg(args, 0);
        f32 angle = radians * FloatArg(args, 1);
        f32 speed = FloatArg(args, 2);
        u8 flag = IntArg(args, 3) != 0;
        const DoorMotion& motion = (DoorMotion){angle, speed, flag};
        s32 response = EventAction(MapChangePoint(door).ObjectId(), 0, 0x2E, reinterpret_cast<uaddr>(&motion), 0).Send();
        PushBool(event, response != 3);
        break;
    }
    case 46: {
        s32 weather = IntArg(args, 0);
        SetWeatherImmediately(EventWeather(), weather);
        break;
    }
    case 47: {
        u16 id = IntArg(args, 0);
        void* sound = EventSound();
        if (IsEventSoundGroupLoaded(sound, id)) {
            PushBool(event, true);
        } else {
            if (event->soundLoaded) {
                event->soundLoaded = false;
                PopEventSoundGroup(sound);
            }
            char name[128];
            GetEventSoundGroupPath(sound, id, name);
            DvdFile file(name, 2);
            s32 result;
#ifdef AWL_HOST
            if (file.IsOpen() && file.Size() <= sizeof(event->soundBuffer) &&
                ReadEventDvdFile(&file, event->soundBuffer) >= 0) {
#else
            if (ReadEventDvdFile(&file, event->soundBuffer) >= 0) {
#endif
                event->soundLoaded = true;
                result = LoadEventSoundGroup(sound, id, event->soundBuffer);
            } else {
                result = 0;
            }
            PushInt(event, result);
        }
        break;
    }
    case 48: {
        void* sound = EventSound();
        u16 id = IntArg(args, 0);
        PushUnsigned(event, PlaySoundEffect(sound, id, 0));
        break;
    }
    case 49: {
        void* sound = EventSound();
        u16 id = IntArg(args, 0);
        PushUnsigned(event, PlaySoundSequence(sound, id, 127, 0));
        break;
    }
    case 50: {
        void* sound = EventSound();
        u16 id = IntArg(args, 0);
        s32 value = IntArg(args, 1);
        PushUnsigned(event, PlaySoundSequenceWithVolume(sound, id, value, 127, 0));
        break;
    }
    case 51: {
        void* sound = EventSound();
        s32 id = IntArg(args, 0);
        PushUnsigned(event, PlaySoundStream(sound, id, 0x8000, 0, 0));
        break;
    }
    case 52: {
        void* sound = EventSound();
        s32 id = IntArg(args, 0);
        if (RequestDiscStreamByIndex(sound, id)) {
            SetDiscStreamVolume(GetEventDiscStream(sound), 255, 200);
        }
        PushBool(event, true);
        break;
    }
    case 53: {
        void* sound = EventSound();
        s32 id = IntArg(args, 0);
        void* effect = FindEventSoundEffect(sound, id);
        if (effect) {
            PushBool(event, StopEventSoundEffect(effect));
        } else {
            PushBool(event, true);
        }
        break;
    }
    case 54: {
        void* sound = EventSound();
        s32 id = IntArg(args, 0);
        void* sequence = FindEventSoundSequence(sound, id);
        if (sequence) {
            StopSongSequence(sequence);
        }
        PushBool(event, true);
        break;
    }
    case 55: {
        void* sound = EventSound();
        s32 id = IntArg(args, 0);
        void* channel = FindEventStreamGroup(sound, id);
        if (channel) {
            PushBool(event, StopStreamChannels(channel));
        } else {
            PushBool(event, true);
        }
        break;
    }
    case 56:
        PushBool(event, StopManagedDiscStream(EventSound()));
        break;
    case 57: {
        void* sound = EventSound();
        s32 id = IntArg(args, 0);
        void* effect = FindEventSoundEffect(sound, id);
        if (!effect) {
            PushBool(event, false);
        } else {
            PushBool(event, IsEventEffectPlaying(effect));
        }
        break;
    }
    case 58: {
        void* sound = EventSound();
        s32 id = IntArg(args, 0);
        void* sequence = FindEventSoundSequence(sound, id);
        if (!sequence) {
            PushBool(event, false);
        } else {
            PushBool(event, IsEventSequenceValid(sequence));
        }
        break;
    }
    case 59: {
        void* sound = EventSound();
        s32 id = IntArg(args, 0);
        void* channel = FindEventStreamGroup(sound, id);
        if (!channel) {
            PushBool(event, false);
        } else {
            PushBool(event, AreAllStreamChannelsNonIdle(channel));
        }
        break;
    }
    case 60:
        PushBool(event, IsEventDiscStreamPlaying(EventSound()));
        break;
    case 61: {
        s32 volume = IntArg(args, 0);
        f32 ms = 1000.0f * FloatArg(args, 1);
        if (volume > 127) {
            volume = 127;
        }
        if (ms > 65535.0f) {
            ms = 65535.0f;
        }
        if (ms < 0.0f) {
            ms = 0.0f;
        }
        SetEventMasterVolume(EventSound(), volume, ms);
        break;
    }
    case 62:
        PushBool(event, IsEventMasterVolumeFading(EventSound()));
        break;
    case 63: {
        s32 volume = IntArg(args, 0);
        f32 ms = 1000.0f * FloatArg(args, 1);
        if (volume > 127) {
            volume = 127;
        }
        if (ms > 65535.0f) {
            ms = 65535.0f;
        }
        if (ms < 0.0f) {
            ms = 0.0f;
        }
        SetDiscStreamVolume(GetEventDiscStream(EventSound()), volume, ms);
        break;
    }
    case 64:
        PushBool(event, IsDiscStreamVolumeFading(GetEventDiscStream(EventSound())));
        break;
    case 65: {
        s32 channel = IntArg(args, 0);
        s32 volume = IntArg(args, 1);
        f32 ms = 1000.0f * FloatArg(args, 2);
        if (volume > 127) {
            volume = 127;
        }
        if (ms > 65535.0f) {
            ms = 65535.0f;
        }
        if (ms < 0.0f) {
            ms = 0.0f;
        }
        switch (channel) {
        case 0:
        case 1:
            FadeMapSoundVolume(EventMapSoundListener(), volume / 127.0f, ms / 1000.0f);
            break;
        default:
            SetEventSoundGroupVolume(EventSound(), channel, volume, ms);
            break;
        }
        break;
    }
    case 67: {
        GameTime* time = EventClock();
        s32 hour = IntArg(args, 0);
        s32 minute = IntArg(args, 1);
        AdvanceEventMinutes(event, minute + (hour - time->Hour()) * 60 - time->Minute());
        break;
    }
    case 68: {
        s32 hours = IntArg(args, 0);
        s32 minutes = IntArg(args, 1);
        AdvanceEventMinutes(event, minutes + hours * 60);
        break;
    }
    case 69: {
        GameTime* time = EventClock();
        s32 season = IntArg(args, 0);
        s32 day = IntArg(args, 1);
        time->Set(time->Chapter(), time->YearInChapter(), season, day, time->Hour(), time->Minute(), time->Second());
        break;
    }
    case 70:
        PushUnsigned(event, EventClock()->Chapter());
        break;
    case 71:
        PushUnsigned(event, EventClock()->YearInChapter());
        break;
    case 72:
        PushUnsigned(event, EventClock()->Season());
        break;
    case 73:
        PushUnsigned(event, EventClock()->Day());
        break;
    case 74:
        PushUnsigned(event, EventClock()->Hour());
        break;
    case 75:
        PushUnsigned(event, EventClock()->Minute());
        break;
    case 76:
        PushUnsigned(event, EventClock()->Second());
        break;
    case 77: {
        f32 x = FloatArg(args, 0);
        f32 z = FloatArg(args, 1);
        f32 minX = FloatArg(args, 2);
        f32 minZ = FloatArg(args, 3);
        f32 maxX = FloatArg(args, 4);
        f32 maxZ = FloatArg(args, 5);
        if (minX > maxX) {
            SwapEventBounds(&minX, &maxX);
        }
        if (minZ > maxZ) {
            SwapEventBounds(&minZ, &maxZ);
        }
        s32 inside;
        if (minX <= x && x <= maxX && minZ <= z && z <= maxZ) {
            inside = 1;
        } else {
            inside = 0;
        }
        PushInt(event, inside);
        break;
    }
    case 78: {
        Vec center = (Vec){FloatArg(args, 0), 0, FloatArg(args, 1)};
        Vec point = (Vec){FloatArg(args, 2), 0, FloatArg(args, 3)};
        f32 radius = FloatArg(args, 4);
        PushInt(event, PSVECDistance(&center, &point) <= radius);
        break;
    }
    case 79: {
        s32 item = IntArg(args, 0);
        const ItemInfo* info;
        ConstructDialogueItem(&info, item);
        void* save = EventSave();
        s32 success = 1;
        if (TestEventItemGroup(&info, 1)) {
            success = GetEventFoodStock(save)->Change(item, 1, -1);
        } else if (TestEventItemGroup(&info, 2)) {
            success = GetEventShelfStorage(save)->Change(item, 1, -1);
        } else if (TestEventItemGroup(&info, 3)) {
#ifdef AWL_HOST
            success = GetEventCropStorage(save)->Change(item, 1, -1);
        } else if (TestEventItemGroup(&info, 4)) {
            success = GetEventDairyStorage(save)->Change(item, 1, -1);
#else
            success = GetEventCropStorage(save)->Invoke(item, 1, -1);
        } else if (TestEventItemGroup(&info, 4)) {
            success = GetEventDairyStorage(save)->Invoke(item, 1, -1);
#endif
        } else if (TestEventItemGroup(&info, 5)) {
            GetEventToolRack(save)->ActivateItem(item);
        } else if (TestEventItemGroup(&info, 6)) {
            success = GetEventShelfStorage(save)->Change(item, 1, -1);
        }
        PushInt(event, success);
        break;
    }
    case 80: {
        s32 item = IntArg(args, 0);
        EventAction(1, 0, 0x1D, 1, item).Send();
        PushInt(event, 0);
        break;
    }
    case 81:
        PushItem(event, GetEventHeldItem(GetEventPlayerData(EventSave())));
        break;
    case 82:
        PushActorId(event, ResolveActorSlot(GetEventCarriedActor(GetEventPlayerData(EventSave()))));
        break;
    case 83: {
        s32 item = IntArg(args, 0);
        PushAmount(event, GetEventRucksack(EventSave())->Quantity(item));
        break;
    }
    case 84:
        PushInt(event, 0);
        break;
    case 85: {
        // This box has 330 slots. An empty box ends with a read of NoItem.
        ObjectBoxStorage* box = GetEventFoodStock(EventSave());
        s32 item, quantity;
        for (u32 slot = 0; slot < box->Capacity(); ++slot) {
            box->Read(&item, &quantity, slot);
            if (item != NoItem) {
                box->Change(item, -1, -1);
                break;
            }
        }
        PushItem(event, item);
        break;
    }
    case 86: {
        void* player = GetEventPlayerData(EventSave());
        u8* actor = FindEventSceneActor(event, 0);
        if (GetEventHeldItem(player)) {
            EventAction(1, 0, 0x1E, 1, 0).Send();
        }
        if (GetEventCarriedActor(player)) {
            EventAction(1, 0, 0x32, 0, 0).Send();
        }
        if (actor) {
            SetEventActorItemModel(actor, 0);
            SetEventActorAttachment(actor, 0, 0);
            ResetEventActorMovement(actor);
        }
        break;
    }
    case 87: {
        s32 id = IntArg(args, 0);
        s32 point = IntArg(args, 1);
        MapChangePoint door(point);
        Vec position;
        CopyEventVector(&position, GetEventMapChangePosition(MapChangePoint(point)));
        position.y = EventWorld()->GroundHeight(&position);
        PlaceEventActor(EventActor(event, id), &position);
        break;
    }
    case 88: {
        s32 id = IntArg(args, 0);
        Vec position = (Vec){FloatArg(args, 1), 0, FloatArg(args, 2)};
        u8* actor = EventActor(event, id);
        position.y = EventWorld()->GroundHeight(&position);
        PlaceEventActor(actor, &position);
        ClearResidentLookTarget(EventRoomActors(), id);
        break;
    }
    case 89: {
        s32 id = IntArg(args, 0);
        f32 angle = radians * FloatArg(args, 1);
        SetEventActorHeading(EventActor(event, id), angle);
        break;
    }
    case 90: {
        s32 id = IntArg(args, 0);
        u8* actor;
        s32 first, end;
        u8 enabled = IntArg(args, 1) != 0;
        if (id == 74) {
            first = 0;
            end = 65;
        } else {
            first = id;
            end = id + 1;
        }
        for (s32 i = first; i < end; ++i) {
#ifdef AWL_HOST
            event->hidden[i].value = !enabled;
#else
            event->actorMask[i] = !enabled;
#endif
            actor = FindEventSceneActor(event, i);
            if (actor) {
                if (!enabled) {
                    DisableEventActor(actor);
                } else if (IsEventActorInInitState(actor)) {
                    EnableEventActor(actor);
                }
            }
        }
        PushBool(event, true);
        break;
    }
    case 91: {
        s32 id = IntArg(args, 0);
        Vec target = (Vec){FloatArg(args, 1), 0, FloatArg(args, 2)};
        EventWorld();
        PushInt(event, AppendEventActorWaypoint(EventActor(event, id), &target));
        break;
    }
    case 92: {
        s32 id = IntArg(args, 0);
        ClearEventActorPath(EventActor(event, id));
        break;
    }
    case 96: {
        s32 id = IntArg(args, 0);
        Vec target = (Vec){FloatArg(args, 1), 0, FloatArg(args, 2)};
        u8* actor = EventActor(event, id);
        EventWorld();
        s32 done;
        if (0.0f == GetEventActorHorizontalDistance(actor, &target)) {
            done = 1;
        } else {
            if (CanStartEventActorMovement(actor)) {
                ClearEventActorPath(actor);
                AppendEventActorWaypoint(actor, &target);
                StartEventActorAtNormalSpeed(actor);
            }
            done = 0;
        }
        PushInt(event, done);
        break;
    }
    case 97: {
        s32 id = IntArg(args, 0);
        Vec target = (Vec){FloatArg(args, 1), 0, FloatArg(args, 2)};
        f32 speed = FloatArg(args, 3);
        u8* actor = EventActor(event, id);
        EventWorld();
        s32 done;
        if (0.0f == GetEventActorHorizontalDistance(actor, &target)) {
            done = 1;
        } else {
            if (CanStartEventActorMovement(actor)) {
                ClearEventActorPath(actor);
                AppendEventActorWaypoint(actor, &target);
                StartEventActorPath(actor, speed);
            }
            done = 0;
        }
        PushInt(event, done);
        break;
    }
    case 98: {
        s32 id = IntArg(args, 0);
        Vec target = (Vec){FloatArg(args, 1), 0, FloatArg(args, 2)};
        f32 speed = FloatArg(args, 3);
        u8* actor = EventActor(event, id);
        EventWorld();
        s32 done;
        if (0.0f == GetEventActorHorizontalDistance(actor, &target)) {
            done = 1;
        } else {
            if (CanStartEventActorMovement(actor)) {
                ClearEventActorPath(actor);
                AppendEventActorWaypoint(actor, &target);
                StartEventActorPathAtScaledSpeed(actor, speed);
            }
            done = 0;
        }
        PushInt(event, done);
        break;
    }
    case 99: {
        s32 id = IntArg(args, 0);
        Vec target = (Vec){FloatArg(args, 1), 0, FloatArg(args, 2)};
        s32 mode = IntArg(args, 3);
        u8* actor = EventActor(event, id);
        EventWorld();
        s32 done;
        if (0.0f == GetEventActorHorizontalDistance(actor, &target)) {
            done = 1;
        } else {
            if (CanStartEventActorMovement(actor)) {
                ClearEventActorPath(actor);
                AppendEventActorWaypoint(actor, &target);
                StartEventActorPathWithSpeedId(actor, mode);
            }
            done = 0;
        }
        PushInt(event, done);
        break;
    }
    case 93: {
        s32 id = IntArg(args, 0);
        u8* actor = EventActor(event, id);
        StartEventActorAtNormalSpeed(actor);
        PushUnsigned(event, CountRemainingEventActorWaypoints(actor));
        break;
    }
    case 94: {
        s32 id = IntArg(args, 0);
        f32 speed = FloatArg(args, 1);
        u8* actor = EventActor(event, id);
        StartEventActorPathAtScaledSpeed(actor, speed);
        PushUnsigned(event, CountRemainingEventActorWaypoints(actor));
        break;
    }
    case 95: {
        s32 id = IntArg(args, 0);
        s32 mode = IntArg(args, 1);
        u8* actor = EventActor(event, id);
        StartEventActorPathWithSpeedId(actor, mode);
        PushUnsigned(event, CountRemainingEventActorWaypoints(actor));
        break;
    }
    case 100: {
        s32 id = IntArg(args, 0);
        f32 value = GetEventSceneActorPosition(event, id)->x;
        PushFloat(event, value);
        break;
    }
    case 101: {
        s32 id = IntArg(args, 0);
        f32 value = GetEventSceneActorPosition(event, id)->y;
        PushFloat(event, value);
        break;
    }
    case 102: {
        s32 id = IntArg(args, 0);
        f32 value = GetEventSceneActorPosition(event, id)->z;
        PushFloat(event, value);
        break;
    }
    case 103: {
        s32 id = IntArg(args, 0);
        PushActorRoom(event, GetSavedActorRoom(EventSave(), id));
        break;
    }
    case 104: {
        s32 id = IntArg(args, 0);
        f32 angle = radians * FloatArg(args, 1);
        f32 step = PerFrame(radians * FloatArg(args, 3));
        u8* actor = EventActor(event, id);
        if (angle == GetEventActorYaw(actor)) {
            turnDone = 1;
        } else {
            turnDone = 0;
            if (CanStartEventActorMovement(actor)) {
                StartEventActorTurn(actor, angle, step);
            }
        }
        PushInt(event, turnDone);
        break;
    }
    case 105: {
        s32 id = IntArg(args, 0);
        s32 targetId = IntArg(args, 1);
        f32 step = PerFrame(radians * FloatArg(args, 3));
        u8* actor = EventActor(event, id);
        u8* target = EventActor(event, targetId);
        f32 angle = GetEventActorBearing(actor, ActorPosition(ActorPlacement(target)));
        if (0.0f == step) {
            SetEventActorHeading(actor, angle);
            turnDone = 1;
        } else if (angle == GetEventActorYaw(actor)) {
            turnDone = 1;
        } else {
            turnDone = 0;
            if (CanStartEventActorMovement(actor)) {
                Vec delta;
                PSVECSubtract(ActorPosition(ActorPlacement(target)), ActorPosition(ActorPlacement(actor)), &delta);
                PSVECCrossProduct(ActorDirection(ActorPlacement(actor)), &delta, &delta);
                if ((delta.y > 0.0f && step < 0.0f) || (delta.y < 0.0f && step > 0.0f)) {
                    step *= -1.0f;
                }
                StartEventActorTurn(actor, angle, step);
                turnDone = IsEventActorTurnComplete(actor);
            }
        }
        PushInt(event, turnDone);
        break;
    }
    case 106: {
        s32 id = IntArg(args, 0);
        s32 action = IntArg(args, 1);
        PlayEventActorAction(EventActor(event, id), action);
        break;
    }
    case 107: {
        s32 id = IntArg(args, 0);
        s32 action = IntArg(args, 1);
        s32 requested = id;
        switch (id) {
        case 69:
        case 70:
            id = 38;
            break;
        }
        u8* actor = EventActor(event, id);
        id = GetEventActorId(actor);
        SetEventActorId(actor, requested);
        PlayEventActorAnimation(actor, action);
        SetEventActorId(actor, id);
        break;
    }
    case 108: {
        s32 id = IntArg(args, 0);
        s32 action = IntArg(args, 1);
        StartEventActorClip(EventActor(event, id), action);
        break;
    }
    case 109: {
        s32 id = IntArg(args, 0);
        s32 action = IntArg(args, 1);
        u8 flag = (bool)IntArg(args, 2);
        OverrideEventActorMotion(EventActor(event, id), action, flag);
        break;
    }
    case 110: {
        s32 id = IntArg(args, 0);
        SetEventActorMotionDuration(EventActor(event, id), 1000.0f * FloatArg(args, 1));
        break;
    }
    case 111: {
        s32 id = IntArg(args, 0);
        s32 action = IntArg(args, 1);
        SetEventActorMotionCycles(EventActor(event, id), action);
        break;
    }
    case 112: {
        s32 id = IntArg(args, 0);
        PushBool(event, IsEventActorActionFinished(EventActor(event, id)));
        break;
    }
    case 113: {
        s32 id = IntArg(args, 0);
        u8 flag = (bool)IntArg(args, 1);
        SetEventActorAnimationCheck(EventActor(event, id), flag);
        break;
    }
    case 114:
        SetEventActorMotion(EventActor(event, IntArg(args, 0)), IntArg(args, 1));
        PushBool(event, true);
        break;
    case 115: {
        s32 id = IntArg(args, 0);
        s32 value = IntArg(args, 1);
        SetEventActorEyes(EventActor(event, id), value);
        break;
    }
    case 116: {
        s32 id = IntArg(args, 0);
        s32 value = IntArg(args, 1);
        SetEventActorMouth(EventActor(event, id), value);
        break;
    }
    case 117: {
        s32 id = IntArg(args, 0);
        s32 effect = IntArg(args, 1);
        f32 scale = FloatArg(args, 2);
        Vec offset = {0, 0, 0};
        offset.y = GetCharacterModelHeight(id);
        CreateWorldEffect(EventEffectManager(), effect, ActorPosition(ActorPlacement(EventActor(event, id))),
                    ActorDirection(ActorPlacement(EventActor(event, id))), &offset, 0, scale);
        break;
    }
    case 118: {
        s32 id = IntArg(args, 0);
        s32 effect = IntArg(args, 1);
        f32 scale = FloatArg(args, 2);
        f32 height = GetCharacterModelHeight(id);
        CreateCurrentRoomObjectIcon(EventIconManager(), effect, GetEventSceneActorPosition(event, id), 1, height, scale);
        break;
    }
    case 119: {
        s32 id = IntArg(args, 0);
        s32 effect = IntArg(args, 1);
        f32 scale = FloatArg(args, 2);
        f32 height = FloatArg(args, 3);
        CreateCurrentRoomObjectIcon(EventIconManager(), effect, GetEventSceneActorPosition(event, id), 1, height, scale);
        break;
    }
    case 120: {
        s32 id = IntArg(args, 0);
        s32 value = IntArg(args, 1);
        SetEventActorHeldItem(EventActor(event, id), value);
        break;
    }
    case 121: {
        s32 id = IntArg(args, 0);
        s32 otherId = IntArg(args, 1);
        SetCarriedEventActor(EventActor(event, id), EventActor(event, otherId));
        break;
    }
    case 122: {
        s32 id = IntArg(args, 0);
        s32 value = IntArg(args, 1);
        SelectEventActorModelVariant(EventActor(event, id), value);
        break;
    }
    case 123: {
        s32 id = IntArg(args, 0);
        ClearResidentLookTarget(EventRoomActors(), id);
        break;
    }
    case 124: {
        s32 selection = IntArg(args, 0);
        void* animals = EventOrderManager();
        s32 id;
        switch (selection) {
        case 0:
            id = GetSavedOrderNoticeAnimalId(animals, 0);
            break;
        case 1:
            id = GetSavedOrderNoticeAnimalId(animals, 1);
            break;
        case 2:
            id = GetSavedOrderNoticeAnimalId(animals, 2);
            break;
        case 3:
            id = GetSavedOrderNoticeAnimalId(animals, 3);
            break;
        case 4:
            id = GetAnimalIdForSaleOrder(animals);
            break;
        case 5:
            id = GetBreedingOrderAnimalId(animals, true);
            break;
        case 6:
            id = GetBreedingOrderAnimalId(animals, false);
            break;
        case 7:
            id = GetBreedingEventAnimalId(animals, true);
            break;
        case 8:
            id = GetBreedingEventAnimalId(animals, false);
            break;
        case 9:
            id = GetDeliveredAnimalId(animals);
            break;
        case 10:
            id = FindFlaggedAnimalId(4, 19, 49);
            break;
        case 11:
            id = FindFlaggedAnimalId(20, 27, 49);
            break;
        case 13:
            id = FindFlaggedAnimalId(28, 35, 57);
            break;
        case 12:
            id = FindFlaggedAnimalId(45, 52, 49);
            if (id == -1) {
                id = FindFlaggedAnimalId(37, 44, 49);
            }
            break;
        case 14:
            id = GetEventSpouseId(EventSave());
            break;
        default:
            id = -1;
            break;
        }
        PushActorId(event, id);
        break;
    }
    case 125: {
        s32 id = IntArg(args, 0);
        RemoveEventActor(event, id);
        break;
    }
    case 127: {
        s32 actor = IntArg(args, 0);
        s32 amount = IntArg(args, 1);
        ChangeResidentValue(SavedResident(EventSave(), actor), 0, amount);
        break;
    }
    case 128: {
        s32 actor = IntArg(args, 0);
        u32 value = ResidentProfileValue(SavedResident(EventSave(), actor), 0);
        PushUnsigned(event, value);
        break;
    }
    case 130: {
        s32 index = SpouseIndex(IntArg(args, 0));
        s32 amount = IntArg(args, 1);
        s8 value;
        if (amount < -128) {
            value = -128;
        } else if (amount > 127) {
            value = 127;
        } else {
            value = amount;
        }
        AdjustPartnerAffection(GetSavedPartnerAffection(EventSave(), index), value);
        break;
    }
    case 131: {
        s32 index = SpouseIndex(IntArg(args, 0));
        u8 value = GetEventAffectionPoints(GetSavedPartnerAffection(EventSave(), index));
        PushAffectionPoints(event, value);
        break;
    }
    case 132: {
        s32 actor = IntArg(args, 0);
        PushUnsigned(event, GetResidentScheduleIndex(SavedResident(EventSave(), actor)));
        break;
    }
    case 133: {
        s32 actor = IntArg(args, 0);
        s32 room = IntArg(args, 1);
        Vec position = (Vec){FloatArg(args, 2), 0, FloatArg(args, 3)};
        f32 angle = radians * FloatArg(args, 4);
        position.y = EventWorld()->RoomHeight(room, &position);
        Mtx rotation;
        Vec direction;
        PSMTXRotRad(rotation, 'y', angle);
        PSMTXMultVec(rotation, &unitZ, &direction);
        const RoomChange& change = (RoomChange){room, position, direction, true};
        EventAction(ResolveEventActorId(actor), 0, 0x1F, reinterpret_cast<uaddr>(&change), 0).Send();
        break;
    }
    case 134: {
        s32 actor = IntArg(args, 0);
        s32 value = IntArg(args, 1);
        FloatArg(args, 2);
        EventAction(ResolveEventActorId(actor), 0, 0x20, value, 0).Send();
        break;
    }
    case 135: {
        s32 actor = IntArg(args, 0);
        s32 value = IntArg(args, 1);
        EventAction(ResolveEventActorId(actor), 0, 0x23, value, 0).Send();
        break;
    }
    case 136: {
        s32 actor = IntArg(args, 0);
        EventAction(ResolveEventActorId(actor), 0, 0x24, 0, 0).Send();
        break;
    }
    case 137: {
        s32 id = IntArg(args, 0);
        void* animal = FindAnimalRecord(GetEventAnimalData(EventSave()), id);
        s32 type;
        if (!animal) {
            type = -1;
        } else if (IsBarnActorId(id)) {
            switch (GetEventAnimalKind(animal)) {
            case 0: case 1: case 6: case 7:
            case 12: case 13: case 18: case 19:
                type = 0;
                break;
            case 2: case 3: case 8: case 9:
            case 14: case 15: case 20: case 21:
                type = 1;
                break;
            case 4: case 5: case 10: case 11:
            case 16: case 17: case 22: case 23:
                type = 2;
                break;
            case 24:
                type = 3;
                break;
            case 25:
            case 26:
                type = 4;
                break;
            case 27:
                type = 5;
                break;
            default:
                type = -1;
                break;
            }
        } else if (IsCoopActorId(id)) {
            switch (GetEventAnimalVariant(animal)) {
            case 0:
            case 1:
                type = 6;
                break;
            case 2:
                type = 7;
                break;
            case 3:
                type = 8;
                break;
            case 4:
                type = 9;
                break;
            default:
                type = -1;
                break;
            }
        } else {
            type = -1;
        }
        PushAnimalType(event, type);
        break;
    }
    case 138: {
        s32 id = IntArg(args, 0);
        PushAnimalSex(event, GetEventAnimalSex(FindAnimalRecord(GetEventAnimalData(EventSave()), id)));
        break;
    }
    case 139: {
        s32 id = IntArg(args, 0);
        PushUnsigned(event, GetEventBarn(EventSave())->Find(id));
        break;
    }
    case 140: {
        s32 animal = IntArg(args, 0);
        u8 create = (bool)IntArg(args, 1);
        s32 result;
        if (!create) {
            result = GetEventActorId(CreateEventBarnActor(event, animal));
        } else {
            void* manager = EventAnimalActors();
            result = GetAnimalIdForActor(manager, SpawnLivestockActor(manager, animal));
        }
        PushActorId(event, result);
        break;
    }
    case 141: {
        s32 animal = IntArg(args, 0);
        s32 kind = IntArg(args, 1);
        s32 value = IntArg(args, 2);
        u8 create = (bool)IntArg(args, 3);
        s32 result;
        if (!create) {
            result = GetEventActorId(CreateEventCoopActor(event, animal));
        } else {
            void* manager = EventAnimalActors();
            result = GetAnimalIdForActor(manager, SpawnBirdActor(manager, animal, kind, -1, value));
        }
        PushActorId(event, result);
        break;
    }
    case 142: {
        s32 id = IntArg(args, 0);
        s32 result = 0;
        void* object = NULL;
        if (GetEventSceneId(EventScenes()) == 6) {
            object = FindRoomObjectById(EventRoomObjects(), id);
        }
        if (object) {
            if (TestEventRoomObjectFlag(object, 0)) {
                result = 1;
            }
        } else if (MapCondition(id)) {
            result = -1;
        }
        PushInt(event, result);
        break;
    }
    case 143: {
        s32 id = IntArg(args, 0);
        u8 enabled = (bool)IntArg(args, 1);
        void* object = FindRoomObjectById(EventRoomObjects(), id);
        bool found = false;
        if (object) {
            SetEventRoomObjectFlag(object, 0, enabled);
            found = true;
        }
        PushBool(event, found);
        break;
    }
    case 144: {
        s32 id = IntArg(args, 0);
        f32 value = FloatArg(args, 1);
        void* object = FindRoomObjectById(EventRoomObjects(), id);
        bool result;
        if (object) {
#ifdef AWL_HOST
            SetRoomObjectAnimationRate(object, value, 0);
#else
            SetRoomObjectAnimationRate(object, 0, value);
#endif
            SetEventRoomObjectFlag(object, 5, 1);
            result = IsRoomObjectAnimationFinished(object);
        } else {
            result = false;
        }
        PushBool(event, result);
        break;
    }
    case 145: {
        s32 id = IntArg(args, 0);
        s32 kind = IntArg(args, 1);
        Vec position = (Vec){FloatArg(args, 2), FloatArg(args, 3), FloatArg(args, 4)};
        f32 angle = radians * FloatArg(args, 5);
        PlaceEventItemModel(event, id, kind, &position, angle);
        PushBool(event, true);
        break;
    }
    case 146: {
        s32 id = IntArg(args, 0);
        ResetEventItemModel(event, id);
        break;
    }
    case 147: {
        s32 index = IntArg(args, 0);
        SetEventCounter(GetSavedEventFlags(EventSave()), index, IntArg(args, 1));
        break;
    }
    case 148: {
        s32 index = IntArg(args, 0);
        void* flags = GetSavedEventFlags(EventSave());
        if (IntArg(args, 1) == 0) {
            ClearActiveEventFlag(flags, index);
        } else {
            SetActiveEventFlag(flags, index);
        }
        break;
    }
    case 149: {
        s32 index = IntArg(args, 0);
        s32 value = GetEventCounter(GetSavedEventFlags(EventSave()), index);
        PushInt(event, value);
        break;
    }
    case 150: {
        s32 index = IntArg(args, 0);
        bool value = TestActiveEventFlag(GetSavedEventFlags(EventSave()), index);
        PushBool(event, value);
        break;
    }
    case 151: {
        s32 actor = IntArg(args, 0);
        s32 index = IntArg(args, 1);
        s32 amount = IntArg(args, 2);
        SetEventProperty(actor, index, amount);
        break;
    }
    case 152: {
        s32 actor = IntArg(args, 0);
        s32 index = IntArg(args, 1);
        PushInt(event, GetEventProperty(actor, index));
        break;
    }
    case 153:
        eventTask = new ("EventFunction.cpp", 2323) EventTask;
        EventTasks()->Register(eventTask, 0xF01);
        break;
    case 154:
        PushBool(event, IsEventLinkFinished(eventTask));
        break;
    case 155:
        PushUnsigned(event, GetEventLinkResult(eventTask));
        break;
    case 156:
        PushUnsigned(event, GetEventLinkRank(eventTask));
        break;
    case 157: {
        s32 index = IntArg(args, 0);
        PushBool(event, TestEventLinkCategory(eventTask, index));
        break;
    }
    case 158:
        delete eventTask;
        eventTask = NULL;
        break;
    case 159: {
        s32 actor = IntArg(args, 0);
        PrepareResidentDialogue(actor, IntArg(args, 1) != 0);
        break;
    }
    case 160: {
        // Frame the speaker and keep the camera above the terrain.
        s32 id = IntArg(args, 0);
        Vec direction = *GetSavedActorDirection(EventSave(), id);
        Vec player = *GetSavedActorPosition(EventSave(), 0);
        Vec actorOffset = {0, 0, 0};
        actorOffset.y = GetCharacterEyeHeight(id);
        Vec playerOffset = {0, 0, 0};
        playerOffset.y = GetCharacterEyeHeight(0);
        Vec offset = {0, 0, 0};
        offset.y = GetCharacterEyeHeight(0);
        Vec eye = *GetSavedActorPosition(EventSave(), id);
        if (GetEventSceneMode(EventScenes()) == 1) {
            ApplyOrbitCameraState(&event->view, EventFieldView());
            ActivateCameraTask(&event->view, 3);
            if (GetEventCarriedActor(GetEventPlayerData(EventSave())) != 0 &&
                GetEventCarriedActor(GetEventPlayerData(EventSave())) != 2) {
                GetEventCarriedModel(EventRuntimeState())->Hide();
            }
            if (id == 1 && (IsResidentAction22Active(EventRuntimeState()) == 1 || IsResidentAction27Active(EventRuntimeState()) == 1)) {
                CopyEventVector(&direction, GetSavedActorDirection(EventSave(), 0));
                PSVECScale(&direction, &offset, 3.0f);
                CopyEventVector(&player, CopyEventVector(&eye, GetSavedActorPosition(EventSave(), 0)));
                PSVECAdd(&player, &offset, &eye);
                offset.x = 0.0f;
                offset.y = 1.5f;
                offset.z = 0.0f;
                PSVECAdd(&eye, &offset, &eye);
                f32 height = EventWorld()->CameraHeight(&eye);
                if (eye.y < height) {
                    f32 distance = ComputeDistanceSquareRoot(11.25f);
                    f32 angle = EventAtan2(height - player.y, 3.0f);
                    f32 horizontal = distance * EventCos(angle);
                    eye.x = player.x + direction.x * horizontal;
                    eye.z = player.z + direction.z * horizontal;
                    eye.y = player.y + distance * EventSin(angle);
                    height = EventWorld()->CameraHeight(&eye);
                    if (eye.y < 0.5f + height) {
                        eye.y = 0.5f + height;
                    }
                }
                SetEventCameraEye(CommandCamera(event), &eye);
                BindOrbitCameraTarget(CommandCamera(event), ActorPosition(ActorPlacement(EventActor(event, 0))));
                SetEventCameraOffset(CommandCamera(event), &playerOffset);
            } else {
#ifdef AWL_HOST
                event->hidden[0].value = true;
#else
                event->actorMask[0] = true;
#endif
                u8* actor = EventActor(event, 0);
                if (actor) {
                    DisableEventActor(actor);
                }
                for (s32 i = 1; i < 65; ++i) {
                    if (i != id) {
#ifdef AWL_HOST
                        event->hidden[i].value = true;
#else
                        event->actorMask[i] = true;
#endif
                        actor = FindEventSceneActor(event, i);
                        if (actor) {
                            DisableEventActor(actor);
                        }
                    }
                }
                PSVECSubtract(GetEventSceneActorPosition(event, 0), GetEventSceneActorPosition(event, id), &direction);
                Mtx rotation;
                PSMTXRotRad(rotation, 'y', 30.0f * radians);
                PSMTXMultVec(rotation, &direction, &direction);
                PSVECScale(&direction, &offset, 1.0f);
                CopyEventVector(&player, GetSavedActorPosition(EventSave(), 0));
                PSVECAdd(&player, &offset, &eye);
                eye.y = EventWorld()->GroundHeight(&eye);
                PSVECAdd(&eye, &playerOffset, &eye);
                if (UsesLowInteractionCamera(id, EventClock()->Chapter()) != 1) {
                    playerOffset.x = 0.0f;
                    playerOffset.y = 0.5f;
                    playerOffset.z = 0.0f;
                    PSVECAdd(&eye, &playerOffset, &eye);
                }
                SetEventCameraEye(CommandCamera(event), &eye);
                BindOrbitCameraTarget(CommandCamera(event), ActorPosition(ActorPlacement(EventActor(event, id))));
                switch (id) {
                case 26:
                    if (EventRoomActors()->Check26_15()) {
                        actorOffset.y = GetCharacterEyeHeight(id) - 1.125f;
                    }
                    break;
                case 20:
                    if (EventRoomActors()->Check20_12()) {
                        actorOffset.y = GetCharacterEyeHeight(id) - 0.5f;
                    }
                    break;
                case 5:
                    if (EventRoomActors()->Check5_11()) {
                        actorOffset.y = GetCharacterEyeHeight(id) - 0.25f;
                    }
                    break;
                }
                SetEventCameraOffset(CommandCamera(event), &actorOffset);
            }
            SetEraseTargetCheck(EventEraseManager(), 1);
            SetEraseTargetActor(EventEraseManager(), id);
        }
        break;
    }
    case 161: {
        IntArg(args, 0);
        void* messages = EventMessages();
        s32 answer;
        if (!IsEventMessageFinished(messages)) {
            answer = 0;
        } else {
            event->message = -1;
            event->reply = -1;
            answer = GetEventMessageAnswer(messages);
            if (answer != -1) {
                lbl_80349350 = ++answer;
            }
        }
        PushInt(event, answer);
        break;
    }
    case 162: {
        // Keep normalized degrees for the return turn, and push the original angle.
        s32 id = IntArg(args, 0);
        u8* actor = EventActor(event, id);
        f32 angle = GetEventActorYaw(actor);
        Vec direction = *ActorDirection(ActorPlacement(actor));
        headingDegrees = degrees * EventAtan2(direction.x, direction.z);
        while (headingDegrees < 0) {
            headingDegrees += 360;
        }
        while (headingDegrees >= 360) {
            headingDegrees -= 360;
        }
        PushFloat(event, angle);
        break;
    }
    case 163: {
        s32 id = IntArg(args, 0);
        f32 target = FloatArg(args, 1);
        f32 step = PerFrame(radians * FloatArg(args, 3));
        u8* actor = EventActor(event, id);
        f32 current = GetEventActorYaw(actor);
        Vec direction = *ActorDirection(ActorPlacement(actor));
        s32 angle = degrees * EventAtan2(direction.x, direction.z);
        while (angle < 0) {
            angle += 360;
        }
        while (angle >= 360) {
            angle -= 360;
        }
        if (target == current) {
            turnDone = 1;
        } else {
            turnDone = 0;
            if (CanStartEventActorMovement(actor)) {
                if (angle - headingDegrees > 0) {
                    step *= -1.0f;
                }
                if ((angle > headingDegrees ? angle - headingDegrees : headingDegrees - angle) >= 180) {
                    step *= -1.0f;
                }
                StartEventActorTurn(actor, target, step);
                turnDone = IsEventActorTurnComplete(actor);
            }
        }
        PushInt(event, turnDone);
        break;
    }
    case 164: {
        // A failed message lookup fills the fallback fields but skips display.
        s32 actor = IntArg(args, 0);
        s32 message = -1;
        s32 reply = -1;
        s32 result;
        void* messages = EventMessages();
        result = SelectResidentOpeningDialogue(actor, &message, &reply);
        if (result == -1) {
            message = 42;
            reply = 0;
        }
        if (result != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, actor, StoreEventDialogueReply);
            if (showDialogueMoneyPanel == 1) {
                SetEventMoneyPanelVisible(event, 1);
            }
        }
        PushInt(event, result);
        break;
    }
    case 165: {
        s32 actor = IntArg(args, 0);
        s32 message = -1;
        s32 reply = -1;
        s32 result;
        void* messages = EventMessages();
        result = SelectResidentTimeGreeting(actor, &message, &reply);
        if (result == -1) {
            message = 42;
            reply = 0;
        }
        if (result != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, actor, StoreEventDialogueReply);
            if (showDialogueMoneyPanel == 1) {
                SetEventMoneyPanelVisible(event, 1);
            }
        }
        PushInt(event, result);
        break;
    }
    case 166: {
        s32 actor = IntArg(args, 0);
        s32 message = -1;
        s32 reply = -1;
        s32 result;
        void* messages = EventMessages();
        result = SelectResidentConversation(actor, &message, &reply);
        if (result == -1) {
            message = 42;
            reply = 0;
        }
        if (result != -2 && result != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, actor, StoreEventDialogueReply);
            if (showDialogueMoneyPanel == 1) {
                SetEventMoneyPanelVisible(event, 1);
            }
        }
        PushInt(event, result);
        break;
    }
    case 167: {
        s32 actor = IntArg(args, 0);
        s32 kind = IntArg(args, 1);
        s32 message = -1;
        s32 reply = -1;
        void* messages = EventMessages();
        ResolveFirstDialogueReply(actor, kind, &message, &reply);
        if (reply != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, actor, StoreEventDialogueReply);
            if (showDialogueMoneyPanel == 1) {
                SetEventMoneyPanelVisible(event, 1);
            }
        }
        break;
    }
    case 168: {
        s32 actor = IntArg(args, 0);
        s32 kind = IntArg(args, 1);
        s32 message = -1;
        s32 reply = -1;
        void* messages = EventMessages();
        ResolveSecondDialogueReply(actor, kind, &message, &reply);
        if (reply != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, actor, StoreEventDialogueReply);
            if (showDialogueMoneyPanel == 1) {
                SetEventMoneyPanelVisible(event, 1);
            }
        }
        break;
    }
    case 169: {
        s32 actor = IntArg(args, 0);
        s32 kind = IntArg(args, 1);
        s32 message = -1;
        s32 reply = -1;
        void* messages = EventMessages();
        ResolveThirdDialogueReply(actor, kind, &message, &reply);
        if (reply != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, actor, StoreEventDialogueReply);
            if (showDialogueMoneyPanel == 1) {
                SetEventMoneyPanelVisible(event, 1);
            }
        }
        break;
    }
    case 170: {
        s32 actor = IntArg(args, 0);
        s32 kind = IntArg(args, 1);
        s32 result = RunResidentDialogueLineAction(actor, kind, EventActor(event, 0), EventActor(event, actor));
        if (showDialogueMoneyPanel == 1) {
            SetEventMoneyPanelVisible(event, 1);
        }
        PushInt(event, result);
        break;
    }
    case 171: {
        s32 actor = IntArg(args, 0);
        s32 kind = IntArg(args, 1);
        s32 result = RunFirstDialogueReplyAction(actor, kind, EventActor(event, 0), EventActor(event, actor));
        if (showDialogueMoneyPanel == 1) {
            SetEventMoneyPanelVisible(event, 1);
        }
        PushInt(event, result);
        break;
    }
    case 172: {
        s32 actor = IntArg(args, 0);
        s32 kind = IntArg(args, 1);
        s32 result = RunSecondDialogueReplyAction(actor, kind, EventActor(event, 0), EventActor(event, actor));
        if (showDialogueMoneyPanel == 1) {
            SetEventMoneyPanelVisible(event, 1);
        }
        PushInt(event, result);
        break;
    }
    case 173: {
        s32 actor = IntArg(args, 0);
        s32 kind = IntArg(args, 1);
        s32 result = RunThirdDialogueReplyAction(actor, kind, EventActor(event, 0), EventActor(event, actor));
        if (showDialogueMoneyPanel == 1) {
            SetEventMoneyPanelVisible(event, 1);
        }
        PushInt(event, result);
        break;
    }
    case 174: {
        s32 actor = IntArg(args, 0);
        s32 kind = IntArg(args, 1);
        bool result = UpdateResidentDialogueAction(actor, kind, EventActor(event, 0), EventActor(event, actor));
        PushBool(event, result);
        break;
    }
    case 175: {
        s32 id = IntArg(args, 0);
        ResetEventActorMovement(EventActor(event, id));
        SetEventMoneyPanelVisible(event, 0);
        PushInt(event, 0);
        break;
    }
    case 176: {
        s32 result = HasHeldItemOrCarriedAnimal();
        PushInt(event, result);
        break;
    }
    case 177: {
        s32 message = -1;
        s32 reply = -1;
        s32 result;
        void* messages = EventMessages();
        result = SelectChildGreeting(&message, &reply);
        if (result == -1) {
            message = 42;
            reply = 0;
        }
        if (result != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, 1, StoreEventDialogueReply);
        }
        PushInt(event, result);
        break;
    }
    case 178: {
        s32 message = -1;
        s32 reply = -1;
        s32 result;
        void* messages = EventMessages();
        result = SelectChildShopOrGiftDialogue(&message, &reply);
        if (result == -1) {
            message = 42;
            reply = 0;
        }
        if (result != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, 1, StoreEventDialogueReply);
        }
        PushInt(event, result);
        break;
    }
    case 179: {
        s32 message = -1;
        s32 reply = -1;
        s32 result;
        void* messages = EventMessages();
        result = SelectChildItemOrAnimalReaction(&message, &reply);
        if (result == -1) {
            message = 42;
            reply = 0;
        }
        if (result != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, 1, StoreEventDialogueReply);
        }
        PushInt(event, result);
        break;
    }
    case 180: {
        s32 message = -1;
        s32 reply = -1;
        s32 result;
        void* messages = EventMessages();
        result = SelectChildAffinityDialogue(&message, &reply);
        if (result == -1) {
            message = 42;
            reply = 0;
        }
        if (result != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, 1, StoreEventDialogueReply);
        }
        PushInt(event, result);
        break;
    }
    case 181: {
        s32 message = -1;
        s32 reply = -1;
        s32 result;
        void* messages = EventMessages();
        result = SelectChildConversationTopic(&message, &reply);
        if (result == -1) {
            message = 42;
            reply = 0;
        }
        if (result != -1) {
            event->message = message;
            event->reply = reply;
            StartEventMessage(messages, message, reply, 1, StoreEventDialogueReply);
        }
        PushInt(event, result);
        break;
    }
    case 182: {
        s32 kind = IntArg(args, 0);
        s32 message = -1;
        s32 reply = -1;
        void* messages = EventMessages();
        SelectFirstChildReply(kind, &message, &reply);
        event->message = message;
        event->reply = reply;
        StartEventMessage(messages, message, reply, 1, StoreEventDialogueReply);
        break;
    }
    case 183: {
        s32 kind = IntArg(args, 0);
        s32 message = -1;
        s32 reply = -1;
        void* messages = EventMessages();
        SelectSecondChildReply(kind, &message, &reply);
        event->message = message;
        event->reply = reply;
        StartEventMessage(messages, message, reply, 1, StoreEventDialogueReply);
        break;
    }
    case 184: {
        s32 kind = IntArg(args, 0);
        s32 message = -1;
        s32 reply = -1;
        void* messages = EventMessages();
        SelectThirdChildReply(kind, &message, &reply);
        event->message = message;
        event->reply = reply;
        StartEventMessage(messages, message, reply, 1, StoreEventDialogueReply);
        break;
    }
    case 185: {
        s32 kind = IntArg(args, 0);
        s32 result = RunChildDialogueLineAction(kind, EventActor(event, 0), EventActor(event, 1));
        PushInt(event, result);
        break;
    }
    case 186: {
        s32 kind = IntArg(args, 0);
        s32 result = RunFirstChildReplyAction(kind, EventActor(event, 0), EventActor(event, 1));
        PushInt(event, result);
        break;
    }
    case 187: {
        s32 kind = IntArg(args, 0);
        s32 result = RunSecondChildReplyAction(kind, EventActor(event, 0), EventActor(event, 1));
        PushInt(event, result);
        break;
    }
    case 188: {
        s32 kind = IntArg(args, 0);
        s32 result = RunThirdChildReplyAction(kind, EventActor(event, 0), EventActor(event, 1));
        PushInt(event, result);
        break;
    }
    case 189: {
        s32 kind = IntArg(args, 0);
        bool result = UpdateEventItemHandoff(kind, EventActor(event, 0), EventActor(event, 1));
        PushBool(event, result);
        break;
    }
    case 190: {
        bool result = CanStartResidentLocationInteraction(IntArg(args, 0));
        PushBool(event, result);
        break;
    }
    case 191: {
        s32 id = IntArg(args, 0);
        s32 value = IntArg(args, 1);
        AdjustResidentAffinity(id, value);
        break;
    }
    case 192: {
        s32 result = GetEventResidentAffinity(IntArg(args, 0));
        PushInt(event, result);
        break;
    }
    case 193: {
        s32 amount = IntArg(args, 0);
        AdjustEventMoneyBalance(GetEventMoneyAccount(EventSave()), amount);
        if (amount != 0) {
            PlaySoundEffect(EventSound(), 205, 0);
        }
        break;
    }
    case 194: {
        s32 result = GetEventMoneyBalance(GetEventMoneyAccount(EventSave()));
        PushInt(event, result);
        break;
    }
    case 195: {
        s32 item = IntArg(args, 0);
        const ItemInfo* info;
        ConstructDialogueItem(&info, item);
        AssignDialogueItem(&info, item);
        s32 result = GetEventItemPrice(&info);
        PushInt(event, result);
        break;
    }
    case 196: {
        s32 item = IntArg(args, 0);
        const ItemInfo* info;
        ConstructDialogueItem(&info, item);
        AssignDialogueItem(&info, item);
        s32 result = GetDialogueItemPrice(&info);
        PushInt(event, result);
        break;
    }
    case 197: {
        // Gather the available items, then clear the rest of the list.
        menuItemCount = 0;
        for (u32 slot = 0; slot < 22; ++slot) {
            switch (slot) {
            case 0:
                if (EventClock()->Chapter() >= 1 && GetEventFacilityInventory(EventSave())->Quantity(1113) < 1 &&
                    GetEventRucksack(EventSave())->HasItem(1113) != 1) {
                    menuItems[menuItemCount++] = 1113;
                }
                break;
            case 1:
                if (EventClock()->Chapter() >= 1 && GetEventFacilityInventory(EventSave())->Quantity(1114) < 1 &&
                    GetEventRucksack(EventSave())->HasItem(1114) != 1) {
                    menuItems[menuItemCount++] = 1114;
                }
                break;
            case 2:
                if (EventClock()->Chapter() >= 1 && GetEventFacilityInventory(EventSave())->Quantity(1128) < 1 &&
                    GetEventRucksack(EventSave())->HasItem(1128) != 1) {
                    menuItems[menuItemCount++] = 1128;
                }
                break;
            case 3:
                if (IsEventCompleted(GetSavedEventFlags(EventSave()), 0x143) == 1 && !HasTool(1272)) {
                    menuItems[menuItemCount++] = 1272;
                }
                break;
            case 7:
                if (GetEventShelfStorage(EventSave())->Quantity(1266) < 1 &&
                    GetEventRucksack(EventSave())->HasItem(1266) != 1) {
                    menuItems[menuItemCount++] = 1266;
                }
                break;
            case 8:
                if (GetEventShelfStorage(EventSave())->Quantity(1278) < 1 &&
                    GetEventRucksack(EventSave())->HasItem(1278) != 1) {
                    menuItems[menuItemCount++] = 1278;
                }
                break;
            case 4:
                if (IsEventCompleted(GetSavedEventFlags(EventSave()), 0x143) != 1 && EventClock()->Chapter() >= 1 &&
                    EventClock()->Season() == 0 && CheckBarnOrderCapacity(-1) == 0) {
                    menuItems[menuItemCount++] = 1316;
                }
                break;
            case 5:
                if (TestActiveEventFlag(GetSavedEventFlags(EventSave()), 0x135) != 1 && EventClock()->Chapter() >= 2) {
                    menuItems[menuItemCount++] = 1317;
                }
                break;
            case 6:
                if (IsEventCompleted(GetSavedEventFlags(EventSave()), 0x161) != 1 && EventClock()->Chapter() >= 3) {
                    menuItems[menuItemCount++] = 1318;
                }
                break;
            case 9:
                menuItems[menuItemCount++] = 1312;
                break;
            case 10:
                menuItems[menuItemCount++] = 1313;
                break;
            case 11:
                menuItems[menuItemCount++] = 1314;
                break;
            case 12:
                if (GetUnlockedRecordCount(SavedResident(EventSave(), 36)) >= 1) {
                    menuItems[menuItemCount++] = 1296;
                }
                break;
            case 13:
                if (GetUnlockedRecordCount(SavedResident(EventSave(), 36)) >= 2) {
                    menuItems[menuItemCount++] = 1297;
                }
                break;
            case 14:
                if (GetUnlockedRecordCount(SavedResident(EventSave(), 36)) >= 3) {
                    menuItems[menuItemCount++] = 1298;
                }
                break;
            case 15:
                if (GetUnlockedRecordCount(SavedResident(EventSave(), 36)) >= 4) {
                    menuItems[menuItemCount++] = 1299;
                }
                break;
            case 16:
                if (GetUnlockedRecordCount(SavedResident(EventSave(), 36)) >= 5) {
                    menuItems[menuItemCount++] = 1300;
                }
                break;
            case 17:
                if (GetUnlockedRecordCount(SavedResident(EventSave(), 36)) >= 6) {
                    menuItems[menuItemCount++] = 1301;
                }
                break;
            case 18:
                if (GetUnlockedRecordCount(SavedResident(EventSave(), 36)) >= 7) {
                    menuItems[menuItemCount++] = 1302;
                }
                break;
            case 19:
                if (GetUnlockedRecordCount(SavedResident(EventSave(), 36)) >= 8) {
                    menuItems[menuItemCount++] = 1303;
                }
                break;
            case 20:
                if (GetUnlockedRecordCount(SavedResident(EventSave(), 36)) >= 9) {
                    menuItems[menuItemCount++] = 1304;
                }
                break;
            case 21:
                if (GetUnlockedRecordCount(SavedResident(EventSave(), 36)) >= 10) {
                    menuItems[menuItemCount++] = 1305;
                }
                break;
            }
        }
        for (u32 i = menuItemCount; i < 22; ++i) {
            menuItems[i] = NoItem;
        }
        TryOpenPagedItemMenu(&itemMenu, menuItemCount, menuItems, 0, 1, 0, -230.0f, -40.0f);
        break;
    }
    case 198:
        if (!IsPagedItemMenuIdle(&itemMenu)) {
            UpdatePagedItemMenu(&itemMenu);
            EventTasks()->DrawQueue::Register(&itemDraw, 0xC002);
            PushBool(event, false);
        } else {
            PushBool(event, true);
        }
        break;
    case 199: {
        void* messages = EventMessages();
        void* strings = EventMessageBank();
        if (GetPagedItemMenuSelection(&itemMenu) == -1) {
            PushInt(event, 0);
        } else {
            s32 item = menuItems[GetPagedItemMenuSelection(&itemMenu)];
            SetDialogueString(messages, 0, GetMessageText(strings, 0x44, item));
            PushItem(event, menuItems[GetPagedItemMenuSelection(&itemMenu)]);
        }
        break;
    }
    case 200:
        EventScenes()->Request(17, false);
        break;
    case 201: {
        s32 scene = GetEventSceneId(EventScenes());
        PushInt(event, scene != 17);
        break;
    }
    case 202: {
        s32 index = IntArg(args, 0);
        if (IntArg(args, 1) == 0) {
            ClearGreetingAndLinkFlag(GetSavedEventFlags(EventSave()), index);
        } else {
            SetGreetingAndLinkFlag(GetSavedEventFlags(EventSave()), index);
        }
        break;
    }
    case 203: {
        s32 index = IntArg(args, 0);
        bool result = TestGreetingAndLinkFlag(GetSavedEventFlags(EventSave()), index);
        PushBool(event, result);
        break;
    }
    case 204: {
        s32 index = IntArg(args, 0);
        s32 value = IntArg(args, 1);
        SetDialogueNumber(EventMessages(), index, value);
        break;
    }
    case 205:
        switch (IntArg(args, 0)) {
        case 1316:
            ResetManagedEventScript(EventManagerInstance());
            TryStartEventById(EventManagerInstance(), 0x143, 0, 0);
            MarkEventCompleted(GetSavedEventFlags(EventSave()), 0x143);
            break;
        case 1317:
            ResetManagedEventScript(EventManagerInstance());
            TryStartEventById(EventManagerInstance(), 0x162, 0, 0);
            MarkEventCompleted(GetSavedEventFlags(EventSave()), 0x162);
            break;
        case 1318:
        default:
            ResetManagedEventScript(EventManagerInstance());
            TryStartEventById(EventManagerInstance(), 0x161, 0, 0);
            MarkEventCompleted(GetSavedEventFlags(EventSave()), 0x161);
            break;
        }
        break;
    case 206: {
        s32 id = IntArg(args, 0);
        bool result = false;
        if (EventRoomActors()->InRoom(id, 42) == 1 || EventRoomActors()->InRoom(id, 43) == 1 ||
            EventRoomActors()->InRoom(id, 44) == 1 || EventRoomActors()->AtLocation(id, 52) == 1 ||
            EventRoomActors()->AtLocation(id, 55) == 1 || EventRoomActors()->AtLocation(id, 158) == 1) {
            if (GetEventHeldItem(GetEventPlayerData(EventSave())) == 0 &&
                GetEventCarriedActor(GetEventPlayerData(EventSave())) == 0) {
                if (CanStartResidentDialogue(EventRoomActors(), id)) {
                    switch (id) {
                    case 2:
                        if (id != GetEventSpouseId(EventSave())) {
                            result = true;
                        }
                        break;
                    case 29:
                    case 30:
                        result = true;
                        break;
                    default:
                        result = false;
                        break;
                    }
                } else {
                    result = false;
                }
            } else {
                result = false;
            }
        } else {
            result = false;
        }
        PushBool(event, result);
        break;
    }
    case 207: {
        menuItemCount = 0;
        for (u32 slot = 0; slot < 22; ++slot) {
            switch (slot) {
            case 0:
                menuItems[menuItemCount++] = 283;
                break;
            case 1:
                menuItems[menuItemCount++] = 295;
                break;
            case 2:
                menuItems[menuItemCount++] = 307;
                break;
            case 3:
                menuItems[menuItemCount++] = 319;
                break;
            case 4:
                menuItems[menuItemCount++] = 331;
                break;
            case 5:
                menuItems[menuItemCount++] = 343;
                break;
            case 6:
                menuItems[menuItemCount++] = 355;
                break;
            case 7:
                menuItems[menuItemCount++] = 367;
                break;
            case 8:
                menuItems[menuItemCount++] = 1003;
                break;
            case 9:
                menuItems[menuItemCount++] = 1006;
                break;
            case 10:
                menuItems[menuItemCount++] = 1009;
                break;
            case 11:
                menuItems[menuItemCount++] = 1012;
                break;
            case 12:
                menuItems[menuItemCount++] = 1015;
                break;
            case 13:
                menuItems[menuItemCount++] = 1;
                break;
            }
        }
        for (u32 i = menuItemCount; i < 22; ++i) {
            menuItems[i] = NoItem;
        }
        TryOpenPagedItemMenu(&itemMenu, menuItemCount, menuItems, 0, 1, 0, -230.0f, -40.0f);
        break;
    }
    case 208:
        if (!IsPagedItemMenuIdle(&itemMenu)) {
            UpdatePagedItemMenu(&itemMenu);
            EventTasks()->DrawQueue::Register(&itemDraw, 0xC002);
            PushBool(event, false);
        } else {
            PushBool(event, true);
        }
        break;
    case 209: {
        void* messages = EventMessages();
        void* strings = EventMessageBank();
        if (GetPagedItemMenuSelection(&itemMenu) != -1) {
            s32 item = menuItems[GetPagedItemMenuSelection(&itemMenu)];
            SetDialogueString(messages, 0, GetMessageText(strings, 0x44, item));
            PushItem(event, menuItems[GetPagedItemMenuSelection(&itemMenu)]);
        } else {
            PushInt(event, 0);
        }
        break;
    }
    case 210: {
        s32 item = IntArg(args, 0);
        s32 amount = IntArg(args, 1);
        bool success = GetEventRucksack(EventSave())->CanChange(item, amount);
        PushBool(event, success);
        break;
    }
    case 211: {
        s32 item = IntArg(args, 0);
        s32 amount = IntArg(args, 1);
        bool success = GetEventRucksack(EventSave())->Change(item, amount);
        PushBool(event, success);
        break;
    }
    case 212: {
        s32 item = IntArg(args, 0);
        s32 amount = IntArg(args, 1);
        bool success = GetEventShelfStorage(EventSave())->Change(item, amount, -1);
        PushBool(event, success);
        break;
    }
    case 213: {
        s32 item = IntArg(args, 0);
        s32 carried = GetEventRucksack(EventSave())->Quantity(item);
        s32 stored = GetEventShelfStorage(EventSave())->Quantity(item);
        s32 limit = stored + carried;
        limit = 198 - limit;
        TryOpenQuantityMenu(&quantityMenu, 1, limit, 1, 1, -0.0f, -0.0f);
        break;
    }
    case 214:
        if (!IsQuantityMenuIdle(&quantityMenu)) {
            UpdateQuantityMenu(&quantityMenu);
            EventTasks()->DrawQueue::Register(&quantityDraw, 0xC002);
            PushBool(event, false);
        } else {
            PushBool(event, true);
        }
        break;
    case 215:
        EventMessages();
        EventMessageBank();
        if (GetQuantityMenuValue(&quantityMenu) != -1) {
            PushAmount(event, GetQuantityMenuValue(&quantityMenu));
        } else {
            PushInt(event, 0);
        }
        break;
    case 216: {
        s32 item = IntArg(args, 0);
        PushAmount(event, GetEventShelfStorage(EventSave())->Quantity(item));
        break;
    }
    case 217: {
        s32 item = IntArg(args, 0);
        s32 limit = GetEventRucksack(EventSave())->Quantity(item) + 1;
        TryOpenQuantityMenu(&quantityMenu, 1, limit, 1, 1, -0.0f, -0.0f);
        break;
    }
    case 218:
        if (!IsQuantityMenuIdle(&quantityMenu)) {
            UpdateQuantityMenu(&quantityMenu);
            EventTasks()->DrawQueue::Register(&quantityDraw, 0xC002);
            PushBool(event, false);
        } else {
            PushBool(event, true);
        }
        break;
    case 219:
        EventMessages();
        EventMessageBank();
        if (GetQuantityMenuValue(&quantityMenu) != -1) {
            PushAmount(event, GetQuantityMenuValue(&quantityMenu));
        } else {
            PushInt(event, 0);
        }
        break;
    case 220: {
        s32 item = IntArg(args, 0);
        s32 count = IntArg(args, 1);
        GetEventRucksack(EventSave())->Change(item, -count);
        break;
    }
    case 221:
        SetEventMoneyPanelVisible(event, IntArg(args, 0) != 0);
        break;
    }
    return 0;
}

#ifndef AWL_HOST
inline ActorBit::~ActorBit() {}
#endif
inline EventAction::~EventAction() {}

inline QuantityMenuDraw::~QuantityMenuDraw() {}
inline ItemMenuDraw::~ItemMenuDraw() {}
