#include "wlp0/states/ObjectSyoMini.h"

typedef ObjectSyoMini Owner;

StateEntry<ObjectSyoMini, 2> objectSyoMiniTable0[] = {
    {&Owner::fn_1_BAA4, {&Owner::fn_1_BAB0}},
    {&Owner::PauseTombPlayer, {&Owner::HoldPausedTombPlayer}},
    {&Owner::BeginTombPlayerResume, {&Owner::UpdateTombPlayerResume}},
    {&Owner::EnterTombPlayerReady, {&Owner::UpdateTombPlayerReady}},
    {&Owner::BeginTombPlayerStep, {&Owner::UpdateTombPlayerStep}},
    {&Owner::BeginTombPlayerStepBack, {&Owner::UpdateTombPlayerStepBack}},
};

char miniPlayerSource[20] = "ObjectSyoMini.cpp";

StateEntry<MiniAction, 2> objectSyoMiniTable1[] = {
    {&MiniAction::HideTombGhost, {&MiniAction::fn_1_CEE4}},
    {&MiniAction::StartTombGhostFadeIn, {&MiniAction::UpdateTombGhostFadeIn}},
    {&MiniAction::StartTombGhostFadeOut, {&MiniAction::UpdateTombGhostFadeOut}},
    {&MiniAction::MarkTombGhostVisible, {&MiniAction::fn_1_D038}},
    {&MiniAction::HoldTombGhostForDialogue, {&MiniAction::fn_1_D04C}},
};
