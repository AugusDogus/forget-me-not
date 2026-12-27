#include "game/CameraPreset.h"
#include "wlp0/states/SceneDrink.h"

#include "game/Directions.h"

Vec SceneDrinkNorth = axisNorth;
Vec SceneDrinkSouth = axisSouth;
Vec SceneDrinkWest = axisWest;
Vec SceneDrinkEast = axisEast;

typedef SceneDrink Owner;

CameraPreset drinkCamera = {
    {0.7533f, 0.8718f, -4.6021f},
    {0.0f, 0.0f, 0.0f},
    {-0.13242336f, -1.5707964f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    4.2522f, 1.3333334f, 20.0f, 1.0f, 1024.0f,
};

CameraPreset drinkCameraSide = {
    {0.7533f, 0.8718f, -4.6021f},
    {0.0f, 0.0f, 0.0f},
    {-0.13242336f, -0.61086524f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    6.0f, 1.3333334f, 20.0f, 1.0f, 1024.0f,
};

char drinkSource[16] = "SceneDrink.cpp";

StateEntry<SceneDrink, 2> sceneDrinkTable[] = {
    {&Owner::InitializeDrinkRound, {&Owner::UpdateDrinkIntro}},
    {&Owner::PauseDrinkRound, {&Owner::HandleDrinkPauseInput}},
    {&Owner::ResumeDrinkRound, {&Owner::UpdateDrinkRound}},
    {&Owner::StartDrinkRound, {&Owner::UpdateDrinkRound}},
    {&Owner::BeginDrinkResultsDelay, {&Owner::PollDrinkResultsDelay}},
    {&Owner::BeginDrinkResults, {&Owner::UpdateDrinkResults}},
    {&Owner::RecordDrinkWin, {&Owner::ExitAfterDrinkWin}},
    {&Owner::RecordDrinkLoss, {&Owner::ExitAfterDrinkLoss}},
    {&Owner::StartDrinkSceneFadeIn, {&Owner::PollDrinkSceneFadeIn}},
    {&Owner::StartDrinkSceneFadeOut, {&Owner::FinishDrinkSceneExit}},
};
