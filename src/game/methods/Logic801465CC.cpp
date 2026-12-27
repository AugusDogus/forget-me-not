#include "game/Dvd.h"
#include "game/Memory.h"
#ifdef AWL_HOST
#include "game/RecordPlayer.h"
#include "game/Task.h"
#endif

struct SoundArchives;

struct SoundSystem {
#ifdef AWL_HOST
    u8 data[sizeof(Task) + sizeof(void*)];
#else
    u8 data[0x50];
#endif
    SoundArchives* archives;
};

struct Record {
    u16 archive;
    u16 song;
    s32 id;
};

#ifdef AWL_HOST
typedef RecordPlayerSelection RecordSelection;
#else
struct RecordSelection {
    s32 first;
    s32 second;
};

struct RecordPlayer {
    RecordSelection* selection;
    u16 archive;
    u8* buffer;
};
#endif

extern "C" {
extern SoundSystem* gSoundManager;
extern RecordPlayer* gRecordPlayer;
extern const Record recordPlayerCatalog[12];
int FormatSoundArchivePath(SoundArchives*, u16, char*);
u16 GetTopSoundGroupId(SoundArchives*);
u16 PopSoundArchiveGroup(SoundArchives*);
s32 PushSoundArchiveGroup(SoundArchives*, u16, void*);
bool LoadSelectedRecordArchive(RecordPlayer*);
void ReleaseRecordArchive(RecordPlayer*);

RecordPlayer* ConstructRecordPlayer(RecordPlayer* self, RecordSelection* selection) {
    gRecordPlayer = self;
    self->selection = selection;
    self->archive = 0xFFFF;
    SoundSystem* sound = gSoundManager;
    DvdFile file(NULL, 2);
    char path[128];
    s32 largest = 0;
    for (u32 i = 0; i < 12; ++i) {
        FormatSoundArchivePath(sound->archives, recordPlayerCatalog[i].archive, path);
        file.Open(path);
        s32 size = file.Size();
        if (largest < size) {
            largest = size;
        }
    }
    self->buffer = new ("RecordPlayer.cpp", 119) u8[largest];
    LoadSelectedRecordArchive(self);
    return self;
}

static inline u16 ArchiveIndex(s32 index) {
    if (index == -1) {
        return 0xFFFF;
    }
    return recordPlayerCatalog[index].archive;
}

static inline u16 CurrentArchive(SoundSystem* sound) {
    return GetTopSoundGroupId(sound->archives);
}

bool LoadSelectedRecordArchive(RecordPlayer* self) {
#ifdef AWL_HOST
    s32 index = self->selection->recordIndex;
#else
    s32 index = self->selection->second;
#endif
    u16 archive = ArchiveIndex(index);
    if (archive == 0xFFFF) {
        return true;
    }
    SoundSystem* sound = gSoundManager;
    if (archive == CurrentArchive(sound)) {
        return true;
    }
    ReleaseRecordArchive(self);
    char path[128];
    FormatSoundArchivePath(sound->archives, archive, path);
    s32 result;
    {
        DvdFile file(path, 2);
#ifdef AWL_HOST
        result = file.ReadArchive(self->buffer, path);
        if (result < 0) return false;
#else
        result = file.Read(self->buffer, file.Size(), 0);
#endif
    }
    self->archive = archive;
    PushSoundArchiveGroup(sound->archives, self->archive, self->buffer);
    return result >= 0;
}

void ReleaseRecordArchive(RecordPlayer* self) {
    if (self->archive != 0xFFFF) {
        SoundSystem* sound = gSoundManager;
        if (self->archive == CurrentArchive(sound)) {
            PopSoundArchiveGroup(sound->archives);
        }
        self->archive = 0xFFFF;
    }
}
}
