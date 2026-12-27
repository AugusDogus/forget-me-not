#include "game/MapResources.h"
#include "game/Directions.h"

void MapListeners::Reset() {
    ready = false;
}

void MapListeners::Load(void* data) {
    if (!ready) {
        ready = true;
        tree = new ("MapCollisionData.cpp", 1209) ObjectTree(data);
    }
}

void MapCollisionSlot::Reset() {
    layer.data = 0;
}

void MapCollisionSlot::Load(void* buffer) {
    layer.data = static_cast<CollisionFile*>(buffer);
    layer.data->Relocate();
}

void MapCollisionSlot::Release() {
    layer.data = 0;
}

bool MapCollisionSlot::Ready() const {
    return layer.data != 0;
}

void MapEntryArchive::Reset() {
    ready = false;
}

void MapEntryArchive::Load(void* data) {
    if (!Ready()) {
        ready = true;
        entries = MapEntryList::Relocate(data);
    }
}

void MapEntryArchive::Release() {
    if (Ready()) {
        ready = false;
    }
}

bool MapEntryArchive::Ready() const {
    return ready;
}

inline void CollisionArchive::LoadRecords(void* data) {
    archive.Open(data);
    count = archive.handle.entryNum - 1;
    records = new ("MapCollisionData.cpp", 495) CollisionRecord[count];
    for (u32 i = 0; i < count; ++i) {
        CollisionFile* entry = static_cast<CollisionFile*>(archive.At(i + 1));
        entry->Relocate();
        entry->Select(&origin, &records[i]);
        records[i].SetSphere();
    }
}

inline void CollisionArchive::FreeRecords() {
    delete[] records;
    records = 0;
    archive.Close();
}

void RoomCollisionArchive::Reset() {}

void RoomCollisionArchive::Load(void* data) {
    if (!Ready()) {
        collisions.LoadRecords(data);
    }
}

void RoomCollisionArchive::Release() {
    if (Ready()) {
        collisions.FreeRecords();
    }
}

bool RoomCollisionArchive::Ready() const {
    return collisions.records != 0;
}

void FieldCollisionArchive::Reset() {}

void FieldCollisionArchive::Load(void* data) {
    if (!Ready()) {
        collisions.LoadRecords(data);
    }
}

void FieldCollisionArchive::Release() {
    if (Ready()) {
        collisions.FreeRecords();
    }
}

bool FieldCollisionArchive::Ready() const {
    return collisions.records != 0;
}

void MapSoundArchive::Reset() {
    table = 0;
}

void MapSoundArchive::Load(void* data) {
    if (!table) {
        collisions.LoadRecords(data);
        table = new ("MapCollisionData.cpp", 965) MapSoundTable(soundRows, 21);
        for (u32 i = 0; i < table->count; ++i) {
            CollisionRecord* record = collisions.Get(i);
            s32 flag = table->rows[i].flag;
            SoundRegion& region = table->Region(i);
            switch (flag) {
            case 0: {
                Vec bounds[2];
                record->Bounds(bounds, CollisionRecord::AllSurfaces);
                Vec center;
                center.x = (bounds[0].x + bounds[1].x) / 2.0f;
                center.y = (bounds[0].y + bounds[1].y) / 2.0f;
                center.z = (bounds[0].z + bounds[1].z) / 2.0f;
                region.center = center;
                region.radius = (bounds[1].x - bounds[0].x) / 2.0f;
                break;
            }
            case 1:
            case 2:
                break;
            }
        }
    }
}

void MapSoundArchive::Release() {
    if (table) {
        collisions.FreeRecords();
        delete table;
        table = 0;
    }
}

bool MapSoundArchive::Ready() const {
    return collisions.records != 0;
}
