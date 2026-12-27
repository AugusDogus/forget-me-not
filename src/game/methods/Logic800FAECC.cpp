#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include "game/Task.h"
#include "dolphin/types.h"
#include "game/LoadQueue.h"
#include "game/Message.h"
#ifdef AWL_HOST
#include "data/desktop_messages.h"
#endif

struct MapTree;

struct LampGlow : DrawTask {
    virtual ~LampGlow();
    virtual s32 Draw(u32);
    MapTree* tree;
};

struct LampReflection : DrawTask {
    virtual ~LampReflection();
    virtual s32 Draw(u32);
    MapTree* tree;
};

struct Billboard {
    Billboard();
    ~Billboard();
    u32 field00;
    Vec position;
    u8 data[0x28];
    GXColor color;
    u8 tail[0x30];
};

struct LampBillboard : Billboard {
    ~LampBillboard();
};

static LampGlow glow;
static LampReflection reflection;
static LampBillboard billboard;

struct Text;
extern Text* gMessageBank;

struct Text : Singleton<Text, &gMessageBank> {
    Text(int load);
    u8 buffer[0x11E80];
    ResourceArchive archive;
    u8 field11EA8[0x18];
};

struct TextFile {
    const char* cache;
    const char* path;
};

struct TextBlock {
    u32 header[2];
    u32 offsets[1];
};

struct TextPage {
    TextPage() : block(NULL) {}

    virtual ~TextPage() {}

    TextBlock* block;

    const u8* Entry(u32 index) {
        return reinterpret_cast<u8*>(block) + block->offsets[index];
    }
};

extern "C" {
extern const TextFile messageBankPaths[70];
void LoadMessageArchive(Text*);
TextBlock* LoadMessagePage(Text*, u8);
}

Text::Text(int load) : Singleton<Text, &gMessageBank>(this) {
    if (static_cast<u8>(load)) {
        LoadMessageArchive(this);
    }
}

extern "C" void LoadMessageArchive(Text* self) {
    FileManager* files = FileManager::Instance();
    LoadQueue* queue = LoadQueue::Instance();
    AramCache* cache = AramCache::Instance();
    ArchiveManager* archives = ArchiveManager::Instance();
    self->archive.Open(files->Load("Message.arc"));
    archives->Mount(&self->archive);
    queue->Reset();
    for (u32 i = 0; i < 70; ++i) {
        const TextFile* entry = &messageBankPaths[i];
        if (entry->cache) {
            cache->Reserve(entry->cache, files->Size(entry->path));
            queue->Cache(entry->cache, entry->path);
        }
    }
    queue->Wait();
}

extern "C" const u8* GetMessageText(Text* self, u8 page, u32 index) {
    if (page == 59) {
        if (index > 1004) {
            page = 62;
            index -= 1005;
        } else if (index > 669) {
            page = 61;
            index -= 670;
        } else if (index > 334) {
            page = 60;
            index -= 335;
        }
    }
    TextBlock* block = LoadMessagePage(self, page);
    TextPage reader;
    reader.block = block;
#ifdef AWL_HOST
    return awl::desktopMessage(page, index, reader.Entry(index));
#else
    return reader.Entry(index);
#endif
}

extern "C" TextBlock* LoadMessagePage(Text* self, u8 page) {
    const TextFile* entry = &messageBankPaths[page];
    if (!entry->cache) {
        return static_cast<TextBlock*>(gFiles->Load(entry->path));
    }
    gFiles->Read(entry->cache, self->buffer);
    return reinterpret_cast<TextBlock*>(self->buffer);
}

struct MessageFormat {
    virtual ~MessageFormat();
    const u8* strings[8];
    s32 numbers[8];
    u32 arguments[8];
    u32 flags;
};

inline Message::~Message() {}

struct MeasureMessage : Message {
    MeasureMessage(MessageFormat* format)
        : Message(8, format->arguments), size(0), format(format) {}

    virtual ~MeasureMessage();
    bool Unhandled(const u8* token);
    bool On26(const u8* token);
    bool On25(const u8* token);
    bool On21(const u8* token);
    bool On24(const u8* token);
    bool On20(const u8* token);
    bool On23(const u8* token);
    bool On22(const u8* token);
    bool On27(const u8* token);
    bool On28(const u8* token);
    bool On29(const u8* token);
    bool On2A(const u8* token);
    bool On2B(const u8* token);
    bool On2C(const u8* token);
    bool On2D(const u8* token);
    bool On37(const u8* token);
    bool On38(const u8* token);

    u32 size;
    MessageFormat* format;
};

MeasureMessage::~MeasureMessage() {}

struct WriteMessage : Message {
    u8* output;
    MessageFormat* format;
};

extern "C" {
u32 MeasureMessageNumberBytes(s32);
u8* WriteFormattedMessage(MessageFormat*, u8*, const u8*);
u32 MeasureFormattedMessageBytes(MessageFormat*, const u8*);

void ResetMessageFormat(MessageFormat* self) {
    for (s32 i = 0; i < 8; ++i) {
        self->strings[i] = NULL;
    }
    for (s32 i = 0; i < 8; ++i) {
        self->numbers[i] = 0;
    }
    for (s32 i = 0; i < 8; ++i) {
        self->arguments[i] = 0;
    }
    self->flags = 0;
}

bool MeasureStringArgumentToken(MeasureMessage* self, const u8* token) {
    u32 index = self->Argument(token, 0);
    u32 size = MeasureFormattedMessageBytes(self->format, self->format->strings[index]);
    u32 length = size;
    if (size != 0) {
        length = size - 1;
    }
    self->size += length;
    return false;
}

bool MeasureNumberArgumentToken(MeasureMessage* self, const u8* token) {
    u32 index = self->Argument(token, 0);
    u32 size = MeasureMessageNumberBytes(self->format->numbers[index]);
    u32 length = size;
    if (size != 0) {
        length = size - 1;
    }
    u32 digits = length >> 1;
    u32 width = self->Argument(token, 1);
    if (digits < width) {
        length += width - digits;
    }
    self->size += length;
    return false;
}

bool WriteLiteralMessageToken(WriteMessage* self, const u8* token) {
    u32 length = self->Length(token);
    u8* out = self->output;
    for (u32 i = 0; i < length; ++i) {
        out[i] = token[i];
    }
    self->output += length;
    return false;
}

bool WriteStringArgumentToken(WriteMessage* self, const u8* token) {
    u32 index = self->Argument(token, 0);
    self->output = WriteFormattedMessage(self->format, self->output, self->format->strings[index]);
    return false;
}

u32 MeasureFormattedMessageBytes(MessageFormat* self, const u8* token) {
    MeasureMessage reader(self);
    while (token) {
        token = reader.Step(token);
    }
    return reader.size;
}
}

LampGlow::~LampGlow() {}

LampReflection::~LampReflection() {}

#ifdef AWL_HOST
#include "sdk/boot.h"
#include "game/Memory.h"
extern "C" void AwlCreateText(const char* source, int line, int load) {
    new (source, line) Text(load);
}
#endif
