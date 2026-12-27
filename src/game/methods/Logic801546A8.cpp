#include "game/Field.h"
#include "game/LoadQueue.h"
#include "game/Memory.h"
#include "game/TaskCallbacks.inl"

struct FileUpdate {
    virtual void Begin();
    virtual void Complete();
    virtual void Finish();
};

struct CommonFileUpdate : FileUpdate {
    void Begin();
    void Complete();
    void Finish();
    ~CommonFileUpdate();

    FileBuffer common;
    ResourceArchive commonArchive;
    FileBuffer preload;
    ResourceArchive preloadArchive;
    FileBuffer livestock;
    ResourceArchive livestockArchive;
};

struct ExtraFileUpdate : FileUpdate {
    void Begin();
    void Finish();
};

CommonFileUpdate commonUpdate;
ExtraFileUpdate extraUpdate;

struct WindowState {
    WindowState();
    u8 fields[0x1C];
};

struct UiState {
    UiState();
    u8 fields[0x394];
};

struct PreloadAssets;

extern "C" {
extern PreloadAssets* gPreloadManager;
extern void* gSoundManager;
extern void* gMessageBank;
bool QueueCompressedFileRead(LoadQueue*, const char*, FileBuffer*, FileManager::Source);
void CacheCharacterResources();
void InitializeMapResourceCache();
void PreloadFontAndMapTextures(PreloadAssets*);
void ReserveWildAnimalMotionCache();
void LoadCommonMenuGraphics();
void InitializeMenuLight();
void LoadOperationGuideGraphics();
void LoadShortcutGraphics();
void LoadItemModelResources();
void LoadStreamHeaderArchive(void*);
void PushSoundArchiveGroup(void*, s32, s32);
void LoadMessageArchive(void*);
}

CommonFileUpdate::~CommonFileUpdate() {}

void CommonFileUpdate::Begin() {
    LoadQueue* queue = gLoadQueue;
    common.useBlock = 1;
    preload.useBlock = 1;
    livestock.useBlock = 1;
    QueueCompressedFileRead(queue, "commonall.arc.clz", &common, FileManager::Automatic);
    QueueCompressedFileRead(queue, "preload.arc.clz", &preload, FileManager::Automatic);
    queue->Read("livestock-texture.arc", &livestock, FileManager::Automatic);
    queue->Mount(&livestockArchive, &livestock);
    CacheCharacterResources();
    InitializeMapResourceCache();
}

static inline void MountArchive(FileBuffer& file, ResourceArchive& archive) {
    if (file.buffer) {
        archive.Open(file.buffer);
        gArchives->Mount(&archive);
    }
}

static inline void ReleaseArchive(FileBuffer& file, ResourceArchive& archive) {
    if (file.buffer) {
        gArchives->Unmount(&archive);
        archive.Close();
        file.Release();
    }
}

void CommonFileUpdate::Finish() {
    MountArchive(common, commonArchive);
    MountArchive(preload, preloadArchive);
    MountArchive(livestock, livestockArchive);
    PreloadFontAndMapTextures(gPreloadManager);
    ReserveWildAnimalMotionCache();
    ReleaseArchive(preload, preloadArchive);
    ReleaseArchive(livestock, livestockArchive);
    new ("FileUpdater.cpp", 133) WindowState;
    LoadCommonMenuGraphics();
    InitializeMenuLight();
    LoadOperationGuideGraphics();
    LoadShortcutGraphics();
    LoadItemModelResources();
    LoadCommonMenuGraphics();
    void* sound = gSoundManager;
    LoadStreamHeaderArchive(sound);
    PushSoundArchiveGroup(Field<void*>(sound, 0x50), 21, 0);
    PushSoundArchiveGroup(Field<void*>(sound, 0x50), 35, 0);
    new ("FileUpdater.cpp", 161) UiState;
    LoadMessageArchive(gMessageBank);
}

struct FileUpdater;
extern "C" FileUpdater* gFileUpdater;

struct FileUpdater : Task, Singleton<FileUpdater, &gFileUpdater> {
    FileUpdater();
    ~FileUpdater();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    void Start();
    void Finish();

    enum { Idle = 3 };

    bool done;
    s32 current;
    bool updated[2];
};

extern "C" {
static FileUpdate* fileUpdates[2] = {&commonUpdate, &extraUpdate};
bool IsFileUpdateDone(const FileUpdater*);
}

FileUpdater::FileUpdater() : Singleton<FileUpdater, &gFileUpdater>(this) {
    current = Idle;
    done = true;
    for (s32 i = 0; i < 2; ++i) {
        updated[i] = false;
    }
}

FileUpdater::~FileUpdater() {}

void FileUpdater::Start() {
    if (current == Idle) {
        done = true;
    } else {
        LoadQueue* const queue = gLoadQueue;
        queue->Reset();
        fileUpdates[current]->Begin();
        queue->Start();
        done = false;
        gTasks->Register(this, 0x3001);
    }
}

s32 FileUpdater::BeginUpdate(u32) {
    gTasks->DrawQueue::Register(this, 0xF000);
    if (IsFileUpdateDone(this)) {
        return 0;
    }
    if (gLoadQueue->Busy()) {
        return 0;
    }
    done = true;
    fileUpdates[current]->Complete();
    return 0;
}

void FileUpdater::Finish() {
    static_cast<ScheduledTask&>(*this).Unlink();
    static_cast<DrawTask&>(*this).Unlink();
    fileUpdates[current]->Finish();
    updated[current] = true;
    current = Idle;
}

#ifdef __MWERKS__
// The static initializer loads each update table independently.
#pragma pool_data off
#endif

void FileUpdate::Begin() {}

extern "C" void BeginMapTextureUpdate();

void ExtraFileUpdate::Begin() {
    BeginMapTextureUpdate();
}
