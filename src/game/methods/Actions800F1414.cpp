#include "game/Field.h"
#include "game/Message.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
typedef ConversationWindow DialogTask;
#else
struct DialogTask;
#endif
struct MessageFormat;

struct MeasureMessage : Message {
    u32 size;
    MessageFormat* format;

    void MeasureName(const u8* name);
};

struct WriteMessage : Message {
    u8* output;
    MessageFormat* format;

    void WriteName(const u8* name);
};

struct NumericField {
    const u32* table;
    u32 width;
    bool leadingZeros;
};

#ifdef AWL_HOST
#include "game/TextBuffer.h"
#else
struct TextBuffer {
    virtual ~TextBuffer();
    u32 capacity;
    u8* data;
};

struct TemporaryTextBuffer : TextBuffer {};
#endif

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SavedNames NameList;
#else
struct NameList {
    u8 fields[8];
    u8 names[58][15];
};

struct NameSave {
    u8 fields[0x11D00];
    NameList names;
};
#endif

extern "C" {
s32 abs(s32);
u32 MeasureFormattedMessageBytes(MessageFormat*, const u8*);
u8* WriteFormattedMessage(MessageFormat*, u8*, const u8*);
u8* FormatPaddedMessageNumber(NumericField*, u8*, s32);
u8* WriteUnpaddedNumberField(NumericField*, u8*, s32);
void SetTextBufferMessage(TextBuffer*, const u8*);
u32 AccumulateMessageDigitBytes(u32 length, u32 divisor, u32 value);
const u8* GetItemName(s32);
const u8* GetFarmCropName(u32);
const u8* GetPersonName(s32);
const u8* GetSavedLivestockName(s32);
const u8* GetSavedNameForToken24();
const u8* GetSavedDogName();
const u8* GetSavedCatName();
const u8* GetAlternatePlayerName();
void* AllocateLowArenaBlock(u32, const char*, s32);
void FreeLowArenaBlock(void*);
void* AllocateHighArenaBlock(u32, const char*, s32);
void FreeHighArenaBlock(void*);
u32 GetMessageTokenArgument(const Message*, const u8* token, s32 index);
extern DialogTask* gDialogTask;
#ifndef AWL_HOST
extern NameSave* gSaveGame;
#endif
}

inline void MeasureMessage::MeasureName(const u8* name) {
    u32 bytes = MeasureFormattedMessageBytes(format, name);
    u32 length = bytes;
    if (bytes != 0) {
        length = bytes - 1;
    }
    size += length;
}

inline void WriteMessage::WriteName(const u8* name) {
    output = WriteFormattedMessage(format, output, name);
}

extern "C" {
bool IsDialogueWindowActive() {
#ifdef AWL_HOST
    return gDialogTask->dialog.status != DialogContents::Idle;
#else
    return Field<s32>(gDialogTask, 0x48) != 0;
#endif
}

bool MeasureLivestockNameToken(MeasureMessage* self, const u8* token) {
    self->MeasureName(GetSavedLivestockName(GetMessageTokenArgument(self, token, 0)));
    return false;
}

bool MeasureSavedNameToken24(MeasureMessage* self, const u8*) {
    self->MeasureName(GetSavedNameForToken24());
    return false;
}

bool MeasurePersonNameToken(MeasureMessage* self, const u8* token) {
    self->MeasureName(GetPersonName(GetMessageTokenArgument(self, token, 0)));
    return false;
}

bool MeasureDogNameToken(MeasureMessage* self, const u8*) {
    self->MeasureName(GetSavedDogName());
    return false;
}

bool MeasureCatNameToken(MeasureMessage* self, const u8*) {
    self->MeasureName(GetSavedCatName());
    return false;
}

bool MeasureAlternatePlayerNameToken(MeasureMessage* self, const u8*) {
    self->MeasureName(GetAlternatePlayerName());
    return false;
}

bool WriteFarmCropNameToken(WriteMessage* self, const u8* token) {
    self->WriteName(GetFarmCropName(GetMessageTokenArgument(self, token, 0)));
    return false;
}

bool WriteItemNameToken(WriteMessage* self, const u8* token) {
    self->WriteName(GetItemName(GetMessageTokenArgument(self, token, 0)));
    return false;
}

bool WriteLivestockNameToken(WriteMessage* self, const u8* token) {
    self->WriteName(GetSavedLivestockName(GetMessageTokenArgument(self, token, 0)));
    return false;
}

bool WriteSavedNameToken24(WriteMessage* self, const u8*) {
    self->WriteName(GetSavedNameForToken24());
    return false;
}

bool WritePersonNameToken(WriteMessage* self, const u8* token) {
    self->WriteName(GetPersonName(GetMessageTokenArgument(self, token, 0)));
    return false;
}

bool WriteDogNameToken(WriteMessage* self, const u8*) {
    self->WriteName(GetSavedDogName());
    return false;
}

bool WriteCatNameToken(WriteMessage* self, const u8*) {
    self->WriteName(GetSavedCatName());
    return false;
}

bool WriteAlternatePlayerNameToken(WriteMessage* self, const u8*) {
    self->WriteName(GetAlternatePlayerName());
    return false;
}

u8* WriteNumberFieldSpace(u8* output) {
    *output = 2;
    return output + 1;
}

u8* FormatNumberField(NumericField* field, u8* output, s32 value) {
    if (field->width != 0) {
        return FormatPaddedMessageNumber(field, output, value);
    }
    return WriteUnpaddedNumberField(field, output, value);
}

TextBuffer* AssignTextBufferMessage(TextBuffer* buffer, const u8* message) {
    SetTextBufferMessage(buffer, message);
    return buffer;
}

TextBuffer* CopyTextBuffer(TextBuffer* buffer, TextBuffer* source) {
    return AssignTextBufferMessage(buffer, source->data);
}

u8* AllocateTextBufferData(TextBuffer*, u32 size) {
    return static_cast<u8*>(AllocateLowArenaBlock(size, "Text.cpp", 1002));
}

void ReleaseTextBufferData(TextBuffer*, u8* data) {
    FreeLowArenaBlock(data);
}

u8* AllocateTemporaryTextBufferData(TemporaryTextBuffer*, u32 size) {
    return static_cast<u8*>(AllocateHighArenaBlock(size, "Text.cpp", 1040));
}

void ReleaseTemporaryTextBufferData(TemporaryTextBuffer*, u8* data) {
    FreeHighArenaBlock(data);
}

u32 MeasureMessageNumberBytes(s32 number) {
    u32 length = 1;
    if (number < 0) {
        length = 3;
    }
    return AccumulateMessageDigitBytes(length, 10, abs(number));
}

const u8* GetSavedLivestockName(s32 index) {
    const NameList* names = &gSaveGame->names;
    return names->names[index + 37];
}

const u8* GetSavedNameForToken24() {
    return gSaveGame->names.names[3];
}

const u8* GetSavedDogName() {
    return gSaveGame->names.names[53];
}

const u8* GetSavedCatName() {
    return gSaveGame->names.names[54];
}
}
