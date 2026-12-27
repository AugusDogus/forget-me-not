#ifndef GAME_MAP_WORLD_H
#define GAME_MAP_WORLD_H

#include "game/MapObject.h"
#include "game/Singleton.h"

struct SoundRegion;

struct AreaResult {
    enum Zone { Inside, Near, Outside };
    Zone zone;
    f32 weight;
};

struct MapWorld;
extern MapWorld* gMapWorld;

struct MapWorld : Singleton<MapWorld, &gMapWorld> {
    MapWorld();
    void Reset();
    void Release();
    void Load(void* data, s32 kind);
    void LoadAll();
    void SetGround(s32 kind);
    void LoadField();
    bool Ready(s32 kind);
    f32 GroundHeight(Vec* point);
    f32 RoomHeight(s32 room, Vec* point);
    bool OnGround(const Vec* point);
    f32 CameraHeight(Vec* point);
    s32 GroundForRoom(s32 room);

    bool InNorthArea(s32 room, const Vec* point);
    bool InFarm(s32 room, const Vec* point);
    s32 FarmSide(s32 room, const Vec* point);
    bool InObjectArea(s32 room, const Vec* point);
    bool InFieldObstacles(s32 room, const Vec* point);
    bool InWestArea(s32 room, const Vec* point);
    bool InArea(s32 room, const Vec* point, u32 mask);
    bool OutsideAreas(s32 room, const Vec* point);
    s32 CameraRegion(s32 room, const Vec* point);
    bool MoveInField(Vec* result, const Vec* from, const Vec* to, u32 flags, u32 options, f32 radius);
    u32 GroundFlags(const Vec* point);
    bool CanFish(const Vec* point);
    s32 FishingArea(Vec* point);
    f32 WaterHeight(Vec* point);
    void ClampFishingPoint(Vec* result, const Vec* point);
    Vec ListenerPosition(u32 room);
    void Measure(AreaResult* result, const SoundRegion* area, s32 mode, CollisionRecord* geometry,
                 Vec* point, f32 margin);
    void SoundLevel(Vec* point, u32 sound, AreaResult* result);

    bool SetTriggerPath(s32 room, const Vec* from, const Vec* to);
    bool Triggered(u32 index);
    void ClearObjects();
    void ClearLinked();
    void ClearExtra();
    void AppendExtra(MapObjectLink* link);
    CollisionRecord* Collision(u32 index, s32 group);
    void Attach(MapObject* object);
    void Detach(MapObject* object);
    void Attach(LinkedMapObject* object);
    void Detach(LinkedMapObject* object);

    enum Contact { GroundContact = 1, ObjectContact = 2, LinkedContact = 4, ExtraContact = 8 };
    u32 Resolve(Vec* result, s32 room, const Vec* from, const Vec* to, MapObjectBase* object,
                u32 mode, f32 radius, u32 mask);
};

#endif
