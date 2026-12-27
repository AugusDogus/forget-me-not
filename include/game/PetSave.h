#ifndef GAME_PET_SAVE_H
#define GAME_PET_SAVE_H

#include "game/Directions.h"
#include "game/GameTime.h"
#include "game/SaveEntry.h"

struct PetSpawn {
    s32 room;
    Vec position;
    s32 angle;
    s32 id;
};

struct PetPose {
    s32 room;
    Vec position;
    Vec direction;
    s32 targetRoom;
    Vec target;
    Vec targetDirection;
    f32 speed;
    bool active;
    bool enabled;
#ifdef AWL_HOST
    struct MapObjectBase* field40;
#else
    s32 field40;
#endif
    s32 angle;
    s32 targetAngle;
    s32 field4C;
    s32 field50;

    PetPose()
        : room(1), position(origin), direction(unitZ), targetRoom(1), target(origin),
          targetDirection(unitZ), speed(0.1f), active(true), enabled(true), field40(0), angle(0),
          targetAngle(0), field50(-1) {}

    ~PetPose();

#ifdef AWL_HOST
    Vec Position() const { return position; }
    Vec Direction() const { return direction; }
    Vec Heading() const { return targetDirection; }
#endif

    void SetPosition(Vec point) {
        position = point;
    }
};

struct PetSave : virtual SaveEntry {
    PetSave();
    virtual ~PetSave();
    virtual void Serialize(void*);

    PetPose status;
    bool hidden;
    s32 state;
    s32 field64;
    s32 field68;
    s32 timer;
    s32 interval;
    u32 elapsed;
    u32 limit;
    bool expired;
    bool field7D;
    GameTime time;
    u8 variant;

    void Place(const PetSpawn* spawn);
};

#ifdef AWL_HOST
typedef struct PetController PetActor;
#else
struct PetActor {
    u8 data[0x188];
    PetPose status;
    bool hidden;
    s32 state;
    s32 field64;
    s32 field68;
    s32 timer;
    s32 interval;
    u32 elapsed;
    u32 limit;
    u8 variant;
    bool expired;
    bool field1FE;
    GameTime time;
};
#endif

#endif
