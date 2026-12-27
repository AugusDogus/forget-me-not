#include "wlp0/states/SceneBoard.h"

typedef SceneBoard Owner;

StateEntry<SceneBoard, 2> sceneBoardTable[] = {
    {&Owner::OfferBoardTutorial, {&Owner::HandleBoardTutorialChoice}},
    {&Owner::PauseBoardGame, {&Owner::UpdateBoardPause}},
    {&Owner::ResumeBoardGame, {&Owner::fn_1_5160}},
    {&Owner::BeginBoardFadeIn, {&Owner::UpdateBoardFadeIn}},
    {&Owner::BeginBoardFadeOut, {&Owner::UpdateBoardFadeOut}},
    {&Owner::StartBoardTutorial, {&Owner::UpdateBoardTutorial}},
    {&Owner::BeginBoardTutorialIntro, {&Owner::UpdateBoardTutorialIntro}},
    {&Owner::AskToRepeatBoardTutorial, {&Owner::HandleBoardTutorialRepeat}},
    {&Owner::BeginBoardMatchIntro, {&Owner::UpdateBoardMatchIntro}},
    {&Owner::BeginRedBoardTurn, {&Owner::UpdateRedBoardTurn}},
    {&Owner::BeginBlueBoardTurn, {&Owner::UpdateBlueBoardTurn}},
    {&Owner::BeginBoardTimeout, {&Owner::UpdateBoardTimeout}},
    {&Owner::BeginFullBoardResults, {&Owner::UpdateFullBoardResults}},
    {&Owner::fn_1_6A6C, {&Owner::ExitBoardAfterResults}},
};
