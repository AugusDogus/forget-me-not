#include "game/SaveGame.h"
#include "game/SaveDataManager.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"

struct ActorMessage {
    s32 sender;
    s32 event;
    const void* data;
    s32 state;
    s32 recipient;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ActorMessage(s32 event, const void* data, s32 receiver)
        : sender(0), event(event), data(data), state(0), recipient(receiver), target(-1),
          index(-1), object(0), position(origin), angle(0.0f) {}

    virtual ~ActorMessage() {}
};

struct MoveRequest {
    s32 room;
    Vec position;
    Vec direction;
    s32 flags;
};

struct PathRequest {
    const Vec* points;
    s16 count;
    s16 flags;
};

struct QueueStep {
    u8 from;
    u8 to;
    u8 start;
    u8 count;
};

static const QueueStep queueSteps[] = {
    {10, 11, 4, 4}, {9, 10, 3, 2}, {8, 9, 2, 2},
    {3, 8, 0, 3}, {2, 8, 0, 3}, {1, 8, 0, 3}, {0, 8, 0, 3},
    {7, 8, 12, 5}, {6, 8, 12, 5}, {5, 8, 12, 5}, {4, 8, 12, 5}
};

static Vec queuePath[] = {
    {3.2f, 0.0f, 2.0f}, {3.2f, 0.0f, -2.8f}, {2.5f, 0.0f, -2.8f},
    {0.5f, 0.0f, -2.8f}, {-1.5f, 0.0f, -2.8f}, {-2.4f, 0.0f, -2.8f},
    {-2.4f, 0.0f, -5.4f}, {-3.5f, 0.0f, -5.4f}, {-5.2f, 0.0f, -5.4f},
    {-5.2f, 0.0f, -1.1f}, {3.2f, 0.0f, -1.1f}, {3.2f, 0.0f, 3.0f},
    {-2.5f, 0.0f, 3.0f}, {-2.5f, 0.0f, -1.1f}, {3.2f, 0.0f, -1.1f},
    {3.2f, 0.0f, -2.8f}, {2.5f, 0.0f, -2.8f}, {-3.5f, 0.0f, -5.4f},
    {-5.4f, 0.0f, -5.4f}, {-5.4f, 0.0f, -1.1f}, {-4.4f, 0.0f, -1.1f},
    {-4.4f, 0.0f, 3.0f}
};

static Vec outsideExit[] = {{179.2f, 13.0f, 130.0f}, {179.8f, 13.0f, 133.4f}};
static Vec barnExit[] = {{10.3f, 0.0f, -6.5f}, {6.4f, 0.0f, -6.5f}};

struct LivestockData;
struct AnimalActors;

extern "C" {
extern AnimalActors* gAnimalActors;

void UnsetGameTime(GameTime*);
s32 GetActorIdForAnimal(AnimalActors*, s32);
LivestockData* FindCowRecordById(void*, s32);
u8 IsCowMilkingWindowOpen(LivestockData*);
s32 GetCowMilkItem(LivestockData*);
u32 GetCowMilkQuantity(LivestockData*);
void RecordCowMilking(LivestockData*);
s32 SendActorMessage(const ActorMessage&);
}

struct PathMessage {
    PathRequest& path;

    explicit PathMessage(PathRequest& request) : path(request) {}

    void Send(s32 target) const {
        ActorMessage message(48, &path, target);
        SendActorMessage(message);
    }
};

LivestockQueue::LivestockQueue() {
    Reset();
}

void LivestockQueue::Reset() {
    for (s32 i = 0; i < 8; ++i) {
        returnRooms[i] = 0;
    }
    for (s32 i = 0; i < 14; ++i) {
        entries[i] = -1;
    }
    for (s32 i = 0; i < 8; ++i) {
        arrived[i] = 0;
    }
    UnsetGameTime(&timer);
}

static inline void Assign(s32* entries, s32 id) {
    if (entries[3] == -1) {
        entries[3] = id;
    } else if (entries[2] == -1) {
        entries[2] = id;
    } else if (entries[1] == -1) {
        entries[1] = id;
    } else if (entries[0] == -1) {
        entries[0] = id;
    }
}

void LivestockQueue::Enqueue(s32 id, s32 room) {
    if (room == Outside) {
        Assign(entries, id);
    } else {
        Assign(entries + 4, id);
    }
    arrived[id - FirstAnimal] = 1;
    returnRooms[id - FirstAnimal] = room;
}

void LivestockQueue::Arrive(s32 id) {
    arrived[id - FirstAnimal] = 1;
    if (entries[Station] == id) {
        timer = *gClock;
        timer.AddMinutes(5);
    }
}

