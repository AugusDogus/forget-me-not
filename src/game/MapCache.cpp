#include "game/Aram.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Gpl.h"
#include "game/List.inl"
#include "game/LoadQueue.h"
#include "game/MapListener.h"
#include "game/ResourceArchive.h"

template <> void IntrusiveList<MapListener>::Append(Link* node);

extern "C" int sprintf(char*, const char*, ...);
#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif

u8 mapTextureIndices[40] = {
    0,  1,  2,  2,  2,  2,  2,  2,  3,  4,
    5,  6,  7,  7,  7,  7,  7,  7,  8,  9,
    10, 11, 12, 12, 12, 12, 12, 12, 13, 14,
    15, 16, 17, 17, 17, 17, 17, 17, 18, 19,
};

static const char* mapChapterPaths[6] = {
    "mapc1.arc", "mapc2.arc", "mapc3.arc", "mapc4.arc", "mapc5.arc", "mapc5.arc",
};
static const char* mapSeasonPaths[4] = {"maps1.arc", "maps2.arc", "maps3.arc", "maps4.arc"};
const char* roomPaths[2] = {"mapr1.arc", "mapr2.arc"};
static char groundPattern[] = "image.jimen-L_s%d.tpl";
static char objectPattern[] = "image.mapobj_s%db%d.tpl";
static char groundName[] = "@ground.tpl";
static char objectName[] = "@mapobj.tpl";
static char chapterName[] = "@mapchapter.arc";
static char seasonName[] = "@mapseason.arc";
static char resourceName[] = "@mapres.arc";

char groundTexture[32];
char objectTexture[32];
static FileBuffer lbl_80349090;
FileBuffer chapterFile;
FileBuffer seasonFile;
FileBuffer roomFile;
static FileBuffer lbl_803490B0;
static ResourceArchive mapArchive;
ResourceArchive chapterArchive;
static ResourceArchive seasonArchive;
ResourceArchive roomArchive;
static ResourceArchive textureArchive;
IntrusiveList<MapListener> mapListeners;
TexturePalette* groundPalette;
TexturePalette* objectPalette;

