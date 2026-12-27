#include "game/states/FarmWorkStates.h"

typedef FarmWorkStates Owner;

StateEntry<FarmWorkStates, 5> farmWorkStatesTable[] = {
    {&Owner::EnterFishingActorIdleState, {&Owner::fn_80170C88, &Owner::fn_80170C90, &Owner::fn_80170C98, &Owner::HandleFishingBobberCommand}},
    {&Owner::BeginFishingBobberCast, {&Owner::UpdateFishingBobberCast, &Owner::CheckFishingBobberLanding, &Owner::fn_80170F40, &Owner::HandleFishingBobberCommand}},
    {&Owner::BeginFishingBobberSettling, {&Owner::UpdateFishingBobberSettling, &Owner::CheckFishingBobberSettled, &Owner::fn_8017108C, &Owner::HandleFishingBobberCommand}},
    {&Owner::BeginFishingBobberDrift, {&Owner::UpdateFishingBobberDrift, &Owner::fn_80171234, &Owner::fn_8017123C, &Owner::HandleFishingBobberCommand}},
    {&Owner::BeginBobberNibble, {&Owner::UpdateBobberNibble, &Owner::CheckBobberNibbleFinished, &Owner::fn_80171380, &Owner::HandleFishingBobberCommand}},
    {&Owner::BeginBobberBite, {&Owner::UpdateBobberBite, &Owner::CheckBobberBiteFinished, &Owner::fn_801715F8, &Owner::HandleFishingBobberCommand}},
    {&Owner::BeginHookedFishMotion, {&Owner::UpdateHookedFishMotion, &Owner::fn_801718EC, &Owner::fn_801718F4, &Owner::HandleFishingBobberCommand}},
    {&Owner::BeginCaughtFishReturn, {&Owner::UpdateCaughtFishReturn, &Owner::fn_80171AA8, &Owner::fn_80171AB0, &Owner::HandleFishingBobberCommand}},
    {&Owner::BeginMissedFishBobberReturn, {&Owner::UpdateMissedFishBobberReturn, &Owner::fn_80171C64, &Owner::fn_80171C6C, &Owner::HandleFishingBobberCommand}},
    {&Owner::EnterFishingActorHiddenState, {&Owner::fn_80171C80, &Owner::fn_80171C88, &Owner::fn_80171C90, &Owner::HandleFishingBobberCommand}},
};
