#include "game/CameraPreset.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/Item.h"
#include "game/MapWorld.h"
#include "game/states/ObjectSyosakuState.h"

struct AnimalActors;
struct AnimalData;

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/PlayerActor.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#else
struct PlayerInventory {
    u8 field00[0x144];
    s32 primary;
    s32 secondary;

    s32 Secondary() const {
        return secondary;
    }
};

#endif

struct PlayerLocation {
    s32 room;
    Vec position;
    Vec direction;
    u8 updateCamera;
};

#ifndef AWL_HOST
struct PlacementCamera {
    CameraPreset settings;
    u8 field44[0x98 - sizeof(CameraPreset)];
    u8 enabled;

    void SetYaw(f32 yaw) {
        if (enabled) {
            settings.rotation.y = yaw;
        }
    }
};

struct PlayerPose {
    u8 field00[0x30];
    u8 link[0x4C - 0x30];
    Vec position;
    Vec direction;
    s32 room;
};

struct CameraRegion {
    f32 heading;
    Vec min;
    Vec max;
};

#endif

struct PlacementEvent {
    s32 sender;
    s32 type;
    void* data;
    s32 state;
    s32 recipient;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    PlacementEvent(s32 recipientId, s32 eventType, s32 senderId, void* payload)
        : sender(senderId), type(eventType), data(payload), state(0), recipient(recipientId),
          target(-1), index(-1), object(0), position(origin), angle(0.0f) {}

    virtual ~PlacementEvent() {}
};

#ifdef AWL_HOST
extern "C" {
s32 SendActorMessage(PlacementEvent*);
s32 SetActorLocation(ItemGroup59*, s32, Vec*);
s32 UpdatePlayerRegionCamera(s32, Vec*);
void RefreshPlayerHeldItemModel(PlayerActor*);
s32 ChangePlayerState(PlayerActor*, s32);
void SetActorDisplayHeldItem(ResidentSlot*, GplInstance*);
void ClearMotionChildAttachment(MotionSequence*);
s32 GetHorseId(AnimalData*);
s32 GetActorIdForAnimal(AnimalActors*, s32);
extern AnimalActors* gAnimalActors;
}
#else
extern "C" {
s32 SetActorLocation(void*, s32, Vec*);
s32 SendActorMessage(PlacementEvent*);
void SetItemSymbolModel(const ItemInfo**, GplInstance**);
void SetItemDisplayModel(const ItemInfo**, GplInstance**);
s32 ChangePlayerState(ObjectSyosakuState*, s32);
void SetActorDisplayHeldItem(s32, s32);
void RefreshFieldCameraPlane(PlacementCamera*);
void AdjustFieldCameraForTerrain(PlacementCamera*);
void RotateFieldCameraFromStick(PlacementCamera*);
s32 GetHorseId(AnimalData*);
s32 GetActorIdForAnimal(AnimalActors*, s32);
void* SetOrbitCameraBounds(PlacementCamera*, Vec*, Vec*);
void SetOrbitCameraBoundsEnabled(PlacementCamera*, u8);
void ClearMotionChildAttachment(void*);
extern void* gRuntimeState;
extern AnimalActors* gAnimalActors;
extern u8* gSaveGame;
extern PlacementCamera* gFieldView;
extern CameraRegion lbl_8029FE10[3];
}

static inline void ResetCamera(PlacementCamera* camera, s32 room, const Vec& position) {
    if (room == 1 && !Field<u8>(gRuntimeState, 0x3F1)) {
        RotateFieldCameraFromStick(camera);
    }
    camera->settings.rotation.x = -0.14835298f;
    SetOrbitCameraBoundsEnabled(camera, 0);
    camera->enabled = 1;
    camera->settings.position = position;
}

static inline void RefreshItem(void* self) {
    s32 id = Field<PlayerInventory*>(self, 0x135C)->primary;
    if (id == NoItem) {
        Field<GplInstance*>(self, 0x1454)->Initialize();
        return;
    }
    const ItemInfo* item = itemTable;
    item += id;
    u8 category = item->category;
    if (int(category) == 1 || int(category) == 2 || int(category) == 4 || id == 0x4FF) {
        SetItemDisplayModel(&item, &Field<GplInstance*>(self, 0x1454));
    } else {
        SetItemSymbolModel(&item, &Field<GplInstance*>(self, 0x1454));
    }
}

#endif

static inline void Notify(s32 recipient, s32 type, s32 sender, void* data) {
    PlacementEvent message(recipient, type, sender, data);
    SendActorMessage(&message);
}