extern "C" {
void CacheMapTextures(u32 chapter, u32 season, u32 day);

static inline const char* RoomPath(bool room) {
    return roomPaths[room ? 1 : 0];
}

void InitializeMapResourceCache() {
    FileManager* files = gFiles;
    AramCache* cache = gAramCache;
    u32 i;
    u32 maximum = 0;
    for (i = 0; i < 20; ++i) {
        sprintf(groundTexture, groundPattern, i + 1);
        u32 size = files->Size(groundTexture);
        if (size > maximum) {
            maximum = size;
        }
    }
    cache->Reserve(groundName, maximum);

    maximum = 0;
    for (u32 chapter = 0; chapter < 6; ++chapter) {
        for (u32 texture = 0; texture < 20; ++texture) {
            sprintf(objectTexture, objectPattern, texture + 1, chapter + 1);
            u32 size = files->Size(objectTexture);
            if (size > maximum) {
                maximum = size;
            }
        }
    }
    cache->Reserve(objectName, maximum);

    maximum = 0;
    for (i = 0; i < 6; ++i) {
        u32 size = files->Size(mapChapterPaths[i]);
        if (size > maximum) {
            maximum = size;
        }
    }
    cache->Reserve(chapterName, maximum);

    maximum = 0;
    for (u32 season = 0; season < 4; ++season) {
        u32 size = files->Size(mapSeasonPaths[season]);
        if (size > maximum) {
            maximum = size;
        }
    }
    cache->Reserve(seasonName, maximum);

    maximum = 0;
    for (u32 room = 0; room < 2; ++room) {
        u32 size = files->Size(RoomPath(room));
        if (size > maximum) {
            maximum = size;
        }
    }
    cache->Reserve(resourceName, maximum);

    LoadQueue* queue = LoadQueue::Instance();
    CacheMapTextures(0, 0, 0);
    queue->Cache(chapterName, mapChapterPaths[0]);
    queue->Cache(seasonName, mapSeasonPaths[0]);
    queue->Cache(resourceName, roomPaths[0]);
}

static inline void OpenArchive(ResourceArchive& archive, FileBuffer& file) {
    archive.ResourceArchive::Open(file.buffer);
    gArchives->Mount(&archive);
}

static inline void CloseArchive(ResourceArchive& archive, FileBuffer& file) {
    if (file.buffer) {
        gArchives->Unmount(&archive);
        archive.Close();
        file.Release();
    }
}

void LoadWorldMapResources(u32 chapter, u32 season, u32 day, u8 room) {
    mapListeners.ClearLinks();
    LoadQueue* queue = LoadQueue::Instance();
    queue->Reset();
    CacheMapTextures(chapter, season, day);
    queue->CacheAndRead(chapterName, mapChapterPaths[chapter], &chapterFile);
    queue->CacheAndRead(seasonName, mapSeasonPaths[season], &seasonFile);
    queue->CacheAndRead(resourceName, RoomPath(room), &roomFile);
    queue->Wait();
    OpenArchive(chapterArchive, chapterFile);
    OpenArchive(seasonArchive, seasonFile);
    OpenArchive(roomArchive, roomFile);
    LoadTexturePalette(&groundPalette, groundName);
    LoadTexturePalette(&objectPalette, objectName);
}

void ReleaseWorldMapResources() {
    CloseArchive(chapterArchive, chapterFile);
    CloseArchive(seasonArchive, seasonFile);
    CloseArchive(roomArchive, roomFile);
    CloseTexturePalette(&groundPalette);
    CloseTexturePalette(&objectPalette);
}

TexturePalette* GetMapGroundPalette() { return groundPalette; }

TexturePalette* GetMapObjectPalette() { return objectPalette; }

void CacheMapTextures(u32 chapter, u32 season, u32 day) {
    const u8* index = mapTextureIndices + day + season * 10;
    LoadQueue* queue = LoadQueue::Instance();
    sprintf(groundTexture, groundPattern, *index + 1);
    queue->Cache(groundName, groundTexture);
    sprintf(objectTexture, objectPattern, *index + 1, chapter + 1);
    queue->Cache(objectName, objectTexture);
}

static inline u8 RoomVariant() {
#ifdef AWL_HOST
    return gSaveGame->facility0;
#else
    return Field<bool>(gSaveGame, 0x299A4);
#endif
}

void LoadRoomMapArchives() {
    u32 chapter = gClock->Chapter();
    u8 room = RoomVariant();
    LoadQueue* queue = LoadQueue::Instance();
    queue->Reset();
    queue->CacheAndRead(chapterName, mapChapterPaths[chapter], &chapterFile);
    queue->CacheAndRead(resourceName, RoomPath(room), &roomFile);
    queue->Wait();
    OpenArchive(chapterArchive, chapterFile);
    OpenArchive(roomArchive, roomFile);
}

void ReleaseRoomMapArchives() {
    CloseArchive(chapterArchive, chapterFile);
    CloseArchive(roomArchive, roomFile);
}

void BeginMapTextureUpdate() {
    ListNode<MapListener>* it = mapListeners.head.next;
    for (; it != &mapListeners.tail; it = it->next) {
        it->value->Close();
    }

    u32 day = gClock->Day();
    u32 season = gClock->Season();
    u32 chapter = gClock->Chapter();
    CacheMapTextures(chapter, season, day);
}

bool FinishMapTextureUpdate() {
    ListNode<MapListener>* end = &mapListeners.tail;
    for (ListNode<MapListener>* it = mapListeners.head.next; it != end; it = it->next) {
        it->value->Open();
    }
    return true;
}
} // extern "C"

MapListener::MapListener() : ListNode<MapListener>(this) {
    mapListeners.Append(this);
}

MapListener::~MapListener() {
    Detach();
}

void MapListener::Close() {}

void MapListener::Open() {}

template <> void IntrusiveList<MapListener>::Append(Link* node) {
    node->InsertAfter(tail.prev);
}

template struct ListNode<MapListener>;
template struct IntrusiveList<MapListener>;
