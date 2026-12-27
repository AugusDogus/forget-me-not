#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "disc.h"
#include "game/Camera.h"
#include "game/FarmPlots.h"
#include "game/List.inl"

template struct ListNode<ScheduledTask>;
template struct ListNode<DrawTask>;
template struct ListNode<UpdateTask>;
template struct IntrusiveList<ScheduledTask>;
template struct IntrusiveList<DrawTask>;
template struct IntrusiveList<UpdateTask>;

Camera* gCamera;
static Mtx matrices[FarmPlots::Count];
static unsigned captured;
static bool recording;

void captureFarmMatrix(const Mtx matrix) {
    if (recording) {
        assert(captured < FarmPlots::Count);
        PSMTXCopy(matrix, matrices[captured++]);
    }
}

static void field(const FarmPlots& farm, int index, int width, int depth, Vec origin) {
    for (int x = 0; x < width; ++x) {
        for (int z = 0; z < depth; ++z, ++index) {
            const FarmPlot& plot = farm.plots[index];
            const Mtx& m = matrices[index];
            const f32 px = origin.x + x;
            const f32 pz = origin.z + z;
            assert(plot.position.x == px && plot.position.y == origin.y && plot.position.z == pz);
            // The translation is stored as f32 before applying the view matrix.
            const f32 left = static_cast<f32>(px - (x ? 0.001f : 0.05f));
            const f32 nearZ = static_cast<f32>(pz - (z ? 0.001f : 0.05f));
            assert(m[0][3] == left - 10);
            assert(m[1][3] == origin.y + 3);
            assert(m[2][3] == nearZ - 5);
            assert(m[1][1] == 1 && !m[0][1] && !m[0][2] && !m[2][0]);
            f32 right = px + 1 + (x + 1 == width ? 0.05f : 0.001f) - 10;
            f32 farZ = pz + 1 + (z + 1 == depth ? 0.05f : 0.001f) - 5;
            assert(std::fabs(m[0][3] + m[0][0] - right) < 0.00002f);
            assert(std::fabs(m[2][3] + m[2][2] - farZ) < 0.00002f);
        }
    }
}

void checkFarm(bool retail) {
    // Without a disc, use a single resident section with an empty command stream.
    GplAttribute positions = {nullptr, 0, GX_F32 << 4, 3};
    GplDisplay display = {};
    GplSection section = {&positions, nullptr, nullptr, nullptr, &display, 0};
    char name[] = "farm1_0";
    GplEntry entry = {&section, name};
    GeoPalette palette = {0xFFFFFFFF, 0, nullptr, 1, &entry};
    if (!retail) {
        addFile("farm.gpl", &palette, sizeof(palette));
    }

    Camera camera;
    Mtx view;
    PSMTXIdentity(view);
    PSMTXTransApply(view, view, -10, 3, -5);
    camera.SetView(view);
    TaskManager tasks;
    {
        FarmPlots farm;
        assert(farm.count == 210 && farm.model && farm.resource->ownPalette);
        assert(farm.model->section == farm.resource->palette->entries[0].section);
        if (retail) {
            assert(farm.resource->Count() == 7 && farm.resource->texture->Count() == 13);
            assert(farm.model->modifiers->items[0].texture == farm.resource->texture->Entry(1));
            assert(!std::strcmp(name, farm.resource->palette->entries[0].name));
        }
        tasks.Register(&farm, 0x1000);
        tasks.BeginUpdate(0);
        assert(farm.DrawTask::priority == 0x200E);
        captured = 0;
        recording = true;
        tasks.DrawQueue::Draw(0);
        recording = false;
        assert(captured == 210);
        field(farm, 0, 7, 5, {172, 12.5f, 112});
        field(farm, 35, 5, 7, {193, 12.5f, 112});
        field(farm, 70, 10, 14, {217, 14, 114});
    }
    assert(tasks.Scheduler::head.next == &tasks.Scheduler::tail);
    assert(tasks.DrawQueue::head.next == &tasks.DrawQueue::tail);
    checkFileSystem();
    if (retail) {
        std::printf("Verified %u farm plot transforms with the retail model and palette\n", captured);
    }
}
