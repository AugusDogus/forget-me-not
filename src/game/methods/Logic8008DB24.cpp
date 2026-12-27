#include "game/BroadcastSchedule.h"
#include "game/Memory.h"
#include "game/FrameEvents.h"
#include "game/Random.h"

struct MenuText {
    MenuText();
    virtual ~MenuText();
    u32 capacity;
    u8* data;
};

struct MenuFormatter {
    MenuFormatter();

    virtual ~MenuFormatter() {}

    const u8* text[8];
    u32 numbers[8];
    u8 data44[0x24];
};

extern "C" {
extern void* gMessageBank;
const u8* GetMessageText(void*, u32, u32);
u32 MeasureFormattedMessageBytes(MenuFormatter*, const u8*);
u8* FormatMessageIntoBuffer(MenuFormatter*, u8*, const u8*);
u8* GetTextBufferData(const MenuText*);
MenuText* AssignTextBufferMessage(MenuText*, const u8*);
void ReserveTextBuffer(MenuText*, u32);

extern s16 lbl_80346EC8, lbl_80346ECA;
void* memcpy(void*, const void*, size_t);
s32 GetCurrentBroadcastSlot();
}

struct TemporaryText : MenuText {
    explicit TemporaryText(const u8*);
    virtual ~TemporaryText();
};

static const s32 episodeCounts[9] = {10, 10, 10, 10, 10, 10, 10, 10, 10};

BroadcastSchedule::BroadcastSchedule() {
    Reset();
    Refresh();
}

BroadcastSchedule::~BroadcastSchedule() {}

extern "C" void MarkCurrentBroadcastWatched(BroadcastSchedule* self, bool watched) {
    if (watched)
        self->history.seen[GetCurrentBroadcastSlot()] = true;
}

void BroadcastSchedule::Reset() {
    s32 i;
    for (i = 0; i < 3; ++i)
        choices[i] = 0;
    for (i = 0; i < 9; ++i) {
        history.episode[i] = 0;
        history.seen[i] = false;
    }
    current.segment = 0;
    current.offset = 0;
    current.nightIndex = 0;
    current.mode = 2;
}

extern "C" {
void RandomizeBroadcastChoices(BroadcastSchedule* self) {
    s32 minimum;
    for (s32 i = 0; i < 3; ++i) {
        minimum = lbl_80346EC8;
        self->choices[i] = minimum + NextRandom() % (lbl_80346ECA - minimum + 1);
    }
}

void AdvanceWatchedBroadcastEpisodes(BroadcastSchedule* self) {
    ProgramHistory* history = &self->history;
    // The save format copies nine halfwords from the word-sized episode table.
#ifdef AWL_HOST
    for (s32 i = 0; i < 9; ++i) {
        const u32 count = episodeCounts[i / 2];
        self->limits[i] = static_cast<s16>(i % 2 == 0 ? count >> 16 : count);
    }
#else
    memcpy(self->limits, episodeCounts, sizeof(self->limits));
#endif
    for (s32 i = 0; i < 9; ++i) {
        if (history->seen[i]) {
            ++history->episode[i];
            if (history->episode[i] >= self->limits[i])
                history->episode[i] = 0;
        }
    }
}

MenuText* FormatBroadcastReport(BroadcastSchedule* self, MenuText* out) {
    void* messages = gMessageBank;
    MenuFormatter formatter;
    formatter.text[0] = GetMessageText(messages, 0x35, self->choices[0] + 0x7F);
    formatter.text[1] = GetMessageText(messages, 0x35, self->choices[1] + 0x82);
    formatter.text[2] = GetMessageText(messages, 0x35, self->choices[2] + 0x85);
    TemporaryText format(GetMessageText(messages, 0x35, 0x7E));
    ReserveTextBuffer(out, MeasureFormattedMessageBytes(&formatter, GetTextBufferData(&format)));
    FormatMessageIntoBuffer(&formatter, GetTextBufferData(out), GetTextBufferData(&format));
    return out;
}

MenuText* GetBroadcastEpisodeText(BroadcastSchedule* self, MenuText* out) {
    void* messages = gMessageBank;
    s32 show = GetCurrentBroadcastSlot();
    s32 offset = 0;
    for (s32 i = 0; i < show; ++i)
        offset += episodeCounts[i];
    offset += self->history.episode[show];
    AssignTextBufferMessage(out, GetMessageText(messages, 0x35, offset + 0x24));
    return out;
}

MenuText* GetBroadcastSegmentText(BroadcastSchedule* self, MenuText* out) {
    void* messages = gMessageBank;
    s32 hour = gClock->Hour();
    s32 channel;
    s32 index;
    if (hour >= 23 || hour <= 4) {
        index = self->current.nightIndex;
        channel = 56;
    } else {
        index = self->current.segment + self->current.offset;
        channel = self->current.channel;
    }
    AssignTextBufferMessage(out, GetMessageText(messages, static_cast<u8>(channel), index));
    return out;
}
}
