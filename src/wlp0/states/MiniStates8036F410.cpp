#include "wlp0/states/MiniStates8036F410.h"

typedef MiniStates8036F410 Owner;

StateEntry<MiniStates8036F410, 2> miniStates8036F410Table[] = {
    {&Owner::StartBoardPlayerDefaultMotion, {&Owner::UpdateBoardPlayerDefaultAnimation}},
    {&Owner::SaveBoardPlayerStateForPause, {&Owner::fn_1_E3E4}},
    {&Owner::fn_1_E3EC, {&Owner::fn_1_E3F0}},
    {&Owner::StartBoardPlayerDialogueMotion, {&Owner::UpdateBoardPlayerDialogueAnimation}},
};