#ifdef AWL_HOST
extern "C" s32 ReceivePlayerActorMessage(PlayerActor* self, FieldEvent* event) {
    switch (event->kind) {
    case 0x1F: {
        PlayerLocation* location = reinterpret_cast<PlayerLocation*>(event->data);
        Vec position = location->position;
        SetActorLocation(self, location->room, &position);
        self->direction = location->direction;
        gSaveGame->rooms[0] = location->room;
        gSaveGame->positions[0] = position;
        gSaveGame->directions[0] = self->direction;
        if (location->updateCamera) {
            UpdatePlayerRegionCamera(self->room, &self->position);
        }
        if (gRuntimeState->field3F2) {
            s32 horse = GetActorIdForAnimal(gAnimalActors, GetHorseId(&gSaveGame->animals));
            Notify(horse, 0x1F, self->id, location);
        } else if (self->status->carried) {
            Notify(self->status->carried, 0x1F, self->id, location);
        } else if (self->state == 0xB0) {
            Notify(0, 0x1F, 2, location);
        }
        return 0;
    }
    case 0x1D:
        self->status->item = event->item;
        RefreshPlayerHeldItemModel(self);
        if (event->data) {
            SetActorDisplayHeldItem(self->display, self->primary);
        }
        return 0;
    case 0x1E:
        self->status->item = 0;
        RefreshPlayerHeldItemModel(self);
        if (event->data) {
            ClearMotionChildAttachment(&self->display->playback);
        }
        return 0;
    case 0x32:
        ClearMotionChildAttachment(&self->display->playback);
        Notify(self->status->carried, 0x32, self->id, 0);
        self->status->carried = 0;
        return ChangePlayerState(self, 0);
    default:
        FieldStateEvent input(*event);
        return (self->*objectSyosakuStateTable[self->state].handlers[3])(&input);
    }
}
#else
static inline s32 Sender(void* self) {
    return Field<s32>(Field<void*>(self, 0x14), 4);
}

static inline void SetItem(PlayerInventory* inventory, s32 id) {
    inventory->primary = id;
}

// The sender provides the event separately from the player and its inventory.
extern "C" s32 ReceivePlayerActorMessage(ObjectSyosakuState* self, StateEvent* __restrict event) {
    switch (event->kind) {
    case 0x1F: {
        PlayerLocation* animalLocation;
        u8* save;
        Vec* currentPosition;
        s32 currentRoom;
        AnimalActors* actors;
        PlacementCamera* camera;
        s32 room;

        PlayerPose& pose = Field<PlayerPose>(self, 0);
        save = gSaveGame;
        PlayerLocation* location = Field<PlayerLocation*>(event, 8);
        room = location->room;
        Vec position;
        position = location->position;
        Vec direction;
        direction = location->direction;
        SetActorLocation(pose.link, room, &position);
        pose.direction = direction;
        Field<s32>(save, 0x2A290) = room;
        Field<Vec>(save, 0x29C78) = position;
        Field<Vec>(save, 0x29F84) = direction;

        if (Field<PlayerLocation*>(event, 8)->updateCamera) {
            currentRoom = pose.room;
            currentPosition = &pose.position;
            camera = gFieldView;
            MapWorld* world = gMapWorld;
            if (currentRoom == 1) {
                s32 region = world->CameraRegion(currentRoom, currentPosition);
                switch (region) {
                case 0:
                case 1:
                case 2: {
                    camera->settings.rotation.x = -1.012291f;
                    camera->enabled = 1;
                    CameraRegion& preset = lbl_8029FE10[region];
                    f32 heading = preset.heading;
                    camera->SetYaw(heading);
                    SetOrbitCameraBounds(camera, &preset.min, &preset.max);
                    SetOrbitCameraBoundsEnabled(camera, 1);
                    camera->enabled = 0;
                    camera->settings.position = *currentPosition;
                    break;
                }
                default:
                    ResetCamera(camera, currentRoom, *currentPosition);
                    break;
                }
            } else {
                camera->settings.position = *currentPosition;
            }
            RefreshFieldCameraPlane(camera);
            AdjustFieldCameraForTerrain(camera);
        }

        if (Field<u8>(gRuntimeState, 0x3F2)) {
            animalLocation = Field<PlayerLocation*>(event, 8);
            s32 sender = Sender(self);
            actors = gAnimalActors;
            s32 recipient =
                GetActorIdForAnimal(actors, GetHorseId(&Field<AnimalData>(gSaveGame, 0x27E60)));
            Notify(recipient, 0x1F, sender, animalLocation);
        } else {
            s32 item = Field<PlayerInventory*>(self, 0x135C)->secondary;
            if (item != 0) {
                PlayerLocation* itemLocation = Field<PlayerLocation*>(event, 8);
                Notify(item, 0x1F, Sender(self), itemLocation);
            } else if (self->state == 0xB0) {
                Notify(item, 0x1F, 2, Field<PlayerLocation*>(event, 8));
            }
        }
        return 0;
    }
    case 0x1D:
        SetItem(Field<PlayerInventory*>(self, 0x135C), Field<s32>(event, 0xC));
        RefreshItem(self);
        if (Field<s32>(event, 8)) {
            SetActorDisplayHeldItem(Field<s32>(self, 0xBC), Field<s32>(self, 0x1454));
        }
        return 0;
    case 0x1E:
        SetItem(Field<PlayerInventory*>(self, 0x135C), 0);
        RefreshItem(self);
        if (Field<s32>(event, 8)) {
            ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
        }
        return 0;
    case 0x32:
        ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
        Notify(Field<PlayerInventory*>(self, 0x135C)->Secondary(), 0x32, Sender(self), 0);
        Field<PlayerInventory*>(self, 0x135C)->secondary = 0;
        return ChangePlayerState(self, 0);
    default:
        return (self->*objectSyosakuStateTable[self->state].handlers[3])(event);
    }
}
#endif