void LivestockQueue::Update() {
    ProductQueue* storage;
    s32 id = entries[ToOutside];
    if (id != -1 && arrived[id - FirstAnimal]) {
        s32 index = id - FirstAnimal;
        entries[ToOutside] = -1;
        returnRooms[index] = 0;
        arrived[index] = 0;
        Leave(GetActorIdForAnimal(gAnimalActors, id), Outside, outsideExit, 2);
    }

    id = entries[ToBarn];
    if (id != -1 && arrived[id - FirstAnimal]) {
        s32 index = id - FirstAnimal;
        entries[ToBarn] = -1;
        returnRooms[index] = 0;
        arrived[index] = 0;
        Leave(GetActorIdForAnimal(gAnimalActors, id), Barn, barnExit, 2);
    }

    s32 waiting = entries[Station];
    if (waiting != -1 && arrived[waiting - FirstAnimal]) {
        s32 room = returnRooms[waiting - FirstAnimal];
        if (timer <= *gClock &&
            ((room == Outside && entries[ToOutside] == -1) ||
             (room == Barn && entries[ToBarn] == -1))) {
            LivestockData* animal = FindCowRecordById(&gSaveGame->animals, waiting);
            if (IsCowMilkingWindowOpen(animal)) {
                for (u32 i = 0; i < GetCowMilkQuantity(animal); ++i) {
                    storage = &gSaveGame->storage;
                    EnqueueLivestockProduct(storage, GetCowMilkItem(animal));
                }
                RecordCowMilking(animal);
            }
            PathRequest path;
            if (room == Outside) {
                path.points = &queuePath[7];
                path.count = 5;
                path.flags = 0;
                entries[ToOutside] = waiting;
            } else {
                path.points = &queuePath[17];
                path.count = 5;
                path.flags = 0;
                entries[ToBarn] = waiting;
            }
            PathMessage(path).Send(GetActorIdForAnimal(gAnimalActors, entries[Station]));
            entries[Station] = -1;
            arrived[waiting - FirstAnimal] = 0;
        }
    }

    PathRequest path;
    PathMessage movement(path);
    for (u32 i = 0; i < sizeof(queueSteps) / sizeof(queueSteps[0]); ++i) {
        id = entries[queueSteps[i].from];
        if (id != -1 && arrived[id - FirstAnimal] && entries[queueSteps[i].to] == -1) {
            path.points = &queuePath[queueSteps[i].start];
            path.count = queueSteps[i].count;
            path.flags = 0;
            movement.Send(GetActorIdForAnimal(gAnimalActors, id));
            entries[queueSteps[i].to] = id;
            entries[queueSteps[i].from] = -1;
            arrived[id - FirstAnimal] = 0;
        }
    }
}

void LivestockQueue::Leave(s32 target, s32 room, const Vec* points, s16 count) {
    MoveRequest move = {room, origin, origin, 0};
    {
        ActorMessage message(31, &move, target);
        SendActorMessage(message);
    }
    PathRequest path;
    path.points = points;
    path.count = count;
    path.flags = 1;
    ActorMessage message(48, &path, target);
    SendActorMessage(message);
}

void LivestockQueue::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    // Six entrance slots share their save bytes with the arrival flags.
    if (stream->mode == SaveStream::Write) {
        arrived[0] = static_cast<u8>(entries[0]);
        arrived[1] = static_cast<u8>(entries[1]);
        arrived[2] = static_cast<u8>(entries[2]);
        arrived[3] = static_cast<u8>(entries[4]);
        arrived[4] = static_cast<u8>(entries[5]);
        arrived[5] = static_cast<u8>(entries[6]);
    }
    stream->Transfer(returnRooms, sizeof(returnRooms));
    stream->Transfer(&entries[3], sizeof(s32));
    stream->Transfer(&entries[7], sizeof(s32));
    stream->Transfer(&entries[8], sizeof(s32));
    stream->Transfer(&entries[9], sizeof(s32));
    stream->Transfer(&entries[10], sizeof(s32));
    stream->Transfer(&entries[Station], sizeof(s32));
    stream->Transfer(&entries[ToOutside], sizeof(s32));
    stream->Transfer(&entries[ToBarn], sizeof(s32));
    stream->Transfer(arrived, sizeof(arrived));
    stream->TransferInt(reinterpret_cast<s32*>(&timer.ticks));
    if (stream->mode == SaveStream::Read) {
        entries[0] = static_cast<s8>(arrived[0]);
        entries[1] = static_cast<s8>(arrived[1]);
        entries[2] = static_cast<s8>(arrived[2]);
        entries[4] = static_cast<s8>(arrived[3]);
        entries[5] = static_cast<s8>(arrived[4]);
        entries[6] = static_cast<s8>(arrived[5]);
        Resume();
    }
}

void LivestockQueue::Resume() {
    for (s32 i = 0; i < 8; ++i) {
        arrived[i] = 1;
    }
}
