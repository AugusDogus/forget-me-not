#include "game/Field.h"
#include "game/GameTime.h"
#include "game/ObjectBoxStorage.h"

namespace {
struct AnimalStream : BoxStream {
    virtual void TransferTime(GameTime* time) = 0;

    void TransferStat(s32& value) {
        Transfer(&value, sizeof(value));
    }

    void TransferFlag(u8& flag) {
        Transfer(&flag, sizeof(flag));
    }
};

struct MovementRecord {
    virtual ~MovementRecord();
    virtual void Serialize(AnimalStream*) = 0;
};
} // namespace

extern "C" {
void SerializeAnimalRecord(void*, AnimalStream*);

void SerializeBirdRecord(void* self, AnimalStream* stream) {
    SerializeAnimalRecord(self, stream);
    Field<MovementRecord>(self, 0x24).Serialize(stream);
    stream->TransferStat(Field<s32>(self, 0x6C));
    stream->TransferStat(Field<s32>(self, 0x70));
    stream->TransferStat(Field<s32>(self, 0x74));
    stream->TransferStat(Field<s32>(self, 0x80));
    stream->TransferStat(Field<s32>(self, 0x8C));
    stream->TransferTime(&Field<GameTime>(self, 0x98));
    stream->TransferTime(&Field<GameTime>(self, 0xA0));
    stream->TransferStat(Field<s32>(self, 0xA8));
    stream->TransferStat(Field<s32>(self, 0xB4));
    stream->TransferStat(Field<s32>(self, 0xC0));
    stream->TransferStat(Field<s32>(self, 0xCC));
    stream->TransferStat(Field<s32>(self, 0xD8));
    stream->TransferStat(Field<s32>(self, 0xE4));
    stream->TransferTime(&Field<GameTime>(self, 0xF0));
    stream->TransferStat(Field<s32>(self, 0xF8));
    stream->TransferFlag(Field<u8>(self, 0x104));
    stream->TransferFlag(Field<u8>(self, 0x105));
    stream->TransferFlag(Field<u8>(self, 0x106));
    stream->TransferFlag(Field<u8>(self, 0x107));
    stream->TransferTime(&Field<GameTime>(self, 0x108));
    stream->TransferTime(&Field<GameTime>(self, 0x110));
    stream->TransferTime(&Field<GameTime>(self, 0x118));
    stream->TransferTime(&Field<GameTime>(self, 0x120));
    stream->TransferStat(Field<s32>(self, 0x128));

    u8 reserved[40];
    stream->Transfer(reserved, sizeof(reserved));
}
}
