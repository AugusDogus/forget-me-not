#include "dolphin/mtx.h"
#include "game/Singleton.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" const f32 lbl_8034B554;

enum ActorId { NoActor = -1, BarnStart = 49, CoopStart = 57, LastActor = 64 };

struct AnimalDistance {
    ActorId actor;
    f32 squared;

    AnimalDistance(ActorId id, const Vec& point, const Vec& other, s32 map, s32 otherMap)
        : actor(id) {
        squared = map == otherMap ? PSVECSquareDistance(&point, &other) : lbl_8034B554;
    }

    AnimalDistance() : actor(NoActor), squared(0.0f) {}
};

struct DistanceList {
    virtual ~DistanceList() {}

    u32 count;
    AnimalDistance entries[8];

    DistanceList() : count(0) {}
};

#ifndef AWL_HOST
struct AnimalType {
    s32 livestock;
    s32 poultry;

    ~AnimalType() {}

    AnimalType(const AnimalType* info)
        : livestock(info ? info->livestock : 29), poultry(info ? info->poultry : 6) {}
};
#endif

struct AnimalFilter {
    virtual ~AnimalFilter();
    virtual bool Matches(s32 kind) = 0;
};

extern "C" {
#ifndef AWL_HOST
struct AnimalSave;
extern AnimalSave* gSaveGame;
void ClearAnimalDistances(DistanceList*);
const AnimalType* FindAnimalRecord(void*, s32);
#endif
void AppendAnimalDistance(DistanceList*, const AnimalDistance*);
void SortAnimalDistances(DistanceList*, bool);
}

#ifndef AWL_HOST
struct AnimalSave : Singleton<AnimalSave, &gSaveGame> {
    u8 prefix[0x27E60];
    u8 animals[0x29C78 - 0x27E60];
    Vec positions[LastActor + 1];
    Vec directions[LastActor + 1];
    s32 maps[LastActor + 1];

    const Vec* Position(s32 id) const {
        return &positions[id];
    }

    s32 Map(s32 id) const {
        return maps[id];
    }
};
#endif

template <ActorId First> s32 FindAnimal(AnimalFilter* self, s32 map, const Vec* position) {
#ifdef AWL_HOST
    SaveGame* data = gSaveGame;
    DistanceList list;
#else
    AnimalSave* data = AnimalSave::Instance();
    DistanceList list;
    ClearAnimalDistances(&list);
#endif
    Vec point = *position;
    point.y = 0.0f;
    for (s32 id = First; id <= First + 7; ++id) {
        ActorId actor = static_cast<ActorId>(id);
#ifdef AWL_HOST
        const AnimalRecord* record = FindAnimalRecord(&data->animals, id);
        if (record && self->Matches(First == BarnStart ? record->Kind() : record->Variant())) {
            Vec other = data->positions[actor];
            other.y = 0.0f;
            AnimalDistance entry(actor, point, other, map, data->rooms[actor]);
#else
        AnimalType type(FindAnimalRecord(data->animals, id));
        if (self->Matches(First == BarnStart ? type.livestock : type.poultry)) {
            Vec other = *data->Position(actor);
            other.y = 0.0f;
            AnimalDistance entry(actor, point, other, map, data->Map(actor));
#endif
            AppendAnimalDistance(&list, &entry);
        }
    }
    if (map)
        SortAnimalDistances(&list, false);
    return list.count ? list.entries[0].actor : NoActor;
}

template s32 FindAnimal<BarnStart>(AnimalFilter*, s32, const Vec*);
template s32 FindAnimal<CoopStart>(AnimalFilter*, s32, const Vec*);
