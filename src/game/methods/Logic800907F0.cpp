#include "game/Task.h"
#include "game/states/ObjectFarm.h"
#include "game/CropItem.h"
#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/Random.h"
#include "dolphin/mtx.h"
#include "dolphin/types.h"

#ifdef AWL_HOST
typedef CropSave FarmPlot;
#else
struct FarmPlot {
    u8 prefix[4];
    s16 seed;
    s8 stage;
    s8 field07;
    u8 data[0x24 - 8];
    PriorityMask flags;
};
#endif

struct FarmLabel {
    s32 group;
    s32 index;
};

extern "C" {
extern void* gSaveGame;
extern const s16 lbl_8024FB30[25];
extern const s16 lbl_8024FB64[25];
extern s32 lbl_80346ED0;
extern s32 lbl_80346ED4;
extern void* gMapItemObjects;
FarmPlot* GetSavedCropRecord(void*, s32);
#ifdef AWL_HOST
void SpawnTimedMapItem(void*, s32, s32, const Vec*, const Vec*, const GameTime*);
#else
void SpawnTimedMapItem(void*, s16, s32, const Vec*, const Vec*, const GameTime*);
#endif

void GetCropActorTarget(ObjectFarm* self, FarmLabel* label) {
    s32 state = GetSavedCropRecord(gSaveGame, self->index)->field07;
    s32 group = lbl_8024FB30[state];
    s32 index = lbl_8024FB64[state];
    FarmPlot* plot = GetSavedCropRecord(gSaveGame, self->index);
    switch (state) {
    case 2:
        if (plot->flags.Get(0)) {
            index = 21;
        }
        break;
    case 9:
        if (!plot->flags.Get(2)) {
            index = 30;
        }
        break;
    case 10:
        if (plot->flags.Get(2)) {
            index = 29;
        }
        break;
    case 18:
        if (plot->flags.Get(2)) {
            index = 38;
        }
        break;
    }
    label->group = group;
    label->index = index;
}

void DropCropProduce(ObjectFarm* self) {
#ifdef AWL_HOST
    Vec position = self->position;
#else
    Vec position = Field<Vec>(self, 0x4C);
#endif
    Vec rotation = {0.0f, 0.0f, 0.0f};
    position.x += 0.1f;
    position.y += 0.3f;
    GameTime expiry;
    expiry = *gClock;
    void* manager;
    s32 min = lbl_80346ED0;
    expiry.AddMinutes(min + NextRandom() % (lbl_80346ED4 - min + 1));
    s16 seed = GetSavedCropRecord(gSaveGame, self->index)->seed;
    manager = gMapItemObjects;
    SpawnTimedMapItem(manager, CropItem(seed).ProduceId(), 1, &position, &rotation, &expiry);
}
}

#ifdef AWL_HOST
typedef CropGroup FarmGrid;
typedef ObjectFarm FarmCell;

inline ObjectFarm* CropGroup::Cell(s32 row, s32 column) {
    return &plots[column + row * depth];
}

inline s32 CropGroup::CellId(s32 row, s32 column) {
    return Cell(row, column)->id;
}
#else
struct FarmHandle {
    u32 type;
    s32 id;
};

struct FarmCell {
    u8 prefix[0x14];
    FarmHandle* handle;
    u8 data[0x308 - 0x18];
};

struct FarmGrid {
    s32 width;
    s32 depth;
    s32 count;
    FarmCell* cells;

    s32 CellId(s32 row, s32 column) {
        return cells[column + row * depth].handle->id;
    }

    FarmCell* Cell(s32 row, s32 column) {
        return &cells[column + row * depth];
    }
};

#endif

extern "C" bool IsTreeCrowdingNeighbor(FarmCell*);

extern "C" s32 GetNeighboringFarmPlotId(FarmGrid* self, s32 index, u32 direction) {
    s32 row = index / self->depth;
    s32 col = index % self->depth;
    bool down = row < self->width - 1;
    bool up = row > 0;
    bool left = col > 0;
    bool right = col < self->depth - 1;
    switch (direction) {
    case 0:
        if (down) {
            return self->CellId(row + 1, col);
        }
        break;
    case 1:
        if (right) {
            return self->CellId(row, col + 1);
        }
        break;
    case 2:
        if (up) {
            return self->CellId(row - 1, col);
        }
        break;
    case 3:
        if (left) {
            return self->CellId(row, col - 1);
        }
        break;
    case 4:
        if (down && right) {
            return self->CellId(row + 1, col + 1);
        }
        break;
    case 5:
        if (up && right) {
            return self->CellId(row - 1, col + 1);
        }
        break;
    case 6:
        if (up && left) {
            return self->CellId(row - 1, col - 1);
        }
        break;
    case 7:
        if (down && left) {
            return self->CellId(row + 1, col - 1);
        }
        break;
    }
    return 0;
}

extern "C" bool HasAdjacentTree(FarmGrid* self, s32 index) {
    s32 row = index / self->depth;
    s32 col = index % self->depth;
    bool down = row < self->width - 1;
    bool up = row > 0;
    bool left = col > 0;
    bool right = col < self->depth - 1;
    if (left && IsTreeCrowdingNeighbor(self->Cell(row, col - 1))) {
        return true;
    }
    if (right && IsTreeCrowdingNeighbor(self->Cell(row, col + 1))) {
        return true;
    }
    if (up) {
        s32 adjacent = row - 1;
        if (IsTreeCrowdingNeighbor(self->Cell(adjacent, col))) {
            return true;
        }
        if (left && IsTreeCrowdingNeighbor(self->Cell(adjacent, col - 1))) {
            return true;
        }
        if (right && IsTreeCrowdingNeighbor(self->Cell(adjacent, col + 1))) {
            return true;
        }
    }
    if (down) {
        s32 adjacent = row + 1;
        if (IsTreeCrowdingNeighbor(self->Cell(adjacent, col))) {
            return true;
        }
        if (left && IsTreeCrowdingNeighbor(self->Cell(adjacent, col - 1))) {
            return true;
        }
        if (right && IsTreeCrowdingNeighbor(self->Cell(adjacent, col + 1))) {
            return true;
        }
    }
    return false;
}
