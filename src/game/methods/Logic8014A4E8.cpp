#include "game/Field.h"
#include "dolphin/mtx.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

namespace AnimalLookup {
struct Location {
    s16 actor;
    s16 location;
};

enum Building { Barn, Coop };

template <Building building> struct Filter {
    virtual ~Filter() {}

    virtual bool Matches(s32 kind) const = 0;
};

template <Building building> struct Search : Filter<building> {
    virtual ~Search() {}

    s32 Nearest(s32 room, const Vec* point) const;
};

template <Building building, int location> struct Selection : Search<building> {
    virtual ~Selection() {}

    virtual bool Matches(s32 kind) const;
};

template <> bool Selection<Barn, 0xAE>::Matches(s32 kind) const {
    return kind == 0 || kind == 1 || kind == 6 || kind == 7 || kind == 12 || kind == 13 ||
           kind == 18 || kind == 19;
}
} // namespace AnimalLookup

using namespace AnimalLookup;
extern "C" {
extern const Location lbl_80255660[45];
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

s32 ResolveLocationTargetActor(s32 location, s32 room, const Vec* point) {
    for (int i = 0; i < 45; ++i) {
        if (location == lbl_80255660[i].location)
            return lbl_80255660[i].actor;
    }
    switch (location) {
    case 1:
#ifdef AWL_HOST
        return gSaveGame->spouse;
#else
        return Field<s32>(gSaveGame, 0x27E54);
#endif
    case 0xAC:
        return Selection<AnimalLookup::Barn, 0xAC>().Nearest(room, point);
    case 0xAD:
        return Selection<AnimalLookup::Barn, 0xAD>().Nearest(room, point);
    case 0xAE:
        return Selection<AnimalLookup::Barn, 0xAE>().Nearest(room, point);
    case 0xAF:
        return Selection<AnimalLookup::Barn, 0xAF>().Nearest(room, point);
    case 0xB0:
        return Selection<AnimalLookup::Barn, 0xB0>().Nearest(room, point);
    case 0xB1:
        return Selection<AnimalLookup::Barn, 0xB1>().Nearest(room, point);
    case 0xB2:
        return Selection<Coop, 0xB2>().Nearest(room, point);
    case 0xB3:
        return Selection<Coop, 0xB3>().Nearest(room, point);
    case 0xB4:
        return Selection<Coop, 0xB4>().Nearest(room, point);
    case 0xB5:
        return Selection<Coop, 0xB5>().Nearest(room, point);
    default:
        return -1;
    }
}
}
