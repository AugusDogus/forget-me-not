#include "dolphin/os.h"
#include "dolphin/thread.h"
#include "game/Dvd.h"
#include "game/Field.h"
#include "game/List.h"
#include "game/Memory.h"
#include "game/SoundStream.h"

enum StreamState {
    STREAM_FAILED = -1,
    STREAM_IDLE = 0,
    STREAM_LOADING = 1,
    STREAM_QUEUED = 2,
    STREAM_READY = 3,
    STREAM_PLAYING = 4,
    STREAM_STOPPING = 7
};

struct StreamList;
struct STMControlMono;

extern "C" {
void* memset(void*, int, size_t);
void FreeRingBufferSlot(void*, void*);
extern u8 lbl_8031571C[];
extern u8 lbl_803156EC[];
void AllocateMonoStream(STMControlMono*, s32, void*);
void ApplyMonoStreamMix(void*);
bool PrimeMonoStream(STMControlMono*, bool);
u32 RefillMonoStream(void*, u32, void*, u32, uaddr);
u32 sndStreamAllocEx(u8, void*, u32, u32, u8, u8, u8, u8, u8, u8, u32,
                     u32 (*)(void*, u32, void*, u32, uaddr), uaddr, void*);
void sndStreamFree(u32);
void sndStreamDeactivate(u32);
bool sndStreamActivate(u32);
void sndStreamMixParameterEx(u32, u8, u8, u8, u8, u8);
void sndStreamFrq(u32, u32);
void sndStreamADPCMParameter(u32, void*);
void sndStreamARAMUpdate(u32, u32, u32, u32, u32);
void ReleaseMonoStreamBuffer(STMControlMono*);
bool StopMonoStream(STMControlMono*);
void AbortMonoStream(STMControlMono*);
bool ActivateMonoStream(STMControlMono*);
}

struct StreamList : ListNode<StreamList>, IntrusiveList<STMControlMono> {
    virtual ~StreamList();

    static void operator delete(void* p) {
        FreeRingBufferSlot(lbl_803156EC, p);
    }

    void StartReady();
};

struct STMControlMono : ListNode<STMControlMono>, DvdCallback {
    u32 stream;
    u32* output;
    StreamState state;
    DvdFile file;
    bool secondHalf;
    bool externalBuffer;
    u8* buffer;
    s32 length;
    u32 samples;
    u32 dataLength;
    u32 current;
    bool loop;
    u8 draining;
    bool error;
    u8 volume;
    u8 pan;
    u8 auxA;
    u8 auxB;
    u32 loopOffset;
    u32 played;
    u32 partial;
    StreamList* list;
    DspHeader* header;
    s16 channels;
    s16 channel;

    STMControlMono(char*, StreamList*, DspHeader*, s16, s16, u32*);
    virtual ~STMControlMono();

    static void operator delete(void* p) {
        FreeRingBufferSlot(lbl_8031571C, p);
    }

    virtual bool Complete(DvdFile*, s32, DvdCommand);

    void Mix() {
        u8 vol = volume;
        if (state == STREAM_STOPPING) {
            vol = 0;
        }
        if (stream != 0xFFFFFFFF) {
            sndStreamMixParameterEx(stream, vol, pan, 0, auxA, auxB);
        }
    }

    void Update() {
        u32 half = samples / 2;
        u32 count;
        if (!partial || draining) {
            count = half;
        } else {
            count = partial * 14 / 8;
        }
        sndStreamARAMUpdate(stream, secondHalf ? half : 0, count, 0, 0);
        secondHalf = !secondHalf;
    }

    s32 FileOffset() {
        s32 block = length / 2;
        s32 offset = block * channel + current / block * (block * channels) + current % block;
        s32 base = channels * sizeof(DspHeader);
        offset = base + offset;
        return 0x40 + offset;
    }

