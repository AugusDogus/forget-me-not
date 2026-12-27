#include "game/ActorSpeed.h"
#include "game/MotionActor.h"
#include "game/RoomGroup.h"

struct CurrentScene {
    u8 field00[0x5C];
    s32 actorId;
    u8 field60[8];
    RoomId room;

    RoomId Room() const {
        return room;
    }
};

extern "C" {
extern CurrentScene* gSceneController;
bool CanHideDog(MotionActor*);
void BeginHiddenDogMotion(MotionActor*);
}

s32 MotionActor::BeginUpdate(u32 events) {
    s32 result = 0;
    if (events & 0x800) {
        if (!CanHideDog(this)) {
            if (gSceneController->actorId != 39) {
                result = (this->*lbl_802C80C0[state].update)(events);
            }
            hidden = false;
        } else {
            if (!hidden) {
                BeginHiddenDogMotion(this);
            }
            hidden = true;
            result = 0;
        }
    } else {
        if (hidden == true) {
            reinterpret_cast<SimpleMotion*>(this)->Restore();
        }
        hidden = false;
        if (events & 4) {
            TickMinute();
        }
        if (events & 8) {
            TickHour();
        }
        if (gSceneController->actorId != 39) {
            result = (this->*lbl_802C80C0[state].update)(events);
        }
    }
    if (!hidden) {
        switch (state) {
        case 17:
        case 18:
        case 27:
        case 28:
            pose.SetPosition(gSaveGame->Position(0));
            break;
        }
        const Vec& position = pose.Position();
        SetActorLocation(*this, pose.room, &position);
        SetHeading(pose.Direction());
        gSaveGame->SetPosition(39, pose.room, pose.Position());
        gSaveGame->SetDirection(39, pose.Direction());
        gSaveGame->SetPosition(40, pose.room, pose.Position());
        gSaveGame->SetDirection(40, pose.Direction());
    }
    if (gSceneController->Room() == pose.room) {
        gTasks->UpdateQueue::Register(this, 0x1020);
    }
    return result;
}
