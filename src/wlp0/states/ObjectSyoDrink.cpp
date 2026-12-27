#include "wlp0/states/ObjectSyoDrink.h"

typedef ObjectSyoDrink Owner;

StateEntry<ObjectSyoDrink, 2> objectSyoDrinkTable0[] = {
    {&Owner::StartDrinkPlayerIdle, {&Owner::UpdateDrinkPlayerIdle}},
    {&Owner::PauseDrinkPlayer, {&Owner::fn_1_EE5C}},
    {&Owner::ResumeDrinkPlayer, {&Owner::fn_1_EE7C}},
    {&Owner::StartDrinkPlayerTilt, {&Owner::UpdateDrinkPlayerTilt}},
    {&Owner::StartDrinkPlayerHold, {&Owner::UpdateDrinkPlayerHold}},
    {&Owner::StartDrinkPlayerReturnToIdle, {&Owner::UpdateDrinkPlayerReturnToIdle}},
    {&Owner::StartDrinkPlayerFinalTilt, {&Owner::UpdateDrinkPlayerFinalTilt}},
    {&Owner::StartDrinkPlayerReturnToHold, {&Owner::UpdateDrinkPlayerReturnToHold}},
};

char drinkPlayerSource[20] = "ObjectSyoDrink.cpp";

StateEntry<ObjectSyoDrink, 2> objectSyoDrinkTable1[] = {
    {&Owner::StartDrinkGuideStandingMotion, {&Owner::UpdateDrinkGuideStandingMotion}},
    {&Owner::StartDrinkGuideWalk, {&Owner::UpdateDrinkGuideWalk}},
};
