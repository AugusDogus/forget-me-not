#include "game/PlayerDirections.inl"
#include "game/PlayerFields.h"
#include "game/Item.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/VectorMath.h"
#include "game/TargetEvent.h"

inline TargetEvent::~TargetEvent() {}

#ifdef AWL_HOST
#include "game/AnimalActors.h"
#include "game/PlayerCommands.inl"
#include "game/Scene.h"
#else
struct CommandState {
    u8 data[0x574];
    bool field574;
};
#endif

struct DropPose {
    Vec position;
    Vec heading;
    f32 distance;
};

extern "C" {
void DecrementWateringCanCharge(void*, s32);
#ifndef AWL_HOST
s32 GetBaseToolId(s32);
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
#endif
void FindPlayerItemDropPose(void*, DropPose*);
f32 ComputeDistanceSquareRoot(f32);
#ifdef AWL_HOST
s32 FindCalfId(AnimalData*);
s32 GetAnimalIdForActor(AnimalActors*, s32);
s32 GetActorIdForAnimal(AnimalActors*, s32);
#else
void ConstructItemActionChoices(ActionChoices*, s32, const Vec*, const Vec*, s32, s32, s32, s32, ItemId);
void ConstructCarriedActorActionChoices(ActionChoices*, s32, const Vec*, const Vec*, s32, s32, s32, s32, CarriedActorId);
void UpdateCommandSlotIcon(void*, s32, s32);
s32 FindCalfId(void*);
s32 GetAnimalIdForActor(void*, s32);
s32 GetActorIdForAnimal(void*, s32);
#endif
void* StartItemMotion(void*, void*);
f32 SetJumpArcForDistance(void*, f32);
void SetDialogueNumber(void*, s32, s32);
s32 TryStartEventIfAllowed(void*, s32, s32, s32);
u8 TryStartMatchingEvent(void*, s32, s32, s32);
u8 CanFishAtCastPoint(void*, const Vec*, const Vec*);
extern u32 padCopyStatus[];
extern u32 lbl_80346A58;
extern u32 lbl_80346A5C;
extern void* gFishingManager;
extern void* gEventManager;
extern void* gDialogTask;
#ifndef AWL_HOST
void SetMotionSequenceSpeed(s32, f32);
extern CommandState* gRuntimeState;
extern void* gAnimalActors;
extern u8* gSaveGame;
extern void* gSceneController;
#endif
}

namespace {
#ifdef AWL_HOST
typedef PlayerActor Actor;
using PlayerCommands::Advance;
using PlayerCommands::Count;
using PlayerCommands::SetCommand;
using PlayerCommands::SetPlacement;

inline s32 Send(Actor* self, s32 to, s32 kind, saddr data = 0, s32 item = 0) {
    TargetEvent event(to, self->id, kind, data, item);
    return SendActorMessage(&event);
}
#else
struct Actor {
    u8 data[0x14];
    PlayerCommands::ActorInfo* info;
    u8 data18[0x4C - 0x18];
    Vec position;
    Vec direction;
    s32 room;
    u8 data68[0xBC - 0x68];
    s32 model;
    u8 dataC0[0xDC - 0xC0];
    u8 commands[0x128 - 0xDC];
    u32 command[4];
    u8 data138[0x1350 - 0x138];
    u8 flag;
    u8 data1351[0x135C - 0x1351];
    PlayerCommands::Status* status;
    u8 data1360[0x1384 - 0x1360];
    u32 events;
    s32 target;
    PlayerTarget targetId;
    u8 data1394[0x140C - 0x1394];
    Vec destination;
    Vec points[2];
    u8 side;
    u8 data1431[0x1460 - 0x1431];
    Vec start;
    Vec velocity;
    u8 data1478[0x1494 - 0x1478];
    f32 duration;
    u8 data1498[0x14AC - 0x1498];
    s32 guideTarget;
    u8 data14B0[0x14C0 - 0x14B0];
    s32 message;
    s32 argument;
};

inline s32 Send(Actor* self, s32 to, s32 kind, saddr data = 0, s32 item = 0) {
    TargetEvent event(to, self->info->id, kind, data, item);
    return SendActorMessage(&event);
}

inline void SetCommand(Actor* self, s32 slot, u32 command) {
    self->command[slot] = command;
    UpdateCommandSlotIcon(self->commands, slot, command);
}

inline void Advance(Actor* self, s32 next) {
    StopPlayerMovement(self, 1);
    SetMotionSequenceSpeed(self->model + 0x54, 1.0f);
    ChangePlayerState(self, next);
}

inline void SetPlacement(Actor* self, PlayerCommands::Placement& pose) {
    pose.room = self->room;
    CopyVector(&pose.position, &self->direction);
    PSVECScale(&pose.position, &pose.position, 0.65f);
    PSVECAdd(&pose.position, &self->position, &pose.position);
    CopyVector(&pose.heading, &self->direction);
}

#endif

struct Direction {
    Vec heading;
    s32 level;
};

inline s32 Category(s32 item) {
    return itemTable[item].category;
}

inline int IsCategory(s32 item, s32 c) {
    return Category(item) == c;
}

#ifndef AWL_HOST
inline s32 Count(s32 item) {
    s32 index = GetBaseToolId(item) - 0x4EC;
    return Field<s16>(gSaveGame + 0x27E4C, index * 2);
}
#endif
} // namespace

