#include "wlp0/states/MiniStates8037E2B8.h"

typedef MiniStates8037E2B8 Owner;

StateEntry<MiniStates8037E2B8, 2> miniStates8037E2B8Table[] = {
    {&Owner::fn_1_1A3B0, {&Owner::fn_1_1A3B4}},
    {&Owner::BeginOpponentBoardMoveSearch, {&Owner::UpdateOpponentBoardMoveSearch}},
    {&Owner::BeginOpponentBoardPairSearch, {&Owner::UpdateOpponentBoardPairSearch}},
    {&Owner::BeginOwnBoardMoveSearch, {&Owner::UpdateOwnBoardMoveSearch}},
    {&Owner::BeginOwnBoardPairSearch, {&Owner::UpdateOwnBoardPairSearch}},
    {&Owner::fn_1_1B4A4, {&Owner::fn_1_1B4A8}},
    {&Owner::fn_1_1B4B0, {&Owner::fn_1_1B4B4}},
    {&Owner::fn_1_1B4BC, {&Owner::fn_1_1B4C0}},
    {&Owner::BeginOpponentBoardEdgeScan, {&Owner::ScanOpponentBoardEdges}},
    {&Owner::fn_1_1B6CC, {&Owner::fn_1_1B6D0}},
    {&Owner::fn_1_1B4C8, {&Owner::fn_1_1B4CC}},
    {&Owner::fn_1_1B4D4, {&Owner::fn_1_1B4D8}},
    {&Owner::AdvanceBoardSearchPhase, {&Owner::fn_1_1B828}},
};
