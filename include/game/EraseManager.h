#ifndef GAME_ERASE_MANAGER_H
#define GAME_ERASE_MANAGER_H

#include "dolphin/mtx.h"
#include "game/DrawModifier.h"
#include "game/Task.h"
#include "game/Texture.h"

struct Class_802DFC00 : DrawModifier {
    virtual ~Class_802DFC00();
    void Apply();
    void Reset();
};

struct EraseManager;
extern EraseManager* gEraseManager;

// Local and world samples both start with the center, then four corners in
// boundary order. The draw pass reuses these points for every occlusion test.
struct EraseManager : Task, Singleton<EraseManager, &gEraseManager> {
    EraseManager();
    virtual ~EraseManager();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);

    Vec local[5];
    Vec world[5];
    f32 distance;
    bool checkTarget;
    Vec target;
    s32 actor;
    s32 mode;
    Class_802DFC00* projection;
    TexturePalette* palette;
    GXTexObj textures[9];
    bool active;
    u8 field209;
    bool reset;
};

#endif
