#include "game/AnimalMotionData.h"
#include "game/AnimalMovement.h"
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/AnimalStream.h"
#include "game/MapObject.h"
#include "game/State.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/Horse.h"
#else
struct AnimalRecord {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    GameTime birthday;
    GameTime created;
    virtual u8 Sick() const = 0;
    AnimalMovement movement;
};
#endif

extern "C" {
void SerializeAnimalRecord(void*, AnimalStream*);

#ifdef AWL_HOST
void SerializeHorseRecord(Horse* self, AnimalStream* stream) {
    SerializeAnimalRecord(self, stream);
    self->movement.Serialize(stream);
    stream->TransferStat(self->affection.value);
    stream->TransferStat(self->training.value);
    stream->TransferStat(self->energy.value);
    stream->TransferStat(self->health.value);
    stream->TransferStat(self->stress.value);
    stream->TransferStat(self->cleanliness.value);
    stream->TransferStat(self->stamina.value);
    stream->TransferStat(self->feedCount.value);
    stream->TransferStat(self->repeatAllowance.value);
    stream->TransferFlag(self->becomingIll);
    stream->TransferFlag(self->treated);
    stream->TransferStat(self->illnessCountdown.value);
    stream->TransferStat(self->annoyance.value);
    stream->TransferStat(self->stressCounter.value);
    stream->TransferStat(self->restDuration.value);
    stream->TransferTime(&self->deadline);
    stream->TransferTime(&self->timer);
    stream->TransferTime(&self->shortDeadline);
    stream->TransferTime(&self->lastInteraction);
    stream->TransferTime(&self->lastAction);
    stream->TransferStat(self->illness.value);
    stream->TransferStat(self->stat140.value);
    stream->Transfer(&self->talked, sizeof(self->talked));
    stream->Transfer(&self->petted, sizeof(self->petted));
#else
void SerializeHorseRecord(AnimalRecord* self, AnimalStream* stream) {
    SerializeAnimalRecord(self, stream);
    self->movement.Serialize(stream);
    stream->TransferStat(Field<s32>(self, 0x6C));
    stream->TransferStat(Field<s32>(self, 0x78));
    stream->TransferStat(Field<s32>(self, 0x84));
    stream->TransferStat(Field<s32>(self, 0x90));
    stream->TransferStat(Field<s32>(self, 0x9C));
    stream->TransferStat(Field<s32>(self, 0xA8));
    stream->TransferStat(Field<s32>(self, 0xB4));
    stream->TransferStat(Field<s32>(self, 0xC0));
    stream->TransferStat(Field<s32>(self, 0xCC));
    stream->TransferFlag(Field<u8>(self, 0xD8));
    stream->TransferFlag(Field<u8>(self, 0xD9));
    stream->TransferStat(Field<s32>(self, 0xDC));
    stream->TransferStat(Field<s32>(self, 0xE8));
    stream->TransferStat(Field<s32>(self, 0xF4));
    stream->TransferStat(Field<s32>(self, 0x100));
    stream->TransferTime(&Field<GameTime>(self, 0x10C));
    stream->TransferTime(&Field<GameTime>(self, 0x114));
    stream->TransferTime(&Field<GameTime>(self, 0x11C));
    stream->TransferTime(&Field<GameTime>(self, 0x124));
    stream->TransferTime(&Field<GameTime>(self, 0x12C));
    stream->TransferStat(Field<s32>(self, 0x134));
    stream->TransferStat(Field<s32>(self, 0x140));
    stream->TransferFlag(Field<u8>(self, 0x14C));
    stream->TransferFlag(Field<u8>(self, 0x14D));
#endif

    // The last forty bytes are reserved in the animal record.
    u8 reserved[40];
    stream->Transfer(reserved, sizeof(reserved));
}
}

#ifdef AWL_HOST
#include "game/AnimalRecord.h"
#include "game/BirdRecord.h"

extern "C" f64 cos(f64);

inline AnimalActor::AnimalActor(s32 number)
    : AnimalLocation(number, 9, 0), removed(false), hidden(false), disabled(false) {
    cosine = cos(3.1415927f);
    rangeSquared = 4.0f;
}

extern "C" {
extern u8 barnActorPool[];
void FreeRingBufferSlot(void*, void*);
u8 IsSheepWoolReady(const CompanionData*);
bool HasPartialSheepWool(CompanionData*);
}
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

struct BarnData : AnimalRecord {
    u8 field6C[0xF8 - 0x6C];
    GameTime deadline;
    u8 field100[0x64];
    s32 form;

    s32 Id() const {
        return id;
    }

    s32 Appearance() const {
        return form;
    }
};

struct BarnModel {
    virtual void Reset();
};

struct AnimalBody : MapObjectBase {
    AnimalBody() : pose(NULL) {}

    ~AnimalBody() {}

    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx world, Mtx inv);

    AnimalLocation* pose;
};

