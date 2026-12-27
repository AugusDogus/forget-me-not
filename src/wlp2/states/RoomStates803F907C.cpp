#include "wlp2/states/RoomStates803F907C.h"

typedef RoomStates803F907C Owner;

StateEntry<RoomStates803F907C, 5> roomStates803F907CTable[] = {
    {&Owner::InitializeHybridPlantPose, {&Owner::ResumeHybridPlantAfterFade, &Owner::fn_3_BE84, &Owner::fn_3_BFD0, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::EnterHybridPlantIdle, {&Owner::UpdateHybridPlantIdle, &Owner::fn_3_C024, &Owner::fn_3_C154, &Owner::HandleHybridPlantInteraction}},
    {&Owner::StartHybridPlantSway, {&Owner::FinishHybridPlantSway, &Owner::AdvanceHybridPlantSway, &Owner::fn_3_C1F0, &Owner::HandleHybridPlantInteraction}},
    {&Owner::PlayAlternateHybridIdle, {&Owner::FinishAlternateHybridIdle, &Owner::fn_3_C23C, &Owner::fn_3_C294, &Owner::HandleHybridPlantInteraction}},
    {&Owner::PrepareHybridPlantDialogue, {&Owner::fn_3_C34C, &Owner::fn_3_C344, &Owner::fn_3_C354, &Owner::HandleHybridPlantTurnRequest}},
    {&Owner::fn_3_C35C, {&Owner::FinishHybridPlantTurn, &Owner::TurnHybridPlantTowardPlayer, &Owner::fn_3_C3D0, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::OpenHybridPlantDialogue, {&Owner::UpdateHybridPlantDialogue, &Owner::fn_3_C470, &Owner::fn_3_C500, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::ShowHybridHeldItemPrompt, {&Owner::HandleHybridHeldItemChoice, &Owner::fn_3_C5E4, &Owner::fn_3_C680, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::ShowHybridHeldItemClosing, {&Owner::fn_3_C718, &Owner::fn_3_C710, &Owner::ResumeAfterHybridHeldItemDialogue, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::ShowHybridClosingMessage, {&Owner::fn_3_C874, &Owner::fn_3_C86C, &Owner::ResumeAfterHybridClosingMessage, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::PrepareHybridCrossingSelection, {&Owner::RequestHybridParentSelection, &Owner::fn_3_CA50, &Owner::fn_3_CB54, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::ResolveHybridCrossing, {&Owner::BeginHybridParentEvents, &Owner::fn_3_CBF4, &Owner::fn_3_CC24, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::StartFirstHybridParentEvent, {&Owner::CheckFirstHybridParent, &Owner::fn_3_CC80, &Owner::fn_3_CD20, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::StartSecondHybridParentEvent, {&Owner::CheckSecondHybridParent, &Owner::fn_3_CDA4, &Owner::fn_3_CE60, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::StartHybridCrossingResultEvent, {&Owner::FinishHybridCrossingResultEvent, &Owner::fn_3_CEF4, &Owner::fn_3_CF58, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::ShowHybridCrossingResult, {&Owner::CollectHybridCrossingResult, &Owner::fn_3_CFC8, &Owner::fn_3_D074, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::StartHybridCropNamingFade, {&Owner::RequestHybridCropNaming, &Owner::fn_3_D0F0, &Owner::fn_3_D34C, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::ShowHybridCrossingFailure, {&Owner::AdvanceHybridCrossingFailure, &Owner::fn_3_D3C4, &Owner::fn_3_D460, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::StartHybridParentReturn, {&Owner::AdvanceHybridParentReturn, &Owner::fn_3_D4BC, &Owner::fn_3_D5A8, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::ShowHybridRucksackFullMessage, {&Owner::FinishHybridRucksackFullMessage, &Owner::fn_3_D638, &Owner::fn_3_D684, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::PromptAnotherHybridCrossing, {&Owner::HandleHybridCrossingRepeatChoice, &Owner::fn_3_D6E4, &Owner::fn_3_D764, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::PrepareHybridCropInspection, {&Owner::RequestHybridInspectionSelection, &Owner::fn_3_D854, &Owner::fn_3_D958, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::StartHybridInspectionItemEvent, {&Owner::CheckHybridInspectionItem, &Owner::fn_3_D9A8, &Owner::fn_3_DA54, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::StartHybridCropAppraisalEvent, {&Owner::FinishHybridCropAppraisalEvent, &Owner::fn_3_DAA4, &Owner::fn_3_DB08, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::ShowHybridInspectionResult, {&Owner::FinishHybridInspectionResult, &Owner::fn_3_DBA8, &Owner::fn_3_DC24, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::ShowHybridInspectionRejection, {&Owner::FinishHybridInspectionRejection, &Owner::fn_3_DC94, &Owner::fn_3_DCE0, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::StartHybridInspectionItemReturn, {&Owner::FinishHybridInspectionItemReturn, &Owner::fn_3_DD58, &Owner::fn_3_DE14, &Owner::IgnoreHybridPlantInteraction}},
    {&Owner::PromptAnotherHybridInspection, {&Owner::HandleHybridInspectionRepeatChoice, &Owner::fn_3_DE74, &Owner::fn_3_DEF4, &Owner::IgnoreHybridPlantInteraction}},
};
