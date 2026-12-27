#pragma once

#include "game/DisplayObject.h"
#include "game/GameTime.h"
#include "game/GrassRecord.h"
#include "game/PlotActor.h"
#include "sdk/field_objects.h"

struct FieldMarker : PlotActor {
    FieldMarker();
    virtual ~FieldMarker();
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
    GrassRecord* Record();

    s8 state;
    u8 phase;
    u16 index;
    GameTime time;
    VisibilityObject effect;
};

struct GrassBatch {
    GrassBatch();
    u32 count;
    u16* indices;

    u32 Count() const {
        return count;
    }
};

struct GrassDraw {
    GrassDraw();

    GrassDraw(s32 growth, s32 texture, u16 index)
        : growth(growth), texture(texture), index(index) {}

    s32 growth;
    s32 texture;
    u16 index;
};

struct GrassList {
    GrassList() : count(0) {}

    virtual ~GrassList() {}

    u32 count;
    GrassDraw entries[572];
};

struct FieldManager;
extern FieldManager* gFieldManager;

struct FieldManager : TaskLinks, Singleton<FieldManager, &gFieldManager> {
    FieldManager();
    virtual ~FieldManager();
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);

    void Load();
    void Unload();
    void SetClearing();
    void ClearBatches();
    u8 FindPatch(Vec*, const Vec*, s32);

    FieldMarker* patches;
    GplResource* resource;
    TexturePalette* palette;
    GplInstance* objects[4];
    GrassBatch batches[4][2];
    u16 indices[572];

    void LoadModels() {
        for (u32 i = 0; i < 4; ++i) {
            PlaceDisplayObjectWithTextures(&objects[i], resource, i, 1, 0);
        }
    }
};
