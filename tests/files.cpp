#include <cassert>
#include <cstddef>
#include <cstring>
#include "disc.h"
#include "game/Clz.h"
#include "game/DisplayCache.h"
#include "game/LoadQueue.h"

#if __SIZEOF_POINTER__ == 4
static_assert(sizeof(File) == 0xC0 && sizeof(FileBuffer) == 8, "File layout");
static_assert(sizeof(LoadRequest) == 0x1C && sizeof(DecodeQueue) == 0x1730, "Request layout");
static_assert(sizeof(LoadQueue) == 0x4B10, "File queue layout");
static_assert(sizeof(DisplayCacheNode) == 24 && sizeof(DisplayCache) == 16, "Display cache layout");
#endif

static void displayFiles() {
    char name[16];
    CopyDisplayName(name, "Farm.gpl");
    assert(!std::strcmp(name, "Farm.gpl") && FindDisplayChar(name, '.') == name + 4);
    assert(!FindDisplayChar(name, '/') && !CompareDisplayNames(name, "fARM.GPL"));
    assert(CompareDisplayNames("a", "AA") == -1 && CompareDisplayNames("B", "a") == 1);

    displayCacheEnabled = true;
    void* first = LoadDisplayFile("feed");
    assert(first && !gFiles->IsBlock(first) && !std::memcmp(first, "disc", 5));
    assert(LoadDisplayFile("FeEd") == first);
    void* other = LoadDisplayFile("hay");
    assert(other != first);
    DisplayCacheList& list = displayCache.nodes;
    assert(list.head->data == first && list.head->refs == 2);
    assert(list.tail->data == other && list.tail->prev == list.head);
    ReleaseDisplayFile(first);
    assert(list.head->refs == 1 && !std::memcmp(first, "disc", 5));

    SetDisplayCacheMode(2);
    void* uncached = LoadDisplayFile("feed");
    assert(uncached != first && list.head->refs == 1);
    ReleaseDisplayFile(uncached);
    SetDisplayCacheMode(0);
    ReleaseDisplayFile(first);
    assert(list.head == list.tail && !list.head->prev);
    ReleaseDisplayFile(other);
    assert(!list.head && !list.tail);
    DisableDisplayCache();
    assert(!displayCacheEnabled);
    checkFileSystem();
}

struct Completion : AramCallback {
    int count = 0;
    s32 result = -1;
    void Complete(s32 value) {
        ++count;
        result = value;
    }
};

static void sources() {
    assert(!gFiles->Exists("missing") && !gFiles->Size("missing"));
    assert(gFiles->Locate("feed") == FileManager::Dvd && gFiles->Size("feed") == 32);
    assert(LeaveDvdDirectory("a/./b") && LeaveDvdDirectory(nullptr));
    assert(!LeaveDvdDirectory("/a") && !LeaveDvdDirectory("a/../b"));

    alignas(32) u8 data[32] = {};
    File dvd("feed");
    Completion done;
    dvd.callback = &done;
    assert(dvd.ReadAsync(data) && done.count == 1 && done.result == 32);
    assert(!std::memcmp(data, "disc", 5));
    assert(!gAramCache->Reserve("feed", -1) && !gAramCache->Reserve("feed", 0x600000));
    assert(gAramCache->Reserve("feed", 32));
    AramEntry* entry = gAramCache->Find("feed");
    assert(entry && entry->start == 0xA04000 && gAramCache->cursor == entry->start + 32);
    entry->state = 1;
    assert(gFiles->Locate("feed") == FileManager::Dvd);
    entry->state = 0;
    assert(gFiles->Locate("feed") == FileManager::Aram);
    assert(gAramCache->SetAlias("feed", "other") && gAramCache->IsAlias("feed", "other"));
    assert(gAramCache->Find("other") == entry && !gAramCache->SetAlias("missing", "feed"));
    std::memcpy(data, "aram", 5);
    File aram("other");
    aram.callback = &done;
    assert(aram.WriteAsync(data) && done.count == 2 && done.result == 0);
    data[0] = 0;
    assert(aram.ReadAsync(data) && done.count == 3 && !aram.aram.Busy());
    assert(!std::memcmp(data, "aram", 5));
    void* copy = gFiles->Load("feed");
    assert(!std::memcmp(copy, data, 32));
    gFiles->Release(copy);
    gFiles->Release(nullptr);

    struct Archive {
        ARCHeader header;
        ARCEntry entries[3];
        char names[16];
        char payload[13];
    } archive = {
        {0x55AA382D, offsetof(Archive, entries), offsetof(Archive, payload) - offsetof(Archive, entries),
         offsetof(Archive, payload), {}},
        {{0x01000000, 0, 3}, {1, offsetof(Archive, payload), 5}, {6, offsetof(Archive, payload) + 6, 6}},
        "\0feed\0fruit\0", "first\0second"
    };
    addFile("items.arc", &archive, sizeof(archive));
    ResourceArchive mounted;
    assert(!mounted.Load("missing") && !mounted.Handle() && !mounted.At(0));
    assert(mounted.Load("items.arc") && mounted.owned);
    assert(gArchives->Mount(&mounted) && !gArchives->Mount(&mounted));
    assert(gFiles->Locate("feed") == FileManager::Archive && gFiles->Size("feed") == 5);
    assert(gFiles->Exists("feed", FileManager::Dvd));
    void* borrowed = gFiles->Load("feed");
    assert(borrowed == mounted.At(1) && borrowed == mounted.Address(1));
    assert(mounted.Size(2) == 6 && !std::memcmp(borrowed, "first", 5));
    assert(gArchives->Contains(borrowed) && !gArchives->Contains(static_cast<u8*>(borrowed) + 12));
    gFiles->Release(borrowed);
    File arc("fruit");
    assert(!arc.ReadAsync(data) && arc.Read(data) == 6 && !std::memcmp(data, "second", 6));
    ResourceDirectory others[16];
    for (int i = 0; i < 15; ++i) {
        assert(gArchives->Mount(&others[i]) && gArchives->Find(&others[i]) == i + 1);
    }
    assert(!gArchives->Mount(&others[15]));
    for (int i = 0; i < 15; ++i) {
        assert(gArchives->Unmount(&others[i]) == i + 1);
    }
    gArchives->Unmount(&mounted);
    mounted.Close();
    assert(!mounted.owned && !mounted.Handle() && gArchives->Find(&mounted) == -1);
    assert(gFiles->Locate("feed") == FileManager::Aram);
}

