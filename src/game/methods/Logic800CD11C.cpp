#include "game/AnimalStream.h"
#include "game/LivestockRecord.h"

extern "C" {
void SerializeAnimalRecord(void*, AnimalStream*);

void SerializeCowRecord(Livestock* cow, AnimalStream* stream) {
    SerializeAnimalRecord(cow, stream);
    cow->movement.Serialize(stream);
    stream->TransferStat(cow->disposition);
    stream->TransferStat(cow->affection.value);
    stream->TransferStat(cow->health.value);
    stream->TransferStat(cow->stress.value);
    stream->TransferStat(cow->cleanliness.value);
    stream->TransferStat(cow->feed.value);
    stream->TransferStat(cow->stamina.value);
    stream->TransferTime(&cow->nextMilking);
    stream->TransferTime(&cow->lastPet);
    stream->TransferTime(&cow->lastBrush);
    stream->TransferStat(cow->illness.value);
    stream->TransferStat(cow->treatment.value);
    stream->TransferStat(cow->stressTimer.value);
    stream->TransferStat(cow->statF4.value);
    stream->TransferStat(cow->annoyances.value);
    stream->TransferStat(cow->treats.value);
    stream->TransferFlag(cow->growthAge);
    stream->TransferFlag(cow->maturityAge);
    stream->TransferTime(&cow->pregnancy);
    stream->TransferTime(&cow->calving);
    stream->TransferStat(cow->calving.days);
    stream->TransferStat(cow->trait.value);
    stream->TransferTime(&cow->wakeTime);
    stream->TransferTime(&cow->deadline);
    stream->TransferStat(cow->milk.value);
    stream->TransferStat(cow->stat158.value);
    stream->TransferStat(cow->grade.value);
    stream->TransferFlag(cow->fed);
    stream->TransferFlag(cow->hungry);
    stream->TransferFlag(cow->field172);
    stream->TransferFlag(cow->treated);
    stream->TransferFlag(cow->specialFeed);
    stream->TransferFlag(cow->milked);
    stream->TransferFlag(cow->moved);
    stream->TransferFlag(cow->naturalPregnancy);
    stream->TransferFlag(cow->orderedPregnancy);
    stream->TransferTime(&cow->field17C);
    stream->TransferFlag(cow->field184);
    stream->TransferStat(cow->countdown.value);
    stream->TransferTime(&cow->field194);
    stream->TransferFlag(cow->petted);
    stream->TransferFlag(cow->brushed);
    stream->TransferFlag(cow->field19E);
    stream->TransferFlag(cow->notified);
    stream->TransferFlag(cow->field1A0);
    stream->TransferStat(cow->field1A4);
    stream->TransferStat(cow->field1A8);

    u8 reserved[40];
    stream->Transfer(reserved, sizeof(reserved));
}
}
