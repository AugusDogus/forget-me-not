#include "wlp0/states/MiniCommon.h"

typedef MiniCommon Owner;

StateEntry<MiniCommon, 2> miniCommonTable0[] = {
    {&Owner::ResetMinigameTimer, {&Owner::IgnoreIdleMinigameTimerEvent}},
    {&Owner::PauseMinigameTimer, {&Owner::IgnorePausedMinigameTimerEvent}},
    {&Owner::StartMinigameTimer, {&Owner::UpdateMinigameTimer}},
    {&Owner::FinishMinigameTimer, {&Owner::IgnoreFinishedMinigameTimerEvent}},
};

char timerName[8] = "tokei";
char miniSource[16] = "minicommon.cpp";

StateEntry<MiniCommon, 2> miniCommonTable1[] = {
    {&Owner::ResetMinigameWaitTimer, {&Owner::IgnoreIdleMinigameWaitEvent}},
    {&Owner::StartMinigameWait, {&Owner::UpdateMinigameWait}},
};

char waitName[8] = "wait";

s32 (MiniCommon::*miniCommonTable2[])() = {
    &Owner::fn_1_180C,
    &Owner::fn_1_1810,
    &Owner::fn_1_1818,
    &Owner::fn_1_181C,
};
