#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "dolphin/types.h"

struct StateEvent {
    u32 field00;
    s32 kind;
};

template <int Offset, class Index = s32> struct StateObject {
    u8 data[Offset];
    Index state;
};

// On GameCube, each pointer to a member function occupies three words.
// The first callback runs on entry. The remaining callbacks handle events.
template <class Owner, int Count, class Enter = s32 (Owner::*)(),
          class Handler = s32 (Owner::*)(StateEvent*)>
struct StateEntry {
    Enter enter;
    Handler handlers[Count - 1];
};

// This group passes an identifier to the entry method and invokes some
// per-frame callbacks without an event.
template <class Owner, class Second = s32 (Owner::*)()>
struct CommandStateEntry {
    s32 (Owner::*enter)(s32);
    s32 (Owner::*first)(StateEvent*);
    Second second;
    s32 (Owner::*third)();
    s32 (Owner::*fourth)(StateEvent*);
};

struct IndirectStateObject {
    u8 data[0x4C];
    StateObject<0x10, s16>* current;
};

#endif