static void queue() {
    LoadQueue* queue = gLoadQueue;
    queue->Reset();
    FileBuffer read;
    assert(!queue->Read("missing", &read, FileManager::Dvd) && !queue->count);
    assert(queue->Read("feed", &read, FileManager::Dvd));
    assert(queue->ReadCompressed("sample.clz", &queue->temporary[0]));
    FileBuffer* packed = &queue->temporary[0];
    LoadRequest& wait = queue->Next();
    wait.op = LoadRequest::WaitForDecode;
    wait.file = packed;
    assert(queue->count == 5 && queue->decoder->count == 1);
    queue->Start();
    assert(queue->Busy() && read.ready && !std::memcmp(read.buffer, "disc", 5));
    assert(!packed->ready && !packed->decoded && queue->index == 2);
    runQueue();
    assert(packed->ready && !packed->decoded && queue->decoder->callback && queue->index == 4);
    runDecoder();
    runQueue();
    assert(!queue->Busy() && packed->decoded && !queue->decoder->callback);
    assert(!std::memcmp(packed->buffer, "abcabcabc", 9) && gFiles->IsBlock(packed->buffer));
    packed->Release();

    queue->Reset();
    FileBuffer archive;
    ResourceDirectory mounted;
    assert(queue->Read("items.arc", &archive, FileManager::Dvd));
    assert(queue->Mount(&mounted, &archive));
    queue->Start();
    runQueue();
    assert(!queue->Busy() && gArchives->Find(&mounted) == 0);
    assert(gFiles->Load("fruit") == mounted.At(2));
    gArchives->Unmount(&mounted);

    queue->Reset();
    assert(gAramCache->Reserve("cache", 32));
    assert(queue->Cache("cache", "hay") && !queue->Cache("cache", "hay"));
    assert(queue->count == 3 && queue->temporaryCount == 1);
    queue->Start();
    runQueue();
    assert(!queue->Busy() && !queue->temporary[0].buffer && queue->active == 0);
    queue->Reset();
    FileBuffer cached;
    assert(queue->CacheAndRead("cache", "hay", &cached) && queue->count == 2);
    queue->Start();
    runQueue();
    assert(cached.ready && !std::memcmp(cached.buffer, "hay", 4));
    cached.Release();
    queue->Reset();
    assert(queue->CacheAndRead("cache", "grain", &cached) && queue->count == 3);
    queue->Start();
    runQueue();
    assert(!std::memcmp(cached.buffer, "grain", 6) && gAramCache->IsAlias("cache", "grain"));

    while (gAramCache->count < 128) {
        assert(gAramCache->Reserve("filler", 32));
    }
    assert(!gAramCache->Reserve("full", 32));
}

int main() {
    addFile("feed", "disc", 5);
    addFile("other", "other", 6);
    addFile("hay", "hay", 4);
    addFile("grain", "grain", 6);
    struct Sample {
        ClzHeader header;
        u32 size;
        u8 bytes[6];
    } sample = {{{'C', 'L', 'Z'}, 0, 9, 0}, 9, {8, 'a', 'b', 'c', 0xFD, 0xF3}};
    addFile("sample.clz", &sample, sizeof(sample));
    displayFiles();
    sources();
    queue();
    checkFileSystem();
}
