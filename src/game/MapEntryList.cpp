#include "game/MapResources.h"
#include "game/Geometry.h"

MapEntryList* MapEntryList::Relocate(void* data) {
    MapEntryList* list = static_cast<MapEntryList*>(data);
    if (list->marker == 0xFFFFFFFF) {
        return list;
    }
    const unsigned long base = reinterpret_cast<unsigned long>(data);
    MapEntry* entry;
    u32 i, j;
    list->marker = 0xFFFFFFFF;
    for (i = 0; i < list->count; ++i) {
        list->entries[i] = reinterpret_cast<MapEntry*>(reinterpret_cast<unsigned long>(list->entries[i]) + base);
        entry = list->entries[i];
        for (j = 0; j < entry->count; ++j) {
            entry->records[j] = reinterpret_cast<MapTrigger*>(reinterpret_cast<unsigned long>(entry->records[j]) + base);
        }
    }
    return list;
}

MapEntry* MapEntryList::At(u32 index) const {
    return entries[index];
}

u32 MapEntryList::Count() const {
    return count;
}

bool MapEntry::Crosses(u32 index, Vec* from, Vec* to, s32 direction) const {
    MapTrigger* trigger = records[index];
    u32 i;
    Vec* a = &trigger->points[0];
    for (i = 1; i < trigger->count; ++i) {
        Vec* b = &trigger->points[i];
        Vec hit;
        if (IntersectXZ(&hit, from, to, a, b)) {
            f32 cross = (b->z - a->z) * (to->x - from->x) - (b->x - a->x) * (to->z - from->z);
            switch (direction) {
            case 0: return true;
            case 1:
                if (cross < 0.0f) {
                    return true;
                }
                break;
            case 2:
                if (cross >= 0.0f) {
                    return true;
                }
                break;
            }
        }
        a = b;
    }
    return false;
}

bool MapEntry::Contains(u32 index, Vec* __restrict point) const {
    MapTrigger* trigger = records[index];
    u32 i;
    Vec* a = &trigger->points[0];
    Vec* b;
    s32 crossings = 0;
    Vec hit;
    Vec end;
    end.x = 10000.0f + point->x;
    end.y = point->y;
    end.z = point->z;
    for (i = 1; i < trigger->count; ++i) {
        b = &trigger->points[i];
        if (IntersectXZ(&hit, point, &end, a, b)) {
            ++crossings;
        }
        a = b;
    }
    return crossings % 2 == 1;
}

s32 MapEntry::Kind(u32 index) const {
    return records[index]->kind;
}
