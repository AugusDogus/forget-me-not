#include "game/Directions.h"
#include "game/MapWorld.h"

Vec mapNorth = axisNorth;
Vec mapSouth = axisSouth;
Vec mapWest = axisWest;
Vec mapEast = axisEast;

extern "C" double atan2(double y, double x);

MapObjectBase::MapObjectBase() : MapObjectLink(this) {
    enabled = 0;
    options = 0;
    SetGroup(0);
    contact = 0;
}

MapObjectBase::~MapObjectBase() {}

void MapObjectBase::ConfigureDefault() {
    enabled = 1;
    SetGroup(0);
    SetRadius(0.3f);
}

void MapObjectBase::ConfigureById(s32 id) {
    switch (id) {
    case 47:
        enabled = 1;
        SetGroup(2);
        SetRadius(0.9f);
        return;
    case 48:
        enabled = 1;
        SetGroup(2);
        SetRadius(0.3f);
        return;
    case 44:
        enabled = 1;
        SetGroup(2);
        SetRadius(0.3f);
        return;
    case 46:
        enabled = 1;
        SetGroup(2);
        SetRadius(0.3f);
        return;
    case 45:
        enabled = 1;
        SetGroup(2);
        SetRadius(0.3f);
        return;
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
        enabled = 1;
        SetGroup(2);
        SetRadius(0.3f);
        return;
    case 21:
    case 35:
        enabled = 1;
        SetGroup(1);
        SetRadius(0.6f);
        return;
    case 37:
        enabled = 1;
        SetGroup(1);
        SetRadius(0.3f);
        return;
    default:
        enabled = 1;
        SetGroup(1);
        SetRadius(0.5f);
        return;
    }
}

void MapObjectBase::ConfigureBySlot(u32 slot) {
    enabled = 1;
    SetGroup(2);
    mask |= 0x200;
    switch (slot) {
    case 0:
    case 1:
    case 6:
    case 7:
    case 12:
    case 13:
    case 18:
    case 19:
        SetRadius(0.5f);
        Bind(37, 0);
        return;
    case 2:
    case 3:
    case 8:
    case 9:
    case 14:
    case 15:
    case 20:
    case 21:
        SetRadius(0.5f);
        Bind(37, 0);
        return;
    case 4:
    case 5:
    case 10:
    case 11:
    case 16:
    case 17:
    case 22:
    case 23:
        SetRadius(0.5f);
        Bind(37, 0);
        return;
    case 24:
    case 25:
    case 26:
        SetRadius(0.5f);
        Bind(37, 0);
        /* fallthrough */
    default:
        return;
    }
}

void MapObjectBase::ConfigureSmall(s32 type) {
    enabled = 1;
    SetGroup(2);
    switch (type) {
    case 0:
    case 1:
        SetRadius(0.3f);
        break;
    case 2:
        SetRadius(0.2f);
        break;
    case 3:
        mask &= ~0x40;
        SetRadius(0.3f);
        break;
    case 4:
        mask &= ~0x40;
        SetRadius(0.2f);
        break;
    }
}

void MapObjectBase::ConfigureLarge() {
    enabled = 1;
    SetGroup(3);
    mask |= 0x400;
    SetRadius(0.5f);
    Bind(37, 0);
}

void MapObjectBase::ConfigureFixed() {
    enabled = 1;
    SetGroup(4);
}

void MapObjectBase::SetGroup(s32 value) {
    group = value;
    mask = Mask();
}

void MapObjectBase::SetRadius(f32 value) {
    radius = value;
    options |= 1;
}

void MapObjectBase::Bind(s32 value, s32 type) {
    index = value;
    archive = type;
    options |= 2;
}

void MapObjectBase::CopySettings(const MapObjectBase* other) {
    options = other->options;
    radius = other->radius;
    index = other->index;
    archive = other->archive;
}

CollisionRecord* MapObjectBase::Collision() {
    return gMapWorld->Collision(index, archive);
}

bool MapObjectBase::CheckPosition() {
    Vec position = *Position();
    Vec result;
    contact = MapWorld::Instance()->Resolve(&result, Kind(), &position, &position, this, 2, radius, mask);
    return contact != 0;
}

void MapObjectBase::Move(Vec* result, const Vec* from, const Vec* to) {
    contact = MapWorld::Instance()->Resolve(result, Kind(), from, to, this, 4, radius, mask);
}

u32 MapObjectBase::Contact() const {
    return contact;
}

u32 MapObjectBase::Mask() const {
    u32 result;
    switch (group) {
    case 0: result = 0x27; break;
    case 3: result = 0x12F; break;
    case 1: result = 0x94; break;
    case 2: result = 0x12F; break;
    case 4: result = 0x10F; break;
    default: result = 0; break;
    }
    return result | 0x40;
}

void LinkedMapObject::Attach() {
    gMapWorld->Attach(this);
}

void LinkedMapObject::Detach() {
    gMapWorld->Detach(this);
}

void MapObject::Attach() {
    gMapWorld->Attach(this);
}

void MapObject::Detach() {
    gMapWorld->Detach(this);
}

s32 MapObject::Kind() {
    return kind;
}

Vec* MapObject::Position() {
    return &position;
}

Vec* MapObject::Heading() {
    return &heading;
}

void MapObject::Matrices(Mtx world, Mtx inv) {
    if (transformed) {
        PSMTXCopy(transform, world);
        PSMTXCopy(inverse, inv);
    } else {
        Vec position = *Position();
        Vec heading = *Heading();
        PSMTXRotRad(world, 'y', (f32)atan2(heading.x, heading.z));
        PSMTXTransApply(world, world, position.x, position.y, position.z);
        PSMTXInverse(world, inv);
    }
}

void LinkedMapObject::Matrices(Mtx world, Mtx inv) {
    Vec position = *Position();
    Vec heading = *Heading();
    PSMTXRotRad(world, 'y', (f32)atan2(heading.x, heading.z));
    PSMTXTransApply(world, world, position.x, position.y, position.z);
    PSMTXInverse(world, inv);
}

Vec* LinkedMapObject::Heading() {
    return &pose->heading;
}

Vec* LinkedMapObject::Position() {
    return &pose->position;
}

s32 LinkedMapObject::Kind() {
    return pose->kind;
}
