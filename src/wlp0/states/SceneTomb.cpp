#include "wlp0/states/SceneTomb.h"

typedef SceneTomb Owner;

StateEntry<SceneTomb, 2> sceneTombTable[] = {
    {&Owner::BeginTombIntro, {&Owner::WaitForTombIntro}},
    {&Owner::PauseTombGame, {&Owner::HandleTombPauseInput}},
    {&Owner::ResumeTombGame, {&Owner::UpdateTombResume}},
    {&Owner::BeginTombGameplay, {&Owner::UpdateTombGameplay}},
    {&Owner::ShowTombScoreDialogue, {&Owner::WaitForTombScoreDialogue}},
    {&Owner::StartTombSuccessAction, {&Owner::UpdateTombSuccessAction}},
    {&Owner::StartTombTimeoutAction, {&Owner::UpdateTombTimeoutAction}},
    {&Owner::ShowTombTimeoutDialogue, {&Owner::WaitForTombTimeoutDialogue}},
    {&Owner::ShowTombSuccessDialogue, {&Owner::WaitForTombSuccessDialogue}},
    {&Owner::StartTombSuccessEffects, {&Owner::WaitForTombSuccessEffects}},
    {&Owner::StartTombFadeIn, {&Owner::WaitForTombFadeIn}},
    {&Owner::StartTombFadeOut, {&Owner::FinishTombFadeOut}},
};
