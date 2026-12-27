#ifndef WLP0_STATES_MINISTATES8036F410_H
#define WLP0_STATES_MINISTATES8036F410_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
#include "wlp0/MiniCostume.h"

struct MiniStates8036F410 : PositionedActor, Task {
    MiniStates8036F410(s32 slot, s32 character)
        : PositionedActor(1, 1, 0), state(0), savedAction(0), previous(0), expression(0),
          index(slot), face(character), enabled(false) {}

    s32 state, savedAction, previous, expression, index;
    MiniCostume costume;
    MiniMotion motion;
    MiniFace face;
    bool enabled;
#else
struct MiniStates8036F410 : StateObject<0xBC> {
#endif
    s32 StartBoardPlayerDefaultMotion();
    s32 UpdateBoardPlayerDefaultAnimation(StateEvent*);
    s32 SaveBoardPlayerStateForPause();
    s32 fn_1_E3E4(StateEvent*);
    s32 fn_1_E3EC();
    s32 fn_1_E3F0(StateEvent*);
    s32 StartBoardPlayerDialogueMotion();
    s32 UpdateBoardPlayerDialogueAnimation(StateEvent*);
};

extern StateEntry<MiniStates8036F410, 2> miniStates8036F410Table[];

#ifdef AWL_HOST
struct MiniOpponent : MiniStates8036F410 {
    explicit MiniOpponent(s32 slot);
    virtual ~MiniOpponent();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
};
#endif

#endif
