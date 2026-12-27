#include "game/CropItem.h"
#include "game/MapWorld.h"
#include "game/PlayerCommands.h"
#include "game/Room.h"
#include "game/TargetEvent.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

typedef SaveGame PlayerSave;
typedef RuntimeState PlayerView;
#else
struct EntryCheck {
    u8 data[4];
    virtual ~EntryCheck();
    virtual bool Accepts(s32 item, s32 amount);
    u8 other[0x18];
};

struct PlayerSave {
    u8 data[0x1119C];
    EntryCheck firstCheck;
    EntryCheck secondCheck;
    u8 data111DC[0x27E60 - 0x111DC];
    u8 animals[0x29C78 - 0x27E60];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};

struct PlayerView {
    u8 data[0x3C0];
    Vec start;
    Vec end;
};
#endif

struct ItemLookup {
    const ItemInfo* record;

    explicit ItemLookup(s32 item) : record(itemTable) {
        record = &itemTable[item];
    }
};

extern "C" {
bool HasDialogueItemFlag(const ItemLookup*, s32);
s32 GetGiftItemGroup(const ItemLookup*);
bool IsMapPathBlocked(MapWorld*, s32 room, const Vec* from, const Vec* to);
bool IsPutDownPositionClear(s32 room, const Vec* position, const Vec* direction);
#ifdef AWL_HOST
s32 GetHorseId(AnimalData*);
#else
s32 GetHorseId(void*);
extern PlayerView* gRuntimeState;
extern PlayerSave* gSaveGame;
#endif
}

#include "game/MapObject.inl"

extern "C" s32 FindPlayerDismountPosition(PlayerCommands::Status* self) {
    MapObject object;
    Mtx rotation;
    Vec position;
    Vec heading;
    Vec offset;
    PlayerView* view = gRuntimeState;
    PlayerSave* save = gSaveGame;
    object.ConfigureDefault();
    object.kind = save->rooms[0];
    object.transformed = false;
    CopyVector(&object.heading, &save->directions[0]);

    CopyVector(&heading, &view->end);
    CopyVector(&position, &view->start);
    PSMTXRotRad(rotation, 'y', -1.57079637f);
    PSMTXMultVec(rotation, &heading, &heading);
    CopyVector(&offset, &heading);
    PSVECScale(&offset, &offset, -0.75f);
    PSVECAdd(&offset, &position, &position);
    object.transformed = false;
    CopyVector(&object.position, &position);
    if (gMapWorld->OnGround(&position) == true &&
        gMapWorld->CameraRegion(save->rooms[0], &position) == -1 && !object.CheckPosition()) {
        CopyVector(&self->position, &position);
        self->position.y = gMapWorld->GroundHeight(&position);
        return 0;
    }

    CopyVector(&heading, &view->end);
    CopyVector(&position, &view->start);
    PSMTXRotRad(rotation, 'y', 1.57079637f);
    PSMTXMultVec(rotation, &heading, &heading);
    CopyVector(&offset, &heading);
    PSVECScale(&offset, &offset, -0.75f);
    PSVECAdd(&offset, &position, &position);
    object.transformed = false;
    CopyVector(&object.position, &position);
    if (gMapWorld->OnGround(&position) == true &&
        gMapWorld->CameraRegion(save->rooms[0], &position) == -1 && !object.CheckPosition()) {
        CopyVector(&self->position, &position);
        self->position.y = gMapWorld->GroundHeight(&position);
        return 1;
    }
    return 3;
}

