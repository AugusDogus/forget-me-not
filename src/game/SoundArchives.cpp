#include "game/Dvd.h"
#include "game/List.h"
#include "game/Memory.h"
#include "game/ResourceArchive.h"

// The shared sound path table starts with the channel suffixes and filename buffer.
static const char* suffix[] = {"", "L", "R"};
static char buffer[128] = "";
static char archiveFormat[] = "%s/%s.arc";
static char sampleFormat[] = "%s/%s.samp";
static char filename[] = "SoundDataManager.cpp";
static char idspFormat[] = "%s/%s.idsp";
static char dspFormat[] = "%s/%s%s.dsp";

static char pathRoot[] = "sound";
static const char* directory = pathRoot;
static u8* uploadBuffer;
static DvdFile* uploadFile;

struct RingBuffer;

struct GroupInfo {
    u16 id;
    u16 reserved;
    const u16* songs;
};

struct BankInfo {
    const char* name;
    GroupInfo* groups;
};

struct SongInfo {
    u16 song;
    u16 group;
#ifdef AWL_HOST
    u32 bytes;
#endif
    void* data;

    // Lookups write the result only when the song is present.
    SongInfo() {}
    SongInfo(u16 songId, u16 groupId) : song(songId), group(groupId), data(NULL) {}
};

extern "C" {
extern RingBuffer bankPool;
extern RingBuffer groupPool;

void InitializeRingBuffer(RingBuffer*, u8**, u32, u32, u8*);
void ReleaseRingBufferStorage(RingBuffer*);
u8* AllocateRingBufferSlot(RingBuffer*, const char*, s32);
bool FreeRingBufferSlot(RingBuffer*, u8*);
s32 FindSongIndexInGroup(const GroupInfo*, u16);
GroupInfo* FindSoundGroupInfo(BankInfo*, u16);
u32 ARGetDMAStatus();
u32 ARQGetChunkSize();
void sndSetSampleDataUploadCallback(void* (*)(u32, u32), u32);
#ifdef AWL_HOST
bool sndPushGroup(void*, u16, void*, void*, void*, u32, u32, u32);
#else
bool sndPushGroup(void*, u16, void*, void*, void*);
#endif
bool sndPopGroup();
int sprintf(char*, const char*, ...);
char* strcpy(char*, const char*);
}

struct SoundGroup : ListNode<SoundGroup> {
    GroupInfo* info;
    ResourceArchive* archive;

    SoundGroup(GroupInfo* entry) : ListNode<SoundGroup>(this), info(entry) {}
    virtual ~SoundGroup();

    bool Find(u16 song, SongInfo* out) const {
#ifdef AWL_HOST
        const s32 index = FindSongIndexInGroup(info, song);
        ARCFileInfo file;
        if (index == -1 || !ARCFastOpen(&archive->handle, index + 4, &file)) return false;
        out->song = song;
        out->group = info->id;
        out->data = ARCGetStartAddrInMem(&file);
        out->bytes = ARCGetLength(&file);
        ARCClose(&file);
#else
        if (!HasSong(song)) {
            return false;
        }
        *out = SongInfo(song, info->id);
        out->data = Address(song);
#endif
        return true;
    }

    u8 HasSong(u16 song) const { return FindSongIndexInGroup(info, song) != -1 ? 1 : 0; }

    void* Address(u16 song) const {
        s32 index = FindSongIndexInGroup(info, song);
        if (index == -1) {
            return NULL;
        }
        return archive->Address(index + 4);
    }

    static void* operator new(size_t, const char* file, s32 line) {
        u8* slot = AllocateRingBufferSlot(&groupPool, file, line);
        return slot;
    }

    static void operator delete(void* p) {
        FreeRingBufferSlot(&groupPool, static_cast<u8*>(p));
    }
};

struct SoundBank : ListNode<SoundBank> {
    ResourceArchive archive;
    BankInfo* info;
    SoundGroup* first;

    SoundBank(BankInfo* entry) : ListNode<SoundBank>(this), info(entry), first(NULL) {}
    virtual ~SoundBank();

    static void* operator new(size_t, const char* file, s32 line) {
        return AllocateRingBufferSlot(&bankPool, file, line);
    }

