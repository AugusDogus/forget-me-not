#include "game/ActorModel.h"
#include "game/Camera.h"
#include "game/Field.h"

extern "C" {
double atan2(double, double);
void SetCharacterFaceExpression(void*, s32);
void ApplyCharacterFaceTextures(void*, ActorModel*, TexturePalette*, TexturePalette*, TexturePalette*);
void BeginShadowShader(s32);
void EndShadowShader();
MtxPtr GetCameraView(Camera*);

s32 DrawTombGuide(void* self) {
    ActorModel*& model = Field<ActorModel*>(self, 0xC0);
    Vec heading = Field<Vec>(self, 0x58);
    f32 angle = (f32)atan2(heading.x, heading.z);
    model->Pose()->SetEuler(0.0f, 57.29578f * angle, 0.0f);
    Vec position = Field<Vec>(self, 0x4C);
    model->Pose()->SetTranslation(position.x, position.y, position.z);
    model->Update();
    BeginShadowShader(1);
    model->Draw(GetCameraView(gCamera), 0);
    EndShadowShader();
    return 0;
}

void SetBoardPlayerExpression(u8* self, s32 expression) {
    if (expression != Field<s32>(self, 0xC8)) {
        Field<s32>(self, 0xC8) = expression;
        switch (expression) {
        case 0:
            SetCharacterFaceExpression(self + 0x1E4, 0);
            break;
        case 1:
            SetCharacterFaceExpression(self + 0x1E4, 12);
            break;
        case 2:
            SetCharacterFaceExpression(self + 0x1E4, 9);
            break;
        case 3:
            SetCharacterFaceExpression(self + 0x1E4, 3);
            break;
        case 4:
            SetCharacterFaceExpression(self + 0x1E4, 4);
            break;
        case 5:
            SetCharacterFaceExpression(self + 0x1E4, 7);
            break;
        case 6:
            SetCharacterFaceExpression(self + 0x1E4, 2);
            break;
        }
    }
}

s32 DrawBoardPlayer(u8* self) {
    ActorModel*& model = Field<ActorModel*>(self, 0xD4);
    Vec heading = Field<Vec>(self, 0x58);
    f32 angle = (f32)atan2(heading.x, heading.z);
    model->Pose()->SetEuler(0.0f, 57.29578f * angle, 0.0f);
    Vec position = Field<Vec>(self, 0x4C);
    model->Pose()->SetTranslation(position.x, position.y, position.z);
    model->Update();
    ApplyCharacterFaceTextures(self + 0x1E4, model, Field<TexturePalette*>(self, 0xE0),
                Field<TexturePalette*>(self, 0xE4), Field<TexturePalette*>(self, 0xDC));
    model->Draw(GetCameraView(gCamera), 0);
    return 0;
}
}
