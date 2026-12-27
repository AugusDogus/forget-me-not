#include "game/Field.h"
#include "game/Light.h"
#include "game/LinkProtocol.h"
#include "game/LinkWorker.h"

struct MaterialState;

extern "C" {

extern u32 lbl_80348B68;
extern u32 lbl_80348B70;
extern u32 lbl_80349544;

void SetLightPosition(Light* self, f32 x, f32 y, f32 z) {
    self->position.x = x;
    self->position.y = y;
    self->position.z = z;
}

void SetLightDirection(Light* self, f32 x, f32 y, f32 z) {
    self->direction.x = x;
    self->direction.y = y;
    self->direction.z = z;
}

void ClearTevSwapMask() { lbl_80349544 = 0; }

void SetAlphaLightMode(u32 value) { alphaLightMode = value; }

void DisableDisplayLighting() { lightingEnabled = false; }

u32 GetSpecularLightMask() { return specularLightMask; }

// The item check for child dialogue 91 through 94 always fails in this release.
bool HasReservedChildItemReply(s32) { return false; }

u8 IsLinkProtocolDone(const LinkProtocol* self) { return self->done; }

u32 GetLinkProtocolResult(const LinkProtocol* self) { return self->result; }

void EnterLinkConfirmation() {}

void UpdateLinkFinishedStage() {}

void EnterLinkErrorStage() {}

u32 GetLinkPeerResponse(const LinkProtocol* self) { return self->header->response; }

void SetupLinkConnectStage() {}

s32 PollLinkConnectStage() { return 0; }

void DrawLinkConnectStage() {}

void SetupLinkHeaderExchange() {}

s32 PollLinkHeaderExchange() { return 0; }

void DrawLinkHeaderExchange() {}

void SetupLinkReplyCheck() {}

s32 PollLinkReplyCheck() { return 0; }

void DrawLinkReplyCheck() {}

void SetupLinkConfirmation() {}

s32 PollLinkConfirmation() { return 0; }

void DrawLinkConfirmation() {}

void SetupLinkDecisionStage() {}

s32 PollLinkDecisionStage() { return 0; }

void DrawLinkDecisionStage() {}

void SetupLinkDataExchange() {}

s32 PollLinkDataExchange() { return 0; }

void DrawLinkDataExchange() {}

void SetupLinkFinishedStage() {}

s32 PollLinkFinishedStage() { return 0; }

void DrawLinkFinishedStage() {}

void SetupLinkErrorStage() {}

s32 PollLinkErrorStage() { return 0; }

void DrawLinkErrorStage() {}

u32 GetLocalLinkGameCode() { return lbl_80348B68; }

u32 GetFirstRemoteLinkGameCode() { return lbl_80348B70; }

u32 GetSecondRemoteLinkGameCode() { return lbl_80348B70; }

u8* GetLinkPacketHeader(u8* self) { return self + 2 * sizeof(u8*); }

u8* GetOutgoingLinkBuffer(const void* self) { return Field<u8*>(self, 0); }

s32 GetOutgoingLinkSize() { return 0x2F; }

u8* GetIncomingLinkBuffer(const void* self) { return Field<u8*>(self, sizeof(u8*)); }

s32 GetIncomingLinkSize() { return 0x2B; }

void FinalizeGbaLinkWorker() {}

u32 GetGbaLinkError() { return gGbaLinkWorker->lastError; }

void RequestLinkWorkerCancellation(LinkWorker* worker) { worker->cancel = true; }

void UpdateFoamSurface() {}

void SetWaveLayerMode(void* self, u32 value) { Field<u32>(self, 0xA0) = value; }

void DefaultShaderEffectUpdate() {}

void SetFoamLayerPhase(void* self, u32 value) { Field<u32>(self, 8) = value; }

void KeepDualChannelShadowMaterial(MaterialState*) {}

void KeepTexturedShadowMaterial(MaterialState*) {}

void KeepRedChannelShadowMaterial(MaterialState*) {}

} // extern "C"