extern "C" void DispatchPlayerInteractionCommands(Actor* self) {
    s32 carried, item;
    if (self->events & 0x800) {
        return;
    }
#ifdef AWL_HOST
    if (gSceneController->currentMode == 1 && self->status->carried != 0 &&
#else
    if (Field<s32>(gSceneController, 0x68) == 1 && self->status->carried != 0 &&
#endif
        self->status->carried != 2) {
        Vec* source = &self->position;
        if (!gMapWorld->InFarm(self->room, source)) {
            s32 side = gMapWorld->FarmSide(self->room, source);
            DropPose pose = {*source, unitZ, 4.0f};
            // This path assumes a farm exit through side 0 or 1.
            Vec offset;
            switch (side) {
            case 0:
                CopyVector(&pose.heading, &axisNorth);
                if (source->x >= 194.0f) {
                    CopyVector(&offset, &axisNorthWest);
                } else {
                    CopyVector(&offset, &axisNorthEast);
                }
                break;
            case 1:
                CopyVector(&pose.heading, &axisEast);
                if (source->z >= 155.0f) {
                    CopyVector(&offset, &axisNorthEast);
                } else {
                    CopyVector(&offset, &axisSouthEast);
                }
                break;
            }
            PSVECAdd(&pose.position, &offset, &pose.position);
            pose.position.y = gMapWorld->GroundHeight(&pose.position);
            Send(self, self->status->carried, 0x14, reinterpret_cast<saddr>(&pose));
            ChangePlayerState(self, 0x90);
            return;
        }
    }

    item = self->status->item;
    carried = self->status->carried;
    Vec position, heading;
    s32 target, kind = 0, mode;
    PlayerTarget id(-1, -1);
    u8 found;
    if (IsCategory(item, 1) || IsCategory(item, 2) || IsCategory(item, 3) || IsCategory(item, 9) ||
        IsCategory(item, 16)) {
        u32 mask = 0xFE6;
        if (Category(item) != 2) {
            mask |= 0x10;
        }
        found = FindNearestActorTarget(gItemGroups, &target, &kind, &id, &position, &heading, &mode,
                            PLAYER_COMMAND_FIELD(self, group, info->room), mask, &PLAYER_FIELD(self, position, Vec, 0x4C),
                            &PLAYER_FIELD(self, direction, Vec, 0x58), 0.785398163f, 0.51f, 1.3f);
        if (!found) {
            found = FindNearestActorTarget(gItemGroups, &target, &kind, &id, &position, &heading, &mode,
                                PLAYER_COMMAND_FIELD(self, group, info->room), 0x18,
                                &PLAYER_FIELD(self, position, Vec, 0x4C), &PLAYER_FIELD(self, direction, Vec, 0x58),
                                0.785398163f, 0.0f, 3.0f);
        }
    } else {
        found = FindNearestActorTarget(gItemGroups, &target, &kind, &id, &position, &heading, &mode,
                            PLAYER_COMMAND_FIELD(self, group, info->room), 0x18, &PLAYER_FIELD(self, position, Vec, 0x4C),
                            &PLAYER_FIELD(self, direction, Vec, 0x58), 0.785398163f, 0.0f, 3.0f);
        if (!found) {
            found = FindNearestActorTarget(gItemGroups, &target, &kind, &id, &position, &heading, &mode,
                                PLAYER_COMMAND_FIELD(self, group, info->room), 0x10,
                                &PLAYER_FIELD(self, position, Vec, 0x4C), &PLAYER_FIELD(self, direction, Vec, 0x58),
                                0.785398163f, 0.0f, 3.0f);
        }
    }
    if (!found && carried != 0) {
        target = carried;
    }
    if (self->guideTarget != 0) {
#ifdef AWL_HOST
        AnimalActors* table = gAnimalActors;
        s32 focus = FindCalfId(&gSaveGame->animals);
#else
        void* table = gAnimalActors;
        s32 focus = FindCalfId(gSaveGame + 0x27E60);
#endif
        s32 previous = GetAnimalIdForActor(table, self->guideTarget);
        if (previous != focus && id.index != -1) {
            self->targetId.kind = 2;
            ChangePlayerState(self, 0x99);
            return;
        }
    }
    u32 aCommand, yCommand, slot2Command;
    if (carried) {
#ifdef AWL_HOST
        ActionChoices choices(self->room, &self->position, &self->direction,
                              0, id.kind, id.index, mode, static_cast<CarriedActorId>(carried));
#else
        ActionChoices choices;
        ConstructCarriedActorActionChoices(&choices, self->room, &self->position, &self->direction,
                                           0, id.kind, id.index, mode, static_cast<CarriedActorId>(carried));
#endif
        aCommand = choices.aCommand;
        yCommand = choices.yCommand;
        slot2Command = choices.slot2Command;
    } else {
#ifdef AWL_HOST
        ActionChoices choices(self->room, &self->position, &self->direction,
                              0, id.kind, id.index, mode, static_cast<ItemId>(item));
#else
        ActionChoices choices;
        ConstructItemActionChoices(&choices, self->room, &self->position, &self->direction,
                                   0, id.kind, id.index, mode, static_cast<ItemId>(item));
#endif
        aCommand = choices.aCommand;
        yCommand = choices.yCommand;
        slot2Command = choices.slot2Command;
    }
    gRuntimeState->field574 = false;
    if (self->room == 1 && CanFishAtCastPoint(gFishingManager, &self->position, &self->direction)) {
        gRuntimeState->field574 = true;
        if (Category(item) == 4) {
            aCommand = 0x30;
        }
    }
#ifdef AWL_HOST
    if (!found && self->room == 1 && !gRuntimeState->field3F1 &&
#else
    if (!found && self->room == 1 && !Field<u8>(gRuntimeState, 0x3F1) &&
#endif
        gMapWorld->InWestArea(self->room, &self->position) && item == 0 && carried == 0) {
        aCommand = 0x31;
    }
    SetCommand(self, 0, aCommand);
    SetCommand(self, 1, 0);
    SetCommand(self, 3, yCommand);
    SetCommand(self, 2, slot2Command);
    PLAYER_COMMAND_FIELD(self, overlay.showSelection, flag) = 0;
    if (found && target >= 0x1A5 && target <= 0x277) {
        TargetEvent event(target, PLAYER_COMMAND_FIELD(self, id, info->id), 0x2D, 0, 0);
        SendActorMessage(&event);
    }
#ifdef AWL_HOST
    s32& targetKind = gRuntimeState->field564;
#else
    s32& targetKind = Field<s32>(gRuntimeState, 0x564);
#endif
    if (found) {
        targetKind = id.kind;
    } else {
        targetKind = 0x35;
    }
    self->target = target;
    self->targetId.kind = id.kind;
    self->targetId.index = id.index;

    s32 next;
    s32 result;
    if (padCopyStatus[2] & 0x100) {
        switch (aCommand) {
        case 4:
            result = Send(self, target, 6, -1);
            next = 0x92;
            break;
        case 3:
            target = carried;
            self->target = carried;
            // fall through
        case 1:
            result = Send(self, target, 6);
            next = 9;
            break;
        case 11:
            result = Send(self, target, 6);
            next = 0xC;
            break;
        case 2:
        case 5:
        case 12:
            result = Send(self, target, 6);
            next = 0x92;
            break;
        case 15: {
            s32 enabled = 1;
            if (Category(item) == 3 && static_cast<s16>(Count(item)) <= 0) {
                enabled = 0;
            }
            result = Send(self, target, 1, enabled, item);
            if (kind == 3 && result == 2) {
                TryStartEventIfAllowed(gEventManager, 0x14F, 0, 0);
                next = 0xF;
            } else {
                next = 0x79;
            }
            break;
        }
        case 18:
            result = Send(self, target, 1, 0, item);
            next = 0xAD;
            break;
        case 45:
            result = Send(self, target, 1, 1, item);
            next = 0xA6;
            break;
        case 16:
            result = Send(self, target, 1, 0, item);
            if (result == 0) {
                DecrementWateringCanCharge(self, item);
            }
            next = 0x94;
            break;
        case 38:
            result = Send(self, target, 1, 0, item);
            next = 0x7A;
            break;
        case 13: {
#ifdef AWL_HOST
            target = GetActorIdForAnimal(gAnimalActors, FindCalfId(&gSaveGame->animals));
#else
            void* table = gAnimalActors;
            target = GetActorIdForAnimal(table, FindCalfId(gSaveGame + 0x27E60));
#endif
            self->target = target;
            self->targetId.kind = 1;
        }
            // fall through
        case 14:
            result = Send(self, target, 4, 0, item);
            next = 0x81;
            break;
        case 27:
        case 28:
            result = Send(self, target, 3);
            next = 0x7B;
            break;
        case 26: {
            Direction direction;
            CopyVector(&direction.heading, &self->direction);
            direction.level = PLAYER_COMMAND_FIELD(self, status->farmingSkill.level, status->level);
            result = Send(self, target, 5, reinterpret_cast<saddr>(&direction));
            next = 0x7E;
            break;
        }
        case 21:
            result = Send(self, target, 7);
            if (mode != 3) {
                next = 0x10;
            } else {
                next = 0x11;
            }
            break;
        case 23:
        case 34:
        case 50: {
            s32 held;
            if (carried == 0 && item == 0) {
                held = 0;
            } else {
                held = 1;
            }
            result = Send(self, target, 0xA, held, item);
            next = 0x83;
            break;
        }
        case 24:
            self->message = 0x3B;
            self->argument = self->status->item;
            result = 0;
            if (static_cast<s32>(itemTable[self->status->item].category) == 3) {
                SetDialogueNumber(gDialogTask, 0, Count(self->status->item));
            }
            self->message = 0x3B;
            self->argument = self->status->item;
            next = 0x2A;
            break;
        case 51:
            next = 0x32;
            goto faceAndSendB;
        case 52:
            next = 0x3E;
            goto faceAndSendB;
        case 55:
            next = 0x3A;
            goto faceAndSendB;
        case 56:
            next = 0x48;
            goto faceAndSendB;
        case 59:
            next = 0x32;
            goto faceAndSendB;
        case 60:
            next = 0x3E;
            goto faceAndSendB;
        case 63:
        case 71:
        case 79:
            next = 0x32;
            goto faceAndSendB;
        case 64:
        case 72:
        case 80:
            next = 0x35;
            goto faceAndSendB;
        case 65:
        case 73:
        case 81:
            next = 0x3E;
            goto faceAndSendB;
        case 66:
        case 74:
        case 82:
            next = 0x42;
            goto faceAndSendB;
        case 87:
        case 89:
        case 91:
        case 93:
            next = 0x2F;
        faceAndSendB:
            {
                if (TryStartMatchingEvent(gEventManager, 4, id.index, 0)) {
                    result = 3;
                    break;
                }
                Mtx rotation;
                Vec facing;
                CopyVector(&self->destination, &position);
                CopyVector(&self->points[0], &heading);
                PSMTXRotRad(rotation, 'y', 3.1415927f);
                PSMTXMultVec(rotation, &heading, &facing);
                CopyVector(&self->direction, &facing);
                result = Send(self, target, 0xB);
                break;
            }
        case 53:
            next = 0x50;
            goto faceAndSendA;
        case 54:
            next = 0x5D;
            goto faceAndSendA;
        case 57:
            next = 0x58;
            goto faceAndSendA;
        case 58:
            next = 0x67;
            goto faceAndSendA;
        case 61:
            next = 0x50;
            goto faceAndSendA;
        case 62:
            next = 0x5D;
            goto faceAndSendA;
        case 67:
        case 75:
        case 83:
            next = 0x50;
            goto faceAndSendA;
        case 68:
        case 76:
        case 84:
            next = 0x53;
            goto faceAndSendA;
        case 69:
        case 77:
        case 85:
            next = 0x5D;
            goto faceAndSendA;
        case 70:
        case 78:
        case 86:
            next = 0x61;
            goto faceAndSendA;
        case 88:
        case 90:
        case 92:
        case 94:
            next = 0x4D;
        faceAndSendA:
            {
                if (TryStartMatchingEvent(gEventManager, 4, id.index, 0)) {
                    result = 3;
                    break;
                }
                Mtx rotation;
                Vec facing;
                CopyVector(&self->destination, &position);
                CopyVector(&self->points[0], &heading);
                PSMTXRotRad(rotation, 'y', 3.1415927f);
                PSMTXMultVec(rotation, &heading, &facing);
                CopyVector(&self->direction, &facing);
                result = Send(self, target, 0xA);
                break;
            }
        case 95:
            next = 0x6D;
            goto faceAndSendEither;
        case 96:
            next = 0x70;
        faceAndSendEither:
            {
                Mtx rotation;
                Vec facing;
                CopyVector(&self->destination, &position);
                CopyVector(&self->points[0], &heading);
                PSMTXRotRad(rotation, 'y', 3.1415927f);
                PSMTXMultVec(rotation, &heading, &facing);
                CopyVector(&self->direction, &facing);
                if (next == 0x6D) {
                    result = Send(self, target, 0xB);
                } else {
                    result = Send(self, target, 0xA);
                }
                break;
            }
        case 97:
            result = 0;
            next = 0x73;
            break;
        case 98: {
            CopyVector(&self->destination, &position);
            result = Send(self, target, 0xB);
            Vec point = self->position;
            if (point.x < -5.0f) {
                self->side = 0;
                next = 0xC2;
            } else if (point.x < -1.0f) {
                self->side = 0;
                next = 0xC6;
            } else if (point.x < 5.0f) {
                self->side = 1;
                next = 0xC6;
            } else {
                self->side = 1;
                next = 0xC2;
            }
            break;
        }
        case 99:
            result = 0;
            next = 0xCA;
            break;
        case 100:
            result = 0;
            next = 0xCB;
            break;
        case 7:
            result = Send(self, target, 0xD);
            next = 0x86;
            break;
        case 6:
            result = Send(self, target, 0xC);
            next = 0x85;
            break;
        case 29: {
            PlayerCommands::Placement pose;
            SetPlacement(self, pose);
            result = Send(self, carried, 0x10, reinterpret_cast<saddr>(&pose));
            next = 0x88;
            break;
        }
        case 44:
            result = Send(self, target, 2, 1, item);
            next = 0xA4;
            break;
        case 35:
            result = Send(self, target, 2, 1, item);
            next = 0x7D;
            break;
        case 36:
            result = Send(self, target, 3);
            next = 0x7B;
            break;
        case 37:
            result = Send(self, target, 3);
            next = 0xAA;
            break;
        case 19:
            result = Send(self, target, 0x16);
            next = 0x94;
            break;
        case 20:
            result = Send(self, target, 0x16, 1);
            next = 0x97;
            break;
        case 40: {
            const ItemInfo* held = &itemTable[self->status->item];
            if (!(held->flags & 8)) {
                result = 0;
                self->message = 0x33;
                u32 low = lbl_80346A58;
                u32 choice = low + NextRandom() % (lbl_80346A5C - low + 1);
                self->argument = choice + 2;
                next = 0x2A;
                break;
            }
        }
            // fall through
        case 41:
        case 42: {
            Vec velocity, start, end;
            CopyVector(&start, &self->position);
            CopyVector(&end, &position);
            start.y = end.y = 0.7f;
            PSVECSubtract(&end, &start, &velocity);
            f32 length = ComputeDistanceSquareRoot(PSVECSquareMag(&velocity));
            PSVECNormalize(&velocity, &velocity);
            PSVECScale(&velocity, &velocity, 0.2f);
            StartItemMotion(&self->start, &start);
            CopyVector(&self->velocity, &velocity);
            self->duration = SetJumpArcForDistance(&self->start, length);
            result = Send(self, target, 2, 1, item);
            switch (aCommand) {
            case 40:
            default:
                next = 0x9B;
                break;
            case 41:
                next = 0x9E;
                break;
            case 42:
                next = 0xA1;
                break;
            }
            break;
        }
        case 43:
            result = 0;
            next = 0xCD;
            break;
        case 48:
            result = 0;
            next = 0xE2;
            break;
        case 49:
            result = 0;
            next = 0xEB;
            break;
        default:
            result = 3;
            break;
        }

        switch (result) {
        case 0:
            Advance(self, next);
            break;
        case 1:
            break;
        case 2:
            self->target = FallbackActor;
            Advance(self, next);
            break;
        }
    } else if (padCopyStatus[2] & 0x800) {
        switch (yCommand) {
        case 39:
            result = 0;
            next = 0x26;
            break;
        case 31:
            target = carried;
            self->targetId.kind = 6;
            self->target = target;
            // fall through
        case 30:
            result = Send(self, target, 0x13);
            next = 0x89;
            break;
        case 25:
            if (static_cast<u32>(carried - 0x30) <= 6 || carried == 0x37) {
                DropPose pose;
                self->targetId.kind = 6;
                self->target = carried;
                FindPlayerItemDropPose(self, &pose);
                result = Send(self, carried, 0x12, reinterpret_cast<saddr>(&pose));
                next = 0x8D;
            } else {
                result = Send(self, target, 0x11);
                next = 0x8B;
            }
            break;
        case 6:
            result = Send(self, target, 0xC);
            next = 0x85;
            break;
        case 8:
            result = Send(self, target, 0xD);
            next = 9;
            break;
        case 9:
            result = Send(self, target, 0xE);
            next = 0xAF;
            break;
        case 29: {
            PlayerCommands::Placement pose;
            SetPlacement(self, pose);
            result = Send(self, carried, 0x10, reinterpret_cast<saddr>(&pose));
            next = 0x88;
            break;
        }
        default:
            result = 3;
            break;
        }

        switch (result) {
        case 0:
            Advance(self, next);
            break;
        case 1:
            break;
        case 2:
            self->target = FallbackActor;
            Advance(self, next);
            break;
        }
    }
}