struct BarnAnimal : AnimalActor, TaskLinks {
    BarnData* data;
    s32 state;
    BarnModel* model;
    AnimalBody collision;
    s32 previous;
    u8 field118[0x20];
    bool paused;
    u8 field139[0x3F];

    BarnAnimal(BarnData* animal);
    virtual ~BarnAnimal();
    virtual s32 CheckPosition(s32 room, Vec* point);
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual s32 Dispatch(StateEvent*);
    virtual void Describe(s32*);
    static void operator delete(void* memory);
};

struct AnimalSave : AnimalMotion::Save {
    Vec directions[65];
    s32 rooms[65];

    s32 Room(s32 id) const {
        return rooms[id];
    }

    Vec* Direction(s32 id) {
        return &directions[id];
    }
};

struct AnimalActors;
struct ResidentSlots;

extern "C" {
extern AnimalActors* gAnimalActors;
extern ResidentSlots* gResidentManager;
extern AnimalSave* gSaveGame;
extern u8 barnActorPool[];
s32 AllocateAnimalActorId(AnimalActors*, s32);
void ReleaseAnimalActorId(AnimalActors*, s32);
BarnModel* GetAnimalModelSlot(ResidentSlots*, s32);
void LoadLivestockModelSlot(BarnModel*, s32, s32, s32);
void FreeRingBufferSlot(void*, void*);
u8 IsSheepWoolReady(BarnData*);
u8 HasPartialSheepWool(BarnData*);
void SetCompanionState(BarnAnimal*, s32);
}
#endif

inline TaskLinks::~TaskLinks() {}

#ifdef AWL_HOST
inline void CompanionActor::operator delete(void* memory) {
#else
inline void BarnAnimal::operator delete(void* memory) {
#endif
    FreeRingBufferSlot(barnActorPool, memory);
}

#ifdef AWL_HOST
CompanionActor::CompanionActor(CompanionData* animal)
#else
BarnAnimal::BarnAnimal(BarnData* animal)
#endif
    : AnimalActor(AllocateAnimalActorId(gAnimalActors, animal->id)), data(animal), state(5), model(NULL),
      paused(false) {
    s32 index = data->Id();
    AnimalSave* save = gSaveGame;
#ifdef AWL_HOST
    ItemGroup59::SetLocation(save->rooms[index], &save->positions[index]);
    direction = save->directions[index];
#else
    AnimalLink<2>::Move(save->Room(index), save->Position(index));
    direction = *save->Direction(index);
#endif
    s32 appearance;
    if (IsSheepWoolReady(data)) {
        appearance = 2;
    } else {
        appearance = HasPartialSheepWool(data) ? 1 : 0;
    }
    data->form = appearance;
    model = GetAnimalModelSlot(gResidentManager, index);
#ifdef AWL_HOST
    LoadLivestockModelSlot(model, index, data->kind, data->form);
#else
    LoadLivestockModelSlot(model, index, data->kind, data->Appearance());
#endif
    collision.ConfigureBySlot(data->kind);
    collision.pose = this;
    collision.Attach();
    SetAnimalMovementObject(&data->movement, &collision);
    SetCompanionState(this, 5);
}

#ifdef AWL_HOST
CompanionActor::~CompanionActor() {
    model->Release();
#else
BarnAnimal::~BarnAnimal() {
    model->Reset();
#endif
    ReleaseAnimalActorId(gAnimalActors, id);
    collision.Detach();
}
