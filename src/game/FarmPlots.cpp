#include "game/FarmPlots.h"
#include "game/Camera.h"
#include "game/TextureBlocks.h"

static char farmPath[] = "farm.gpl";

FarmPlots::FarmPlots() {
    Initialize();
}

FarmPlots::~FarmPlots() {
    Release();
}

void FarmPlots::Initialize() {
    LoadTexturedGpl(&resource, farmPath);
    CreateDisplayObject(&model, resource, 0, 0);
    count = 0;
    Vec first = {172.0f, 12.5f, 112.0f};
    AddField(first, 7, 5);
    Vec second = {193.0f, 12.5f, 112.0f};
    AddField(second, 5, 7);
    Vec third = {217.0f, 14.0f, 114.0f};
    AddField(third, 10, 14);
}

void FarmPlots::Release() {
    ReleaseDisplayObject(&model);
    CloseGpl(&resource);
}

void FarmPlots::AddField(const Vec& origin, int width, int depth) {
    int z, x;
    FarmPlot* plot;

    // Each column runs along the Z axis, with depth plots in the column.
    for (s32 i = 0; i < width * depth; ++i) {
        plot = &plots[count++];
        x = i / depth;
        z = i - x * depth;
        Vec point = {0.0f, 0.0f, 0.0f};
        point.x = origin.x + x;
        point.y = origin.y;
        point.z = origin.z + z;
        plot->SetPosition(point);
        plot->SetEdges(i / depth == 0, width - 1 == x, i % depth == 0, depth - 1 == i - x * depth);
    }
}

s32 FarmPlots::BeginUpdate(u32) {
    gTasks->DrawQueue::Register(this, 0x200E);
    return 0;
}

s32 FarmPlots::Draw(u32) {
    for (u32 i = 0; i < Count; ++i) {
        plots[i].Draw(model);
    }
    return 0;
}

void FarmPlot::SetPosition(const Vec& point) {
    position = point;
}

// The outside edge of a field has a wider margin than the shared seams.
void FarmPlot::SetEdges(bool minX, bool maxX, bool minZ, bool maxZ) {
    f32 left = position.x - (minX ? 0.05f : 0.001f);
    f32 right = 1.0f + position.x + (maxX ? 0.05f : 0.001f);
    translation.x = left;
    scale.x = right - left;
    f32 nearZ = position.z - (minZ ? 0.05f : 0.001f);
    f32 farZ = 1.0f + position.z + (maxZ ? 0.05f : 0.001f);
    translation.z = nearZ;
    scale.z = farZ - nearZ;
    translation.y = position.y;
    scale.y = 1.0f;
}

void FarmPlot::Draw(GplInstance* model) {
    Mtx transform;
    PSMTXScale(transform, scale.x, scale.y, scale.z);
    PSMTXTransApply(transform, model->Matrix(), translation.x, translation.y, translation.z);
    model->Draw(gCamera->View(), 0);
}
