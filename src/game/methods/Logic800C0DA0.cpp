#include "game/GameTime.h"
#include "game/AnimalStream.h"
#include "game/BirdRecord.h"

extern "C" {
void SerializeAnimalRecord(void*, AnimalStream*);

void SerializeBirdRecord(BirdData* self, AnimalStream* stream) {
    SerializeAnimalRecord(self, stream);
    self->movement.Serialize(stream);
    stream->TransferStat(self->parentId);
    stream->TransferStat(self->grade);
    stream->TransferStat(self->affection.value);
    stream->TransferStat(self->stress.value);
    stream->TransferStat(self->health.value);
    stream->TransferTime(&self->eggDeadline);
    stream->TransferTime(&self->incubationTimer);
    stream->TransferStat(self->count.value);
    stream->TransferStat(self->interactionPenalties.value);
    stream->TransferStat(self->interactionTolerance.value);
    stream->Transfer(self->fieldCC, sizeof(s32));
    stream->TransferStat(self->stressTimer.value);
    stream->TransferStat(self->feed.value);
    stream->TransferTime(&self->fieldF0);
    stream->TransferStat(self->illness.value);
    stream->TransferFlag(self->resting);
    stream->TransferFlag(self->handFed);
    stream->TransferFlag(self->treated);
    stream->TransferFlag(self->field107);
    stream->TransferTime(&self->longDeadline);
    stream->TransferTime(&self->shortDeadline);
    stream->TransferTime(&self->lastInteraction);
    stream->TransferTime(&self->nextAction);
    stream->Transfer(&self->eggId, sizeof(self->eggId));

    u8 reserved[40];
    stream->Transfer(reserved, sizeof(reserved));
}
}