    static void operator delete(void* p) {
        FreeRingBufferSlot(&bankPool, static_cast<u8*>(p));
    }
};

struct SoundArchives {
    IntrusiveList<SoundBank> banks;
    IntrusiveList<SoundGroup> groups;
    BankInfo* entries;

    SoundArchives();
    ~SoundArchives();
};

SoundArchives::SoundArchives() : entries(NULL) {
    InitializeRingBuffer(&bankPool, NULL, 11, sizeof(SoundBank), NULL);
    InitializeRingBuffer(&groupPool, NULL, 11, sizeof(SoundGroup), NULL);
}

SoundArchives::~SoundArchives() {
    ReleaseRingBufferStorage(&bankPool);
    ReleaseRingBufferStorage(&groupPool);
}

extern "C" {
u16 GetTopSoundGroupId(SoundArchives*);
bool FindLoadedSong(SoundArchives*, u16, SongInfo*);
SoundGroup* FindLoadedSoundGroup(SoundArchives*, u16);
SoundBank* FindLoadedSoundBank(SoundArchives*, u16);
BankInfo* FindSoundBankInfo(SoundArchives*, u16);

void* ReadSoundSampleChunk(u32 offset, u32 bytes) {
#ifdef AWL_HOST
    // The PC renderer requests the exact encoded length. DvdFile transfers
    // whole cache lines, including up to 31 bytes of padding at EOF.
    if (!uploadFile || !uploadFile->IsOpen() || !uploadBuffer || (offset & 3) ||
        bytes > ARQGetChunkSize() || offset > uploadFile->DataSize() ||
        bytes > uploadFile->DataSize() - offset) return NULL;
    bytes = (bytes + 31) & ~31u;
#endif
    // Wait for the previous upload to release the shared transfer buffer.
    while (ARGetDMAStatus() != 0) {
    }
    uploadFile->Read(uploadBuffer, bytes, offset);
    return uploadBuffer;
}

static inline u8 PushSoundGroup(ResourceArchive* arc, u16 id, SoundGroup* group) {
    group->archive = arc;
    void* project = arc->At(2);
    void* sampleDir = arc->At(3);
    void* pool = arc->At(1);
#ifdef AWL_HOST
    return sndPushGroup(project, id, NULL, sampleDir, pool, arc->Size(2), arc->Size(3), arc->Size(1));
#else
    return sndPushGroup(project, id, NULL, sampleDir, pool);
#endif
}

static inline bool OpenBank(SoundBank* bank) {
    char path[128];
    sprintf(path, archiveFormat, directory, bank->info->name);
    return bank->archive.Load(path);
}

static inline void BeginSampleUpload(SoundBank* bank) {
    char path[128];
    sprintf(path, sampleFormat, directory, bank->info->name);
    uploadFile = new (filename, 216) DvdFile(path, 2);
    uploadBuffer = new (filename, 218) u8[ARQGetChunkSize()];
    sndSetSampleDataUploadCallback(ReadSoundSampleChunk, ARQGetChunkSize());
}

s32 PushSoundArchiveGroup(SoundArchives* self, u16 id, void* memory) {
    if (FindLoadedSoundGroup(self, id)) {
        return true;
    }

    SoundBank* bank = FindLoadedSoundBank(self, id);
    BankInfo* entry;
    if (!bank) {
        entry = FindSoundBankInfo(self, id);
#ifdef AWL_HOST
        if (!entry) return false;
#endif
        bank = new (filename, 593) SoundBank(entry);
        bool loaded = memory ? bank->archive.Open(memory) : OpenBank(bank);
        if (!loaded) {
            delete bank;
            return false;
        }
        self->banks.Append(bank);
    } else {
        entry = bank->info;
    }

    SoundGroup* group = new (filename, 616) SoundGroup(FindSoundGroupInfo(entry, id));
    self->groups.Append(group);
    if (!bank->first) {
        bank->first = group;
#ifndef AWL_HOST
        // The first group owns the sample upload for the whole bank.
        BeginSampleUpload(bank);
#endif
    }
#ifdef AWL_HOST
    // The PC runtime imports each group separately, including shared banks.
    BeginSampleUpload(bank);
#endif

    u8 pushed = PushSoundGroup(&bank->archive, id, group);
    sndSetSampleDataUploadCallback(NULL, 0);
    delete[] uploadBuffer;
    uploadBuffer = NULL;
    delete uploadFile;
    uploadFile = NULL;
#ifdef AWL_HOST
    if (!pushed) {
        if (bank->first == group) delete bank;
        delete group;
    }
#endif
    return pushed != 0;
}

u16 PopSoundArchiveGroup(SoundArchives* self) {
    u16 id = GetTopSoundGroupId(self);
    if (self->groups.head.next != &self->groups.tail &&
        self->banks.head.next != &self->banks.tail) {
        SoundBank* bank = self->banks.tail.prev->value;
        SoundGroup* group = self->groups.tail.prev->value;
        if (bank->first == group) {
            delete bank;
        }
        delete group;
        sndPopGroup();
    }
    return id;
}

u16 GetTopSoundGroupId(SoundArchives* self) {
    ListNode<SoundGroup>* node = self->groups.tail.prev;
    if (node && node->value) {
        return node->value->info->id;
    }
    return 0xFFFF;
}

bool IsSongArchiveLoaded(SoundArchives* self, u16 song) {
    SongInfo info;
    if (!FindLoadedSong(self, song, &info)) {
        return false;
    }
    SoundGroup* group = FindLoadedSoundGroup(self, info.group);
    return !group ? false : group->archive != NULL;
}

bool FindLoadedSong(SoundArchives* self, u16 song, SongInfo* out) {
    ListNode<SoundGroup>* end = &self->groups.tail;
    for (ListNode<SoundGroup>* node = self->groups.head.next; node != end; node = node->next) {
        SoundGroup* group = node->value;
        SongInfo info;
        if (group->Find(song, &info)) {
            *out = info;
            return true;
        }
    }
    return false;
}

static inline u8 ContainsGroup(BankInfo* entry, u16 id) {
    return FindSoundGroupInfo(entry, id) != NULL ? 1 : 0;
}

BankInfo* FindSoundBankInfo(SoundArchives* self, u16 id) {
    for (BankInfo* entry = self->entries; entry->name; ++entry) {
        if (ContainsGroup(entry, id)) {
            return entry;
        }
    }
    return NULL;
}

int FormatSoundArchivePath(SoundArchives* self, u16 id, char* out) {
    BankInfo* entry = FindSoundBankInfo(self, id);
    if (!entry) {
        return 0;
    }
    char path[128];
    int length = sprintf(path, archiveFormat, directory, entry->name);
    if (out) {
        strcpy(out, path);
    }
    return length;
}

char* FormatSoundStreamPath(const char* name, s32 channel) {
    if (channel == 4) {
        sprintf(buffer, idspFormat, directory, name);
    } else {
        sprintf(buffer, dspFormat, directory, name, suffix[channel]);
    }
    return buffer;
}

SoundBank* FindLoadedSoundBank(SoundArchives* self, u16 id) {
    for (ListNode<SoundBank>* node = self->banks.head.next; node != &self->banks.tail;
         node = node->next) {
        SoundBank* bank = node->value;
        if (ContainsGroup(bank->info, id)) {
            return bank;
        }
    }
    return NULL;
}

SoundGroup* FindLoadedSoundGroup(SoundArchives* self, u16 id) {
    ListNode<SoundGroup>* end = &self->groups.tail;
    for (ListNode<SoundGroup>* node = self->groups.head.next; node != end; node = node->next) {
        SoundGroup* group = node->value;
        if (id == group->info->id) {
            return group;
        }
    }
    return NULL;
}
}

SoundBank::~SoundBank() {
    archive.Close();
}

SoundGroup::~SoundGroup() {
    archive = NULL;
}

extern "C" s32 FindSongIndexInGroup(const GroupInfo* self, u16 id) {
    const u16* ids = self->songs;
    if (ids != NULL) {
        s32 index = 0;
        for (const u16* entry = ids; *entry != 0xFFFF; ++index, ++entry) {
            if (*entry == id) {
                return index;
            }
        }
    }
    return -1;
}

extern "C" GroupInfo* FindSoundGroupInfo(BankInfo* self, u16 id) {
    GroupInfo* entry = self->groups;
    while (entry->id != 0xFFFF) {
        if (entry->id == id) {
            return entry;
        }
        ++entry;
    }
    return NULL;
}
