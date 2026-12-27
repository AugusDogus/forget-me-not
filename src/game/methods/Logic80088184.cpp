#include "game/Barn.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/Random.h"
#include "game/MapObject.h"
#include "game/State.h"
#include "game/Task.h"

struct ChangeEvent {
    s32 sender;
    s32 type;
    const void* command;
    s32 state;
    s32 actor;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ChangeEvent(s32 source, s32 kind, s32 id, const void* data = NULL)
        : sender(source), type(kind), command(data), state(0), actor(id), target(-1), index(-1),
          object(0), position(origin), angle(0.0f) {}

    virtual ~ChangeEvent() {}
};

static const Vec stallPlacements[8] = {
    {-2.6f, 0.0f, -5.0f},  {2.6f, 0.0f, -5.0f},
    {-2.6f, 0.0f, -9.0f},  {2.6f, 0.0f, -9.0f},
    {-2.6f, 0.0f, -13.0f}, {2.6f, 0.0f, -13.0f},
    {-2.6f, 0.0f, -17.0f}, {2.6f, 0.0f, -17.0f},
};

namespace {
struct Placement {
    s32 room;
    Vec position;
    Vec direction;
    s32 mode;
};

inline s32 FindStall(const Barn* barn, s32 animal) {
    for (s32 i = 0; i < 8; ++i) {
        if (barn->stalls[i].animal == animal) {
            return i;
        }
    }
    return -1;
}
} // namespace

extern "C" {
void* __memcpy(void*, const void*, u32);
extern void* gSaveGame;
#ifdef AWL_HOST
Barn* GetEventBarn(void*);
#endif
extern u32 lbl_80346EB0;
extern u32 lbl_80346EB4;
s32 SendActorMessage(const ChangeEvent&);
s32 ResolveEventActorId(s32);

u8 TryTakeBarnFeed(void*, s32* id, s32* feed, s32 sender, s32 slot) {
#ifdef AWL_HOST
    Barn* barn = GetEventBarn(gSaveGame);
#else
    Barn* barn = &Field<Barn>(gSaveGame, 0x123D0);
#endif
    *id = 0;
    *feed = 0;
    if (slot < 0 || slot >= 8) {
        u32 first = lbl_80346EB0;
        u32 chosen = first + NextRandom() % (lbl_80346EB4 - first + 1);
        slot = chosen;
    }
    u32 stall;
    u32 index;
    if (barn->Mode(stall = slot) == 0) {
        if (barn->Feed(stall, 0) == 4) {
            index = 0;
        } else if (barn->Feed(stall, 1) == 4) {
            index = 1;
        } else if (barn->Feed(stall, 0) == 3) {
            index = 0;
        } else if (barn->Feed(stall, 1) == 3) {
            index = 1;
        } else {
            return 0;
        }
        *id = Barn::DoubleFeedId(stall, index);
    } else {
        if (!barn->Feed(stall, 0)) {
            return 0;
        }
        index = 0;
        *id = Barn::SingleFeedId(stall, index);
    }
    switch (SendActorMessage(ChangeEvent(sender, 21, *id))) {
    case 0:
    case 4:
        *feed = barn->Feed(stall, index);
        barn->ClearFeed(stall, index);
        return 1;
    }
    return 0;
}

void MoveAnimalToBarnStall(Barn* barn, s32 animal) {
    u32 slot = FindStall(barn, animal);
    if (slot < 8) {
        Placement placement = {7};
        __memcpy(&placement.position, &stallPlacements[slot], sizeof(Vec));
        const Vec* facing = slot % 2 ? &axisWest : &axisEast;
        __memcpy(&placement.direction, facing, sizeof(Vec));
        SendActorMessage(ChangeEvent(0, 31, ResolveEventActorId(animal), &placement));
    }
}
}

#ifdef AWL_HOST
#include "game/FieldActor.h"
typedef PositionedActor AnimalLocation;
#else
struct AnimalEventListener {
    virtual ~AnimalEventListener() {}

    virtual s32 Dispatch(StateEvent*);
};

// The target slot here links as Describe(s32*), unlike the bird and cattle Check slot.
struct AnimalIdentity : AnimalEventListener {
    s32 id;
    s32 type;
    s32 group;

    AnimalIdentity() : id(-1), type(-1), group(-1) {}

    virtual ~AnimalIdentity() {}

    virtual void Describe(s32*);
};

template <int Slot> struct AnimalLink : ListNode<AnimalLink<Slot> >, virtual AnimalIdentity {
    s32 Move(s32 room, Vec* point);
    s32 Move(Vec* point);
};

struct AnimalLocation : AnimalLink<0>, AnimalLink<1>, AnimalLink<2> {
    IntrusiveList<AnimalLink<2> >* rooms;
    Vec position;
    Vec direction;
    s32 room;
    f32 cosine;
    f32 rangeSquared;

    AnimalLocation(s32 id, s32 kind, s32 group);
    virtual ~AnimalLocation();
};
#endif

extern "C" f64 cos(f64);

struct AnimalActor : AnimalLocation, ListNode<AnimalActor> {
    bool removed;
    bool hidden;
    bool disabled;

    AnimalActor(s32 id) : AnimalLocation(id, 9, 0), removed(false), hidden(false), disabled(false) {
        cosine = cos(3.1415927f);
        rangeSquared = 4.0f;
    }

    virtual ~AnimalActor();
    virtual s32 CheckPosition(s32 room, Vec* point);
};

AnimalActor::~AnimalActor() {}

extern "C" void DeleteAnimalActors(IntrusiveList<AnimalActor>* self) {
    ListNode<AnimalActor>* link = self->head.next;
    while (link != &self->tail) {
        AnimalActor* actor = link->value;
        link = link->next;
        delete actor;
    }
}
