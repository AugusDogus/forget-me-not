#ifndef GAME_FARM_PLOTS_H
#define GAME_FARM_PLOTS_H

#include "game/DisplayObject.h"
#include "game/Task.h"

struct FarmPlot {
    Vec position;
    Vec translation;
    Vec scale;

    void SetPosition(const Vec& point);
    void SetEdges(bool minX, bool maxX, bool minZ, bool maxZ);
    void Draw(GplInstance* model);
};

struct FarmPlots : Task {
    enum { Count = 7 * 5 + 5 * 7 + 10 * 14 };

    FarmPlots();
    virtual ~FarmPlots();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    void Initialize();
    void Release();
    void AddField(const Vec& origin, int width, int depth);

    GplResource* resource;
    GplInstance* model;
    FarmPlot plots[Count];
    int count;
};

#endif
