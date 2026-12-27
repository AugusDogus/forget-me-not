#ifndef GAME_QUANTITY_STATE_H
#define GAME_QUANTITY_STATE_H

#include "dolphin/types.h"

struct QuantityMenu;

struct QuantityState {
    QuantityState(s32 kind, QuantityMenu* menu) : kind(kind), menu(menu) {}

    s32 kind;

    virtual ~QuantityState() = 0;
    virtual void Update() {}
    virtual void Draw() {}
    virtual bool Open(s32, s32, s32, s8, f32, f32) { return false; }

    QuantityMenu* menu;
};

inline QuantityState::~QuantityState() {}

#endif
