#include "game/ActorSpeed.h"
#include "game/MotionActor.h"
#include "game/RoomGroup.h"

#ifdef AWL_HOST
#include "game/Scene.h"
#include "game/SaveGame.h"
#include "sdk/pets.h"
extern "C" s32 SetActorLocation(ItemGroup59&, s32, const Vec*);
#else
struct CurrentScene {
    u8 field00[0x5C];
    s32 currentScene;
    u8 field60[8];
    RoomId room;

    RoomId Room() const {
        return room;
    }
};
#endif

extern "C" {
#ifndef AWL_HOST
extern ActorLocations* gSaveGame;
extern CurrentScene* gSceneController;
#endif
bool CanHideDog(MotionActor*);
void BeginHiddenDogMotion(MotionActor*);
}

s32 MotionActor::BeginUpdate(u32 events) {
    s32 result = 0;
    if (events & 0x800) {
        if (!CanHideDog(this)) {
            if (gSceneController->currentScene != 39) {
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
        if (gSceneController->currentScene != 39) {
            result = (this->*lbl_802C80C0[state].update)(events);
        }
    }
    if (!hidden) {
        switch (state) {
        case 17:
        case 18:
        case 27:
        case 28:
#ifdef AWL_HOST
            pose.SetPosition(gSaveGame->positions[0]);
#else
            pose.SetPosition(gSaveGame->Position(0));
#endif
            break;
        }
        const Vec& position = pose.Position();
        SetActorLocation(*this, pose.room, &position);
        SetHeading(pose.Direction());
#ifdef AWL_HOST
        AwlSetPetLocation(39, pose.room, pose.position, pose.direction);
        AwlSetPetLocation(40, pose.room, pose.position, pose.direction);
    }
    if (gSceneController->currentMode == pose.room) {
#else
        gSaveGame->SetPosition(39, pose.room, pose.Position());
        gSaveGame->SetDirection(39, pose.Direction());
        gSaveGame->SetPosition(40, pose.room, pose.Position());
        gSaveGame->SetDirection(40, pose.Direction());
    }
    if (gSceneController->Room() == pose.room) {
#endif
        gTasks->UpdateQueue::Register(this, 0x1020);
    }
    return result;
}
