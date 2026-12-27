#ifndef GAME_ASSETROW_H
#define GAME_ASSETROW_H

#include "dolphin/types.h"

struct Agc;
struct TaskManager;

namespace Assets {
struct Point {
    f32 x, y;
};

struct Widget {
    u32 field00;
    virtual void SetPosition(const Point&);
    virtual void GetPosition(Point&);
    virtual void SetDepth(f32);
    virtual void Reserved14();
    virtual void Register(TaskManager*);
};

struct Sprite : Widget {
    Sprite(Agc* resource = NULL, u16 root = 0, u16 group = 0, u8 frame = 0, void* parent = NULL);
    virtual ~Sprite();
    u8 fields[0x154 - 8];
    void Update();
};

struct Label : Widget {
    Label(s32 style);
    u8 fields[0x98 - 8];
    ~Label();
};

struct Row {
    Sprite icon;
    Label label;
    Sprite value;
    u32 visible;
    Row();
    virtual ~Row();
};
} // namespace Assets

#endif
