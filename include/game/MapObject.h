#ifndef GAME_MAP_OBJECT_H
#define GAME_MAP_OBJECT_H

#include "game/Collision.h"
#include "game/List.h"

struct MapObjectBase;
typedef ListNode<MapObjectBase> MapObjectLink;
typedef IntrusiveList<MapObjectBase> MapObjectList;

struct MapObjectBase : MapObjectLink {
    MapObjectBase();
    ~MapObjectBase();
    virtual void Attach() = 0;
    virtual void Detach() = 0;
    virtual s32 Kind() = 0;
    virtual Vec* Position() = 0;
    virtual Vec* Heading() = 0;
    virtual void Matrices(Mtx world, Mtx inv) = 0;
#ifdef AWL_HOST
    // Only linked actor meshes supply a target for directional interaction.
    virtual s32 ContactActorId() const { return -1; }
#endif

    void ConfigureDefault();
    void ConfigureById(s32 id);
    void ConfigureBySlot(u32 slot);
    void ConfigureSmall(s32 type);
    void ConfigureLarge();
    void ConfigureFixed();
    void SetGroup(s32 value);
    void SetRadius(f32 value);
    void Bind(s32 index, s32 group);
    void CopySettings(const MapObjectBase* other);
    CollisionRecord* Collision();
    bool CheckPosition();
    void Move(Vec* result, const Vec* from, const Vec* to);
    u32 Contact() const;
    u32 Mask() const;

    u8 enabled;
    s32 group;
    u32 mask;
    u32 options;
    f32 radius;
    s32 index;
    s32 archive;
    u32 contact;
};

struct MapObject : MapObjectBase {
    MapObject() : transformed(false) {}
    ~MapObject();
    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx world, Mtx inv);

    void Unload() { Detach(); }

    void Place(s32 type) {
        kind = type;
        Mtx matrix;
        PSMTXIdentity(matrix);
        transformed = true;
        PSMTXCopy(matrix, transform);
        PSMTXInverse(matrix, inverse);
        Attach();
    }

    s32 kind;
    Vec position;
    Vec heading;
    Mtx transform;
    Mtx inverse;
    bool transformed;
};

struct MapObjectPose {
    u8 field00[0x4C];
    Vec position;
    Vec heading;
    s32 kind;
};

struct LinkedMapObject : MapObjectBase {
    ~LinkedMapObject();
    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx world, Mtx inv);

    MapObjectPose* pose;
};

extern MapObjectList mapObjects;
extern MapObjectList linkedMapObjects;

#endif
