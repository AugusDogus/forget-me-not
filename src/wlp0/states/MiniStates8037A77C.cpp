#include "wlp0/states/MiniStates8037A77C.h"

typedef MiniStates8037A77C Owner;

StateEntry<MiniStates8037A77C, 2> miniStates8037A77CTable[] = {
    {&Owner::fn_1_188F4, {&Owner::fn_1_188F8}},
    {&Owner::StartBoardTutorialScript, {&Owner::fn_1_18958}},
    {&Owner::OpenBoardTutorialDialogue, {&Owner::AdvanceBoardTutorialDialogue}},
    {&Owner::ShowBoardTutorialPlayerCursor, {&Owner::UpdateBoardTutorialCursorDelay}},
    {&Owner::MoveBoardTutorialCursorToEdge, {&Owner::FinishBoardTutorialCursorMove}},
    {&Owner::PlayBoardTutorialMove, {&Owner::AdvanceBoardTutorialMove}},
    {&Owner::StartBoardTutorialCellFlash, {&Owner::AdvanceBoardTutorialCellFlashes}},
};