extern "C" {
void ResolvePlayerCommands(ActionChoices* self, s32 source, s32 targetId) {
    u32 target = targetId;
    PlayerSave* save = gSaveGame;
#ifdef AWL_HOST
    if ((target == PlayerCommands::ProductBox && !save->productStorage.CanChange(self->item, 1)) ||
        (target == PlayerCommands::CropBox && !save->cropStorage.CanChange(self->item, 1))) {
#else
    if ((target == PlayerCommands::ProductBox && !save->firstCheck.Accepts(self->item, 1)) ||
        (target == PlayerCommands::CropBox && !save->secondCheck.Accepts(self->item, 1))) {
#endif
        target = PlayerCommands::RejectedShipment;
    }
    if (target == 8) {
#ifdef AWL_HOST
        s32 actor = GetHorseId(&save->animals);
        if (static_cast<u32>(actor) >= sizeof(save->positions) / sizeof(save->positions[0]) ||
            IsMapPathBlocked(gMapWorld, save->rooms[0], &save->positions[0], &save->positions[actor])) {
#else
        s32 actor = GetHorseId(save->animals);
        if (IsMapPathBlocked(gMapWorld, save->rooms[0], &save->positions[0], &save->positions[actor])) {
#endif
            target = 0;
        }
    }
    const PlayerCommands::ActionPair& actions = playerCommands[source];
    self->aCommand = actions.a[target];
    self->yCommand = actions.y[target];
    if (s32(self->yCommand) == PlayerCommands::NorthAction &&
        !gMapWorld->InNorthArea(self->room, &self->position)) {
        self->yCommand = 0;
    }
    if (s32(self->aCommand) == PlayerCommands::PutDown) {
        Vec point = self->facing;
        PSVECScale(&point, &point, 0.65f);
        PSVECAdd(&point, &self->position, &point);
        if (!IsPutDownPositionClear(self->room, &point, &self->facing)) {
            self->aCommand = 0;
        }
    }
    if (s32(self->yCommand) == PlayerCommands::PutDown) {
        Vec point = self->facing;
        PSVECScale(&point, &point, 0.65f);
        PSVECAdd(&point, &self->position, &point);
        if (!IsPutDownPositionClear(self->room, &point, &self->facing)) {
            self->yCommand = 0;
        }
    }
    if (target == 47) {
        ItemLookup item(self->item);
        if ((item.record->flags & 2) && HasDialogueItemFlag(&item, 1)) {
            self->aCommand = PlayerCommands::Give;
        }
    }
    if (target == PlayerCommands::Mounted) {
        self->slot2Command = 102;
    } else if (self->carried == 0) {
        self->slot2Command = 101;
    } else {
        self->slot2Command = 0;
    }
}

s32 GetItemCommandSource(ActionChoices* self) {
    if (self->item == NoItem) {
        return 1;
    }
    ItemLookup item(self->item);
    s32 category = item.record->category;
    CropItem crop(self->item);
    if (self->item == 30) {
        return 29;
    }
    if (category == 29) {
        return 30;
    }
    if (self->item == 2) {
        return 28;
    }
    if (self->item == 3) {
        return 26;
    }
    if (self->item == 4) {
        return 27;
    }
    if (category == 21) {
        return 25;
    }
    if (self->item == 6) {
        return 16;
    }
    if (category == 19) {
        return 22;
    }
    if (GetGiftItemGroup(&item) == 4) {
        return 23;
    }
    if (category == Produce) {
        return 24;
    }
    if (category == Seed && s32(crop.record->generation) == 2) {
        return 15;
    }
    if ((item.record->flags & 2) || (item.record->flags & 4)) {
        return 21;
    }
    switch (self->item) {
    case 0x4F6:
    case 0x4F7:
        return 9;
    case 0x4F8:
    case 0x4F9:
        return 10;
    case 6:
        return 16;
    case 0x459:
        return 18;
    }
    switch (item.record->category) {
    default:
        return 0;
    case 1:
        return 5;
    case 2:
        return 6;
    case 3:
        return 7;
    case 4:
        return 8;
    case 6:
        return 11;
    case 7:
        return 12;
    case 17:
        return 13;
    case Seed:
        return 14;
    case 16:
        return 17;
    case 0:
    case 5:
    case 8:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 18:
    case 19:
    case 21:
    case 22:
    case 26:
    case 27:
    case 28:
    case 30:
        return 19;
    case 20:
        return 20;
    }
}

s32 GetCarriedActorCommandSource(ActionChoices* self) {
    switch (self->carried) {
    default:
        return 0;
    case 2:
        return 2;
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
        return 3;
    case 56:
    case 57:
    case 58:
    case 59:
    case 60:
        return 4;
    }
}

u8 CanCarryActorThroughMapChange(ActionChoices* self, const MapChangePoint* point) {
    u8 result = 0;
    switch (self->carried) {
    default:
    case 2:
        result = 1;
        break;
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
        if (point->record->flags & 8)
            result = 1;
        break;
    case 58:
    case 59:
        if (point->record->flags & 0x20)
            result = 1;
        break;
    case 56:
    case 57:
    case 60:
        if (point->record->flags & 4)
            result = 1;
        break;
    }
    return result;
}

s32 GetPlayerCommandTarget(ActionChoices* self, s32 mode, s32, const Vec*) {
    s32 result = 0;
    u32 variant;
    switch (mode) {
    default:
    case 0:
        variant = 0;
        break;
    case 2:
    case 3:
        variant = 1;
        break;
    case 1:
        variant = 2;
        break;
    }
    switch (self->id.kind) {
    default:
        result = 0;
        break;
    case 14:
        switch (self->id.index) {
        case 3:
            result = 20;
            break;
        case 4:
            result = 22;
            break;
        case 5:
            result = 24;
            break;
        case 6:
            result = 25;
            break;
        case 7:
            result = 21;
            break;
        case 8:
            result = 23;
            break;
        }
        break;
    case 15:
        switch (self->id.index) {
        case 9:
            result = 26;
            break;
        case 10:
            result = 24;
            break;
        }
        break;
    case 2:
    case 3:
        if (self->id.index == -1) {
            result = 0;
        } else if (variant == 1 && self->id.index == 71) {
            result = 5;
        } else {
            result = variant + 2;
        }
        break;
    case 1:
        result = 6;
        break;
    case 4:
        result = variant + 7;
        break;
    case 7:
        result = variant + 11;
        break;
    case 8:
        if (variant == 1 && self->id.index == 75) {
            result = 17;
        } else {
            result = variant + 14;
        }
        break;
    case 5:
    case 6:
    case 9:
    case 10:
        switch (self->id.index) {
        case 69:
            result = 19;
            break;
        case 68:
            result = 18;
            break;
        }
        break;
    case 16:
        switch (self->id.index) {
        case 11:
            result = 27;
            break;
        case 12:
            result = 28;
            break;
        }
        break;
    case 19:
        switch (self->id.index) {
        case 19:
            result = 29;
            break;
        case 20:
        case 21:
            result = 30;
            break;
        }
        break;
    case 20:
        switch (self->id.index) {
        case 22:
        case 23:
            result = 31;
            break;
        case 24:
        case 25:
        case 26:
            result = 32;
            break;
        case 27:
            result = 33;
            break;
        case 28:
            result = 34;
            break;
        case 29:
        case 30:
        case 31:
            result = 33;
            break;
        }
        break;
    case 21:
        switch (self->id.index) {
        case 32:
        case 33:
            result = 31;
            break;
        case 34:
        case 35:
        case 36:
            result = 32;
            break;
        case 37:
            result = 34;
            break;
        case 38:
            result = 34;
            break;
        case 39:
            result = 33;
            break;
        }
        break;
    case 22:
        switch (self->id.index) {
        case 40:
        case 41:
            result = 31;
            break;
        case 42:
        case 43:
            result = 35;
            break;
        case 44:
            result = 36;
            break;
        }
        break;
    case 23:
        result = 38;
        break;
    case 0:
        switch (self->id.index) {
        case 16:
            result = 39;
            break;
        default:
            result = 40;
            break;
        }
        break;
    case 25:
        result = 41;
        break;
    case 26:
        result = 41;
        break;
    case 27:
        switch (self->id.index) {
        case 51:
            result = 49;
            break;
        case 50:
            result = 50;
            break;
        }
        break;
    case 28:
        result = 52;
        break;
    case 30: {
        MapChangePoint point(self->id.index);
        if (point.Check(0, 0, 0)) {
            if (!(point.record->flags & 1)) {
                result = 57;
            } else if (point.record->flags & 2) {
                result = 53;
            } else {
                result = 55;
            }
        } else if (!(point.record->flags & 1)) {
            result = 58;
        } else if (point.record->flags & 2) {
            result = 54;
        } else {
            result = 56;
        }
    } break;
    case 31:
        if (MapChangePoint(self->id.index).Check(0, 0, 0)) {
            result = 59;
        } else {
            result = 60;
        }
        break;
    case 32:
        result = 63;
        break;
    case 34:
        result = 74;
        break;
    case 35:
        result = 75;
        break;
    case 36:
        result = 66;
        break;
    case 37:
        result = 67;
        break;
    case 38:
        result = 68;
        break;
    case 39:
        switch (self->id.index) {
        case 56:
            result = 69;
            break;
        case 57:
            result = 70;
            break;
        }
        break;
    case 40:
        switch (self->id.index) {
        case 58:
            result = 72;
            break;
        case 59:
            result = 71;
            break;
        }
        break;
    case 41:
        switch (self->id.index) {
        case 60:
            result = 43;
            break;
        case 61:
            result = 44;
            break;
        }
        break;
    case 42:
        switch (self->id.index) {
        case 62:
            result = 45;
            break;
        case 63:
            result = 46;
            break;
        }
        break;
    case 48:
        switch (self->id.index) {
        case 67:
            result = 84;
            break;
        case 66:
            result = 83;
            break;
        }
        break;
    case 43:
        result = 73;
        break;
    case 50:
        result = 62;
        break;
    case 33:
        switch (self->id.index) {
        case 51:
            result = 65;
            break;
        case 50:
            result = 64;
            break;
        }
        break;
    case 24:
        result = 61;
        break;
    case 17:
        result = 77;
        break;
    case 44:
        result = 79;
        break;
    case 45:
        result = 80;
        break;
    case 46:
        result = 78;
        break;
    case 11:
        result = 81;
        break;
    case 12:
        result = 82;
        break;
    case 47:
        switch (self->id.index) {
        case 64:
            result = 47;
            break;
        case 65:
            result = 48;
            break;
        }
        break;
    case 49:
        result = 85;
        break;
    }
    return result;
}

bool IsPutDownPositionClear(s32 room, const Vec* position, const Vec* direction) {
    MapObject object;
    object.ConfigureSmall(0);
    object.transformed = false;
    object.kind = room;
    CopyVector(&object.position, position);
    object.transformed = false;
    CopyVector(&object.heading, direction);
    if (object.CheckPosition()) {
        return false;
    }
    return true;
}
}
