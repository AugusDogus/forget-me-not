#include "game/Affection.h"
#include "game/Field.h"
#include "game/SaveDataManager.h"
#include "game/PetSave.h"

extern "C" {
void RestorePetActorState(PetActor*, bool, u8);
void StorePetActorState(const PetActor*, bool, u8);
extern void* gRuntimeState;

void SerializePartnerAffection(Affection* self, SaveStream* stream) {
    stream->TransferBits(&self->flags);
    stream->Transfer(&self->points, sizeof(self->points));
    stream->Transfer(&self->field1E, sizeof(self->field1E));
}
}

void PetSave::Serialize(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    if (stream->mode == SaveStream::Write) {
        PetActor* actor = Field<PetActor*>(gRuntimeState, 0x400);
        if (actor) {
            StorePetActorState(actor, true, 0);
        }
    }

    stream->Transfer(&status.room, sizeof(status.room));
    stream->Transfer(&status.position, sizeof(status.position));
    stream->Transfer(&status.direction, sizeof(status.direction));
    stream->Transfer(&status.targetRoom, sizeof(status.targetRoom));
    stream->Transfer(&status.target, sizeof(status.target));
    stream->Transfer(&status.targetDirection, sizeof(status.targetDirection));
    stream->Transfer(&status.speed, sizeof(status.speed));
    stream->Transfer(&status.active, sizeof(status.active));
    stream->Transfer(&status.enabled, sizeof(status.enabled));
    stream->Transfer(&status.angle, sizeof(status.angle));
    stream->Transfer(&status.targetAngle, sizeof(status.targetAngle));
    stream->Transfer(&status.field4C, sizeof(status.field4C));
    stream->Transfer(&status.field50, sizeof(status.field50));
    // This block overlaps the pose fields above and continues through limit.
    stream->Transfer(&status.field40, 0x34);
    stream->Transfer(&hidden, sizeof(hidden));
    stream->Transfer(&state, sizeof(state));
    stream->Transfer(&field64, sizeof(field64));
    stream->Transfer(&field68, sizeof(field68));
    stream->Transfer(&timer, sizeof(timer));
    stream->Transfer(&interval, sizeof(interval));
    stream->Transfer(&elapsed, sizeof(elapsed));
    stream->Transfer(&limit, sizeof(limit));
    stream->Transfer(&expired, sizeof(expired));
    stream->Transfer(&field7D, sizeof(field7D));
    stream->Transfer(&time, sizeof(time));
    stream->Transfer(&variant, sizeof(variant));

    if (stream->mode == SaveStream::Read) {
        PetActor* actor = Field<PetActor*>(gRuntimeState, 0x400);
        if (actor) {
            RestorePetActorState(actor, true, 0);
        }
    }
}
