#include "game/ActorModel.h"
#include "game/Singleton.h"
#include "game/Affection.h"

struct MapObjects;
struct MapMotion;
extern MapMotion* gMapMotion;

struct MapMotion : Singleton<MapMotion, &gMapMotion> {
    MapMotion();
    virtual ~MapMotion();
};

struct MotionState {
    f32 value;
    f32 target;
    f32 step;
};

struct MotionSetting {
    s32 object;
    s32 mode;
};

extern "C" {
MotionState mapMotionStates[24];
MotionSetting motionSettings[24] = {
    {0, 0},  {1, 0},  {2, 2},  {2, 1},  {3, 0},  {4, 0},
    {5, 0},  {6, 0},  {7, 0},  {8, 1},  {9, 0},  {10, 0},
    {11, 0}, {12, 1}, {13, 0}, {14, 0}, {15, 0}, {16, 1},
    {17, 0}, {18, 0}, {19, 0}, {20, 0}, {21, 0}, {22, 3},
};
MapObjects* lbl_80349450;
ActorModel* GetChapterMapObjectModel(void*, s32);
void ResetMapMotionStates(MapMotion*);
f64 floor(f64);
}

MapMotion::MapMotion() : Singleton<MapMotion, &gMapMotion>(this) {
    ResetMapMotionStates(this);
}

MapMotion::~MapMotion() {}

extern "C" void ResetMapMotionStates(MapMotion*) {
    for (s32 i = 0; i < 24; ++i) {
        MotionState& state = mapMotionStates[i];
        state.value = 0.0f;
        state.target = 0.0f;
        state.step = 0.0f;
    }
}

extern "C" void UpdateMapObjectMotions(MapMotion*) {
    Mtx matrix;
    for (s32 i = 0; i < 24; ++i) {
        MotionSetting& setting = motionSettings[i];
        MotionState& state = mapMotionStates[i];
        switch (setting.mode) {
        case 3:
            state.value += state.step;
            state.value -= (f32)floor(state.value);
            break;
        default: {
            f32 delta = state.target - state.value;
            if (delta > 0.0f) {
                state.value += state.step;
                if (state.value > state.target) {
                    state.value = state.target;
                }
            } else if (delta < 0.0f) {
                state.value -= state.step;
                if (state.value < state.target) {
                    state.value = state.target;
                }
            }
            break;
        }
        }
        ActorModel* model = GetChapterMapObjectModel(lbl_80349450, setting.object);
        f32 value = state.value;
        switch (setting.mode) {
        case 0:
            PSMTXRotRad(matrix, 'y', 0.017453292f * (-88.0f * value));
            model->SetCorrection(matrix, 1);
            break;
        case 1:
            PSMTXRotRad(matrix, 'y', 0.017453292f * (-88.0f * value));
            model->SetCorrection(matrix, 1);
            PSMTXRotRad(matrix, 'y', 0.017453292f * (88.0f * value));
            model->SetCorrection(matrix, 2);
            break;
        case 2:
            PSMTXRotRad(matrix, 'y', 0.017453292f * (-88.0f * value));
            model->SetCorrection(matrix, 3);
            break;
        case 3:
            PSMTXRotRad(matrix, 'x', 0.017453292f * (-360.0f * value));
            model->SetCorrection(matrix, 1);
            break;
        }
    }
}

Affection::Affection() : type(0), points(0), field1E(0) {
    flags.Clear();
}

Affection::~Affection() {}

extern const u8 lbl_8034B624[5];

extern "C" s32 GetPartnerAffectionLevel(const Affection* self) {
    s32 level = 0;
    for (s32 i = 0; i < 5; i++) {
        if (self->points < lbl_8034B624[i]) {
            break;
        }
        level++;
    }
    return level;
}
