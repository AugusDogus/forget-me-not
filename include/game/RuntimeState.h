#ifndef GAME_RUNTIME_STATE_H
#define GAME_RUNTIME_STATE_H

#include "game/GameTime.h"
#include "game/Singleton.h"
#include "game/Directions.h"
#include "dolphin/types.h"
#include "game/Ledger.h"
#include "game/PetSave.h"
#ifdef AWL_HOST
#include "game/FishingSession.h"

struct ActorModel;
struct AnimalRecord;
struct ResidentSlot;
struct MotionSequence;
struct MotionActor;
struct PetController;
#endif

struct RuntimeResource {
    u8 fields[0x18];
    RuntimeResource();
    virtual ~RuntimeResource();
};

struct RuntimeCoordinates {
    s32 x;
    s32 y;
    s32 z;

    RuntimeCoordinates() {
        x = y = z = 0;
    }
};

extern "C" void UnsetGameTime(GameTime*);

struct RuntimeState;
extern RuntimeState* gRuntimeState;

struct RuntimeState : Singleton<RuntimeState, &gRuntimeState> {
    RuntimeState();
    virtual ~RuntimeState();

    s32 field04;
    s32 field08;
    s32 field0C;
    RuntimeCoordinates coordinates;
    s32 field1C;
    s32 field20;
    s32 field24;
    s32 field28;
    s32 field2C;
    s32 field30;
    s32 field34;
    s32 field38;
    s32 field3C;
    s32 field40;
    s32 field44;
    bool field48;
    bool field49;
    s32 field4C;
#ifdef AWL_HOST
    FishingData resource;
#else
    RuntimeResource resource;
#endif
    DailyStatement statement;
    s32 field390;
    s32 field394;
    s32 field398;
    s32 field39C;
    s32 values[7];
#ifdef AWL_HOST
    ResidentSlot* field3BC;
#else
    s32 field3BC;
#endif
    Vec start;
    Vec end;
    f32 field3D8;
    s32 field3DC;
#ifdef AWL_HOST
    AnimalRecord* field3E0;
#else
    s32 field3E0;
#endif
#ifdef AWL_HOST
    ActorModel* field3E4;
    MotionSequence* field3E8;
#else
    s32 field3E4;
    s32 field3E8;
#endif
    s32 field3EC;
    bool field3F0;
    bool field3F1;
    bool field3F2;
    bool field3F3;
    bool field3F4;
    bool field3F5;
    s32 field3F8;
#ifdef AWL_HOST
    MotionActor* field3FC;
    PetController* field400;
#else
    s32 field3FC;
    s32 field400;
#endif
    GameTime startTime;
    GameTime endTime;
    PetSave pets[2];
    bool field53C;
    s32 field540;
    bool field544;
    bool field545;
    bool field546;
    s32 field548;
    Vec position;
    Vec direction;
    s32 field564;
    s32 field568;
    bool field56C;
    f32 field570;
    u8 field574;
    bool field575;
    bool field576;
    bool field577;
    s32 field578;
    s32 field57C;
    s32 field580;
    s32 field584;
    s32 field588;
#ifdef AWL_HOST
    u8 modelChanged[8];
#else
    s32 field58C;
    s32 field590;
#endif
    bool field594;
#ifdef AWL_HOST
    // A native pointer at 0x3EC would overwrite the four adjacent field flags.
    ActorModel* carriedModel;
#endif
};

#endif
