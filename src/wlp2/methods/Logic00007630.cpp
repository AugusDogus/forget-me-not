#include "game/ActorModel.h"
#include "game/Task.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/FieldActor.h"
#include "game/Memory.h"
#include "sdk/modules.h"
extern "C" s32 SetActorLocation(ItemGroup59&, s32, Vec*);
#endif

namespace Hybrid {
#ifdef AWL_HOST
typedef PositionedActor MapObject;
#else
struct Interaction {
    virtual ~Interaction() {}

    virtual s32 Interact(u32 events);
};

struct InteractionIds : Interaction {
    InteractionIds() {
        ids[0] = -1;
        ids[1] = -1;
        ids[2] = -1;
    }

    virtual ~InteractionIds() {}

    virtual void GetIds(s32* out);
    s32 ids[3];
};

template <int Index> struct Link : ListNode<Link<Index> >, virtual InteractionIds {
    virtual ~Link();
};

template <> struct Link<2> : ListNode<Link<2> >, virtual InteractionIds {
    virtual ~Link();
    void SetRoom(s32 room, const Vec* position);
    s32 flags;
    Vec position;
    Vec heading;
    s32 kind;
    f32 facing;
    f32 radiusSquared;
};

struct MapObject : Link<0>, Link<1>, Link<2> {
    MapObject(s32 first, s32 second, s32 third);
    virtual ~MapObject();
};
#endif

struct Character {
    u8 data[0x10];
    s32 renderState;
    ActorModel* model;
    u8 data18[8];
    TexturePalette* palette;
    TexturePalette* overlay;
    u8 data28[0xFC];
    u8 face[1];
};

extern Vec start, forward;

extern "C" {
extern void* gResidentManager;
void EnterHybridPlantState(void* actor, s32 state);
void SetActorDisplayExpression(Character* character, s32 animation);
Character* FindSelectedResidentModel(void* manager, s32 id, s32 flags);
}

struct Motion {
    Vec offset;
    Vec step;
    s32 duration;
    s32 remaining;
    s16 mode;
    s16 cycles;
    bool returning;

    Motion() {
        Reset();
    }

    void Reset() {
        Vec zero = {0.0f, 0.0f, 0.0f};
        CopyVector(&step, &zero);
        CopyVector(&offset, &step);
        duration = remaining = 0;
        mode = cycles = 0;
        returning = false;
    }
};

struct Turn {
    Vec target;
    f32 angle;
    bool done;

    Turn() {
        Reset();
    }

    void Reset() {
        Vec zero = {0.0f, 0.0f, 0.0f};
        CopyVector(&target, &zero);
        angle = 0.0f;
        done = false;
    }
};

struct Choice {
    s32 phase;
    s32 entry;
    s32 message;
    s16 count;
    s16 score;
    s16 total;
    bool seen;
    bool ended;

    Choice() {
        entry = 0x31;
        message = 0x5E;
        phase = 12;
        count = 0;
        score = 0;
        total = 0;
        seen = false;
        ended = false;
    }
};

struct Message {
    Message();
    virtual ~Message();
    void Clear();
    u32 length;
    u8* data;
};

struct Result {
    Message text;
    s32 first;
    s32 second;
    s32 item;
    s32 type;
    s32 field1C;
    s16 field20;
    bool field22;
    bool discovered;

    Result() {
        text.Clear();
        first = second = item = 0;
        type = 6;
        field20 = 0;
        field22 = false;
        discovered = false;
    }
};

struct Plant : MapObject, Task {
    Plant();
    virtual ~Plant();
    s32 Tick(u32 events);
    s32 BeginUpdate(u32 events);
    s32 EndUpdate(u32 events);
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);
#ifdef AWL_HOST
    s32 Receive(ItemMessage*);
    void GetTarget(TargetId*);
#else
    s32 Interact(u32 events);
    void GetIds(s32* out);
#endif

    Character* character;
    s32 fieldC0;
    Vec location;
    Vec direction;
    s32 state;
    s32 fieldE0;
    s32 fieldE4;
    Motion motion;
    Turn turn;
    Choice choice;
    Result result;
};

Plant::Plant()
    : MapObject(39, 1, 0), character(FindSelectedResidentModel(gResidentManager, 38, 0)), location(start),
      direction(forward), fieldE0(0), fieldE4(0) {
#ifdef AWL_HOST
    SetActorLocation(*this, 13, &location);
    CopyVector(&this->ItemGroup59::direction, &direction);
#else
    SetRoom(13, &location);
    CopyVector(&heading, &direction);
#endif
    SetActorDisplayExpression(character, 0);
    EnterHybridPlantState(this, 0);
}

Plant::~Plant() {}
} // namespace Hybrid

#ifdef AWL_HOST
extern "C" Task* AwlCreateRoomActor39() {
    return new ("RoomObject.cpp", 472) Hybrid::Plant;
}
#endif
