#include "game/FrameEvents.h"
#include "game/ObjectBoxStorage.h"

namespace {
struct AnimalStream : BoxStream {
    virtual void TransferTime(GameTime* time) = 0;

    void TransferStat(s32& value) {
        Transfer(&value, sizeof(value));
    }

    void TransferFlag(u8& value) {
        Transfer(&value, sizeof(value));
    }
};

struct MovementRecord {
    virtual ~MovementRecord();
    virtual void Serialize(AnimalStream*);
    u8 data[0x44];
};

struct Stat {
    s32 value;
    s32 maximum;
    s32 minimum;
};

struct CowData {
    s32 kind;
    u8 field04[0x20];
    MovementRecord movement;
    s32 field6C;
    Stat affection;
    Stat health;
    Stat stress;
    Stat cleanliness;
    Stat feed;
    Stat stamina;
    GameTime fieldB8;
    GameTime lastPet;
    GameTime lastBrush;
    Stat illness;
    Stat treatment;
    Stat stressTimer;
    Stat statF4;
    Stat annoyances;
    Stat treats;
    u8 field118;
    u8 field119;
    GameTime pregnancy;
    GameTime timer;
    s32 days;
    Stat stat130;
    GameTime field13C;
    GameTime deadline;
    Stat milk;
    Stat stat158;
    Stat grade;
    u8 fed;
    u8 field171;
    u8 field172;
    u8 treated;
    u8 specialFeed;
    u8 field175;
    u8 field176;
    u8 field177;
    u8 field178;
    GameTime field17C;
    u8 field184;
    Stat countdown;
    GameTime field194;
    u8 petted;
    u8 brushed;
    u8 field19E;
    u8 notified;
    u8 warned;
    s32 field1A4;
    s32 field1A8;
};

} // namespace

extern "C" {
void SerializeAnimalRecord(void*, AnimalStream*);

void SerializeCowRecord(CowData* cow, AnimalStream* stream) {
    SerializeAnimalRecord(cow, stream);
    cow->movement.Serialize(stream);
    stream->TransferStat(cow->field6C);
    stream->TransferStat(cow->affection.value);
    stream->TransferStat(cow->health.value);
    stream->TransferStat(cow->stress.value);
    stream->TransferStat(cow->cleanliness.value);
    stream->TransferStat(cow->feed.value);
    stream->TransferStat(cow->stamina.value);
    stream->TransferTime(&cow->fieldB8);
    stream->TransferTime(&cow->lastPet);
    stream->TransferTime(&cow->lastBrush);
    stream->TransferStat(cow->illness.value);
    stream->TransferStat(cow->treatment.value);
    stream->TransferStat(cow->stressTimer.value);
    stream->TransferStat(cow->statF4.value);
    stream->TransferStat(cow->annoyances.value);
    stream->TransferStat(cow->treats.value);
    stream->TransferFlag(cow->field118);
    stream->TransferFlag(cow->field119);
    stream->TransferTime(&cow->pregnancy);
    stream->TransferTime(&cow->timer);
    stream->TransferStat(cow->days);
    stream->TransferStat(cow->stat130.value);
    stream->TransferTime(&cow->field13C);
    stream->TransferTime(&cow->deadline);
    stream->TransferStat(cow->milk.value);
    stream->TransferStat(cow->stat158.value);
    stream->TransferStat(cow->grade.value);
    stream->TransferFlag(cow->fed);
    stream->TransferFlag(cow->field171);
    stream->TransferFlag(cow->field172);
    stream->TransferFlag(cow->treated);
    stream->TransferFlag(cow->specialFeed);
    stream->TransferFlag(cow->field175);
    stream->TransferFlag(cow->field176);
    stream->TransferFlag(cow->field177);
    stream->TransferFlag(cow->field178);
    stream->TransferTime(&cow->field17C);
    stream->TransferFlag(cow->field184);
    stream->TransferStat(cow->countdown.value);
    stream->TransferTime(&cow->field194);
    stream->TransferFlag(cow->petted);
    stream->TransferFlag(cow->brushed);
    stream->TransferFlag(cow->field19E);
    stream->TransferFlag(cow->notified);
    stream->TransferFlag(cow->warned);
    stream->TransferStat(cow->field1A4);
    stream->TransferStat(cow->field1A8);

    u8 reserved[40];
    stream->Transfer(reserved, sizeof(reserved));
}
}
