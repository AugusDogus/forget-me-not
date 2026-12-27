#ifndef GAME_MAP_RESOURCES_H
#define GAME_MAP_RESOURCES_H

#include "game/CollisionLayer.h"
#include "game/FileBuffer.h"
#include "game/ObjectTree.h"
#include "game/Memory.h"
#include "game/ResourceArchive.h"

struct MapResource {
    virtual void Reset() = 0;
    virtual void Load(void* data) = 0;
    virtual void Release() = 0;
    virtual bool Ready() const = 0;

    FileBuffer file;
};

struct MapCollisionSlot : MapResource {
    void Reset();
    void Load(void* data);
    void Release();
    bool Ready() const;

    CollisionLayer layer;
};

struct MapTrigger {
    s32 kind;
    u32 count;
    Vec points[1];
};

struct MapEntry {
    bool Crosses(u32 index, Vec* from, Vec* to, s32 direction) const;
    bool Contains(u32 index, Vec* point) const;
    s32 Kind(u32 index) const;

    u32 count;
    MapTrigger* records[1];
};

struct MapEntryList {
    static MapEntryList* Relocate(void* data);
    MapEntry* At(u32 index) const;
    u32 Count() const;

    u32 marker;
    u32 count;
    MapEntry* entries[1];
};

struct MapEntryArchive : MapResource {
    void Reset();
    void Load(void* data);
    void Release();
    bool Ready() const;

    bool ready;
    MapEntryList* entries;
};

struct MapListeners : MapResource {
    void Reset();
    void Load(void* data);
    void Release();
    bool Ready() const;

    ObjectTree* tree;
    bool ready;
};

struct CollisionArchive {
    CollisionArchive() : records(0) {}
    CollisionRecord* Get(u32 index) const {
        if (!records) {
            return CollisionRecord::Fallback();
        }
        if (index >= count) {
            return CollisionRecord::Fallback();
        }
        return &records[index];
    }
    void LoadRecords(void* data);
    void FreeRecords();

    ResourceArchive archive;
    u32 count;
    CollisionRecord* records;
};

struct RoomCollisionArchive : MapResource {
    CollisionArchive collisions;
    void Reset();
    void Load(void* data);
    void Release();
    bool Ready() const;
};

struct FieldCollisionArchive : MapResource {
    CollisionArchive collisions;
    void Reset();
    void Load(void* data);
    void Release();
    bool Ready() const;
};

struct SoundRow {
    u32 id;
    s32 flag;
};

extern const SoundRow soundRows[21];

struct SoundRegion {
    Vec center;
    f32 radius;
};

struct MapSoundTable {
    u32 count;
    const SoundRow* rows;
    SoundRegion* regions;
    SoundRegion& Region(u32 i) const { return regions[i]; }
    u32 idCount;
    s32* firstRow;

    MapSoundTable(const SoundRow* entries, u32 length) {
        u32 i, id;
        rows = entries;
        count = length;
        idCount = 0;
        for (i = 0; i < count; ++i) {
            if (rows[i].id > idCount) {
                idCount = rows[i].id;
            }
        }
        ++idCount;
        firstRow = new ("MapObject.h", 230) s32[idCount];
        for (id = 0; id < idCount; ++id) {
            i = 0;
            for (; i < count; ++i) {
                if (id == rows[i].id) {
                    break;
                }
            }
            if (i >= count) {
                firstRow[id] = -1;
            } else {
                firstRow[id] = i;
            }
        }
        regions = new ("MapObject.h", 249) SoundRegion[count];
    }

    virtual ~MapSoundTable() {
        delete[] firstRow;
        delete[] regions;
    }
};

struct MapSoundArchive : MapResource {
    CollisionArchive collisions;
    void Reset();
    void Load(void* data);
    void Release();
    bool Ready() const;

    MapSoundTable* table;
};

struct MapResources {
    static s32 RoomVariant(s32 room);
    static MapResource* Resource(s32 kind);
    void Reset();
    void Load(void* data, s32 kind);
    void Open(const char* path, s32 kind);
    void LoadAll();
    void Release();
    bool Ready(s32 kind);
    CollisionRecord* Collision(u32 index, s32 group);
    CollisionLayer* Data(s32 kind);
    bool Loaded(s32 kind);
    MapSoundTable* Sounds();
    MapEntry* RoomEntry(s32 room);
    Vec ListenerPosition(u32 room);
    CollisionRecord* RoomCollision(s32 room);
    void SetupObjects();
    void ReleaseObjects();
};

extern MapResources* gMapResources;
extern RoomCollisionArchive roomCollisionArchive;
extern MapEntryArchive roomEntryArchive;

#endif