    bool ReadNext() {
        u32 half;
        BOOL enabled = OSDisableInterrupts();
        if (current >= dataLength) {
            if (length >= dataLength) {
#ifdef AWL_HOST
                OSRestoreInterrupts(enabled);
#else
                // The original exits here without restoring interrupts.
#endif
                return true;
            }
            current = loopOffset;
        }
        half = length / 2;
        u8* dst = buffer + (secondHalf ? half : 0);
        if (current + half > dataLength && !loop) {
            draining = 1;
        }
        file.SetCallback(this);
        bool result = file.ReadAsync(dst, half, FileOffset());
#ifdef AWL_HOST
        if (!result) {
            file.SetCallback(NULL);
            state = STREAM_FAILED;
            error = true;
            sndStreamDeactivate(stream);
        }
#endif
        current += half;
        OSRestoreInterrupts(enabled);
        return result;
    }
};

#ifdef AWL_HOST
extern "C" const u32 AwlMonoStreamSize = sizeof(STMControlMono);

extern "C" void AwlSetMonoStreamPan(STMControlMono* stream, u8 value) {
    stream->pan = value;
    stream->Mix();
}

extern "C" void ApplyMonoStreamMix(void* stream) {
    static_cast<STMControlMono*>(stream)->Mix();
}

extern "C" bool AwlMonoStreamFinished(const STMControlMono* stream) {
    return stream->state == STREAM_IDLE || stream->state == STREAM_FAILED;
}

extern "C" void SetAllStreamChannelVolumes(StreamList* group, u8 volume) {
    for (ListNode<STMControlMono>* node = group->head.next; node != &group->tail; node = node->next) {
        node->value->volume = volume;
        node->value->Mix();
    }
}

extern "C" void EnableStreamLooping(StreamList* group) {
    for (ListNode<STMControlMono>* node = group->head.next; node != &group->tail; node = node->next) {
        node->value->loop = true;
    }
}

extern "C" void AbortMonoStream(STMControlMono* stream) {
    StopMonoStream(stream);
    stream->error = true;
}
#endif

inline void StreamList::StartReady() {
    ListNode<STMControlMono>* first = head.next;
    ListNode<STMControlMono>* end = &tail;
    for (ListNode<STMControlMono>* node = first; node != end; node = node->next) {
        if (node->value->state != STREAM_READY) {
            return;
        }
    }
    for (ListNode<STMControlMono>* node = first; node != end; node = node->next) {
#ifdef AWL_HOST
        if (!ActivateMonoStream(node->value)) {
            for (ListNode<STMControlMono>* other = first; other != end; other = other->next)
                AbortMonoStream(other->value);
            return;
        }
#else
        ActivateMonoStream(node->value);
#endif
    }
}

struct StreamIterator {
    ListNode<STMControlMono>* link;
};

static inline void DeleteStreams(IntrusiveList<STMControlMono>& list) {
    StreamIterator node = {list.head.next};
    while (node.link != &list.tail) {
        STMControlMono* stream = node.link->value;
        node.link = node.link->next;
        delete stream;
    }
}

StreamList::~StreamList() {
    DeleteStreams(*this);
}

