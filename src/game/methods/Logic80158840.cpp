#include "dolphin/gx/GXVert.h"
#include "game/Screen.h"
#include "game/VectorMath.h"

extern "C" f64 floor(f64);
extern "C" f64 sin(f64);

struct RippleVertex {
    f32 x, y;
    f32 u, v;

    void Set(f32 s, f32 t, s32 time, f32 scale) {
        f32 dx = s - 0.5f;
        f32 dy = t - 0.5f;
        f32 distance = SquareRoot(dx * dx + dy * dy);
        f32 cycle, nx, ny;
        if (distance > 0.0f) {
            nx = dx / distance;
            ny = dy / distance;
        } else {
            nx = ny = 0.0f;
        }
        f32 phase = -0.01f * time;
        cycle = (distance + phase) / 0.5f;
        cycle -= static_cast<f32>(floor(cycle));
        f32 amount = scale * (0.03f * static_cast<f32>(sin(6.2831855f * cycle)));
        x = u = s;
        y = v = t;
        u += nx * amount;
        v += ny * amount;
    }
};

extern "C" void DrawMushRippleGrid(s32 x, s32 y, s32 width, s32 height, s32 time, f32 scale) {
    RippleVertex vertices[4];
    s32 col, row;
    for (row = 0; row < 11; ++row) {
        for (col = 0; col < 16; ++col) {
            vertices[0].Set(col / 16.0f, row / 11.0f, time, scale);
            vertices[1].Set((col + 1) / 16.0f, row / 11.0f, time, scale);
            vertices[2].Set((col + 1) / 16.0f, (row + 1) / 11.0f, time, scale);
            vertices[3].Set(col / 16.0f, (row + 1) / 11.0f, time, scale);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            for (s32 i = 0; i < 4; ++i) {
                RippleVertex& v = vertices[i];
                GXPosition2f32(x + width * v.x, y + height * v.y);
                GXTexCoord2f32(v.u, v.v);
            }
        }
    }
    gScreen->SetProjection();
}
