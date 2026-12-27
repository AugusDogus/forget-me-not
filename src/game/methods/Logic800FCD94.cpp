#include "dolphin/types.h"
#include "game/FileManager.h"

extern "C" {
u32 CountMessageBytes(const u8*);
void CopyMessageTokens(u8*, const u8*, u32);
}

#include "game/TextBuffer.h"

TemporaryTextBuffer::TemporaryTextBuffer(u32 size) {
    Reserve(size);
}

TemporaryTextBuffer::TemporaryTextBuffer(const u8* message) {
    if (message) {
        Reserve(CountMessageBytes(message));
        CopyMessageTokens(data, message, 0);
    }
}

TemporaryTextBuffer::~TemporaryTextBuffer() {
    Clear();
}

struct MessagePath {
    const char* file;
    const char* archive;
};

struct MessageData {
    u32 marker;
    u32 count;
    u32 offsets[1];
};

struct MessageTable {
    virtual ~MessageTable() {}

    MessageData* data;

    MessageTable() : data(NULL) {}

    const u8* Text(u32 index) {
        return reinterpret_cast<u8*>(data) + data->offsets[index];
    }
};

extern "C" {
extern const MessagePath messageBankPaths[];
extern MessageData* gMessageBank;
}

static inline MessageData* LoadMessageData(MessageData* buffer, u8 bank) {
    const MessagePath& path = messageBankPaths[bank];
    if (!path.file) {
        return static_cast<MessageData*>(gFiles->Load(path.archive));
    }
    gFiles->Read(path.file, buffer);
    return buffer;
}

static inline const u8* MessageText(MessageData* buffer, u32 bank, u32 index) {
    if (bank == 59U) {
        if (index > 1004) {
            bank = 62;
            index -= 1005;
        } else if (index > 669) {
            bank = 61;
            index -= 670;
        } else if (index > 334) {
            bank = 60;
            index -= 335;
        }
    }
    MessageData* data = LoadMessageData(buffer, static_cast<u8>(bank));
    MessageTable table;
    table.data = data;
    return table.Text(index);
}

extern "C" const u8* GetItemName(s32 index) {
    MessageData* messages = gMessageBank;
    return MessageText(messages, 68, index);
}