extern "C" {
bool AreAllStreamChannelsNonIdle(StreamList* self) {
    ListNode<STMControlMono>* end = &self->tail;
    bool ready = false;
    for (ListNode<STMControlMono>* node = self->head.next; node != end; node = node->next) {
        ready = true;
#ifdef AWL_HOST
        if (AwlMonoStreamFinished(node->value)) {
#else
        if (node->value->state == STREAM_IDLE) {
#endif
            return false;
        }
    }
    return ready;
}

void AllocateStreamChannels(StreamList* self, s32 size, void** buffers) {
    ListNode<STMControlMono>* end = &self->tail;
    for (ListNode<STMControlMono>* node = self->head.next; node != end; node = node->next) {
        void* buffer = buffers == NULL ? NULL : *buffers++;
        AllocateMonoStream(node->value, size, buffer);
    }
}

static inline STMControlMono* StreamAt(StreamList* self, s16 index) {
    ListNode<STMControlMono>* end = &self->tail;
    for (ListNode<STMControlMono>* node = self->head.next; node != end;
         node = node->next, --index) {
        if (index == 0) {
            return node->value;
        }
    }
    return NULL;
}

void SetStreamChannelVolume(StreamList* self, u8 volume, s16 index) {
    STMControlMono* stream = StreamAt(self, index);
    if (stream) {
        stream->volume = volume;
        ApplyMonoStreamMix(stream);
    }
}

bool StartStreamChannels(StreamList* self) {
    ListNode<STMControlMono>* end = &self->tail;
    for (ListNode<STMControlMono>* node = self->head.next; node != end; node = node->next) {
        if (!PrimeMonoStream(node->value, true)) {
            return false;
        }
    }
    return true;
}

bool StopStreamChannels(StreamList* self) {
    ListNode<STMControlMono>* end = &self->tail;
    ListNode<STMControlMono>* node = self->head.next;
    bool stopped = true;
    for (; node != end; node = node->next) {
        if (!StopMonoStream(node->value)) {
            stopped = false;
        }
    }
    return stopped;
}
}

STMControlMono::STMControlMono(char* path, StreamList* owner, DspHeader* dsp, s16 count, s16 index,
                               u32* id)
    : ListNode<STMControlMono>(this), stream(-1), output(id), state(STREAM_IDLE), file(path, 2),
      secondHalf(false), externalBuffer(false), buffer(NULL), length(0), samples(0),
      dataLength((dsp->nibbles >> 1) & ~31), current(0), loop(dsp->loop != 0), draining(0),
      error(false), volume(127), pan(64), auxA(0), auxB(0), loopOffset(0), played(0), partial(0),
      list(owner), header(dsp), channels(count), channel(index) {
    if (!output) {
        output = &stream;
    }
#ifdef AWL_HOST
    if (!file.IsOpen()) {
#else
    if (!Field<bool>(&file, 0x54)) {
#endif
        state = STREAM_FAILED;
        error = true;
        return;
    }
}

STMControlMono::~STMControlMono() {
    StopMonoStream(this);
#ifdef AWL_HOST
    // DVDClose may cancel an outstanding transfer during file destruction.
    file.SetCallback(NULL);
#endif
    sndStreamFree(stream);
    ReleaseMonoStreamBuffer(this);
    stream = -1;
    *output = -1;
}

extern "C" void AllocateMonoStream(STMControlMono* self, s32 size, void* buffer) {
#ifdef AWL_HOST
    const u32 half = size / 2;
    const u64 headerSize = sizeof(StreamHeader) + self->channels * sizeof(DspHeader);
    if (!self->file.IsOpen() || size <= 0 || (size & 63) || (reinterpret_cast<uaddr>(buffer) & 31) ||
        !self->dataLength || headerSize + u64((self->dataLength + half - 1) / half) * half * self->channels >
                                 self->file.DataSize()) {
        self->state = STREAM_FAILED;
        self->error = true;
        *self->output = 0xFFFFFFFF;
        return;
    }
#endif
    if (!self->externalBuffer) {
        delete[] self->buffer;
    } else {
        self->externalBuffer = false;
    }
    self->buffer = NULL;
    if (self->stream != 0xFFFFFFFF) {
        sndStreamFree(self->stream);
    }
    s32 available = self->file.Size() - (0x40 + self->channels * sizeof(DspHeader));
    if (size > available) {
        size = available;
    }
    if (buffer == NULL) {
        self->buffer = new ("SoundControlManager.cpp", 1009) u8[size];
    } else {
        self->buffer = static_cast<u8*>(buffer);
        self->externalBuffer = true;
    }
    self->length = size;
    self->samples = self->length * 14 / 8;
    // Start inactive with manual ARAM updates. Format zero is ADPCM.
    u32 flags = self->header->format == 0 ? 0x30001 : 0x30000;
    *self->output = self->stream = sndStreamAllocEx(
        255, self->buffer, self->samples, self->header->rate, self->volume, self->pan, 0, 0, 0, 0,
        flags, RefillMonoStream, reinterpret_cast<uaddr>(self), NULL);
    if (self->stream == 0xFFFFFFFF) {
        self->state = STREAM_FAILED;
        self->error = true;
        return;
    }
    if (self->dataLength < self->length) {
        memset(self->buffer + self->dataLength, 0, self->length - self->dataLength);
    }
}

extern "C" u32 RefillMonoStream(void*, u32 len1, void*, u32 len2, uaddr user) {
    u32 played = len1 + len2;
    STMControlMono* self = reinterpret_cast<STMControlMono*>(user);
    if (self->state == STREAM_STOPPING) {
        if (!self->file.IsBusy()) {
            self->state = self->error ? STREAM_FAILED : STREAM_IDLE;
            sndStreamDeactivate(self->stream);
        }
        return 0;
    }
    u32 count = self->partial ? self->partial * 14 / 8 : self->samples / 2;
    if (self->played + played < count) {
        self->played += played;
    } else {
        if (!self->draining) {
            if (self->file.IsBusy()) {
                if (!self->error) {
                    self->error = true;
                    if (self->stream != 0xFFFFFFFF) {
                        sndStreamMixParameterEx(self->stream, 0, self->pan, 0, self->auxA,
                                                self->auxB);
                    }
                }
                return 0;
            }
            if (self->error) {
                self->error = false;
                self->Mix();
            }
            played = count - self->played;
            self->ReadNext();
        } else {
            u32 half = self->length / 2;
            memset(self->buffer + (self->secondHalf ? half : 0), 0, half);
            self->Update();
            if (self->draining++ >= 3) {
                StopMonoStream(self);
            }
        }
        self->partial = 0;
        self->played = 0;
    }
    return played;
}

bool STMControlMono::Complete(DvdFile* dvd, s32 result, DvdCommand) {
#ifdef AWL_HOST
    // A native DvdFile starts with a vptr. Use the completion result supplied
    // by the DVD callback instead of reading a command block at offset zero.
    switch (result >= 0 ? DVD_STATE_END :
            result == DVD_RESULT_CANCELED ? DVD_STATE_CANCELED : DVD_STATE_FATAL_ERROR) {
#else
    switch (DVDGetCommandBlockStatus(&Field<DVDCommandBlock>(dvd, 0))) {
#endif
    case DVD_STATE_END:
        switch (state) {
        case STREAM_QUEUED:
            state = STREAM_READY;
            list->StartReady();
            break;
        case STREAM_LOADING:
            state = STREAM_QUEUED;
            break;
        case STREAM_PLAYING:
            Update();
            break;
        case STREAM_STOPPING:
            state = STREAM_IDLE;
            sndStreamDeactivate(stream);
            break;
        default:
            OSReport("unknown state in STMControlMono::callback():%d\n", state);
            AbortMonoStream(this);
            state = STREAM_FAILED;
            break;
        }
        break;
    case DVD_STATE_CANCELED:
        state = STREAM_IDLE;
        sndStreamDeactivate(stream);
        break;
    default:
        state = STREAM_FAILED;
        AbortMonoStream(this);
        break;
    }
    return false;
}

static inline void StartList(STMControlMono* self) {
    self->list->StartReady();
}

extern "C" bool PrimeMonoStream(STMControlMono* self, bool activate) {
    switch (self->state) {
#ifdef AWL_HOST
    case STREAM_FAILED:
        // The silent host cannot allocate a voice. Avoid issuing a DVD read.
        return false;
#endif
    case STREAM_READY:
        if (activate) {
            StartList(self);
        }
        return true;
    default:
        StreamState state = STREAM_QUEUED;
        if (!activate) {
            state = STREAM_LOADING;
        }
        self->state = state;
        return self->ReadNext();
    }
}

extern "C" bool ActivateMonoStream(STMControlMono* self) {
    self->Mix();
    sndStreamFrq(self->stream, self->header->rate);
    sndStreamADPCMParameter(self->stream, self->header->coefficients);
    self->Update();
    if (sndStreamActivate(self->stream)) {
        self->state = STREAM_PLAYING;
#ifdef AWL_HOST
        return self->ReadNext();
#else
        self->ReadNext();
        return true;
#endif
    }
    return false;
}

extern "C" bool StopMonoStream(STMControlMono* self) {
#ifdef AWL_HOST
    if (self->stream == 0xFFFFFFFF) return true;
#endif
    BOOL enabled = OSDisableInterrupts();
    self->volume = 0;
    self->Mix();
    bool stopped;
    if (!self->file.IsBusy()) {
        self->state = self->error ? STREAM_FAILED : STREAM_IDLE;
        sndStreamDeactivate(self->stream);
        stopped = true;
    } else {
        self->state = STREAM_STOPPING;
        stopped = false;
    }
    OSRestoreInterrupts(enabled);
    return stopped;
}
