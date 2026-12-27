#include "game/Directions.h"
#include "game/Field.h"
#include "game/Scene.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"

extern "C" double atan2(double, double);
extern SceneController* gSceneController;

static inline int CurrentMap(const SceneController* scene) {
    return scene->currentMode;
}

struct ContactSide {
    u32 bit;
    s32 degrees;
};

// Four masks drive six side results. The last two slots are zero in retail.
static const ContactSide contactSides[6] = {
    {1, 0}, {2, 180}, {4, 90}, {8, -90},
};

extern "C" u8 FindLinkedMapObjectContact(MapWorld*, s32* target, Vec* outPosition, Vec* outHeading, s32* side,
                          const Vec* from, const Vec* to) {
    Mtx world, inverse, rotation;
    Vec direction;
    PSVECSubtract(to, from, &direction);
    direction.y = 0.0f;
    if (PSVECMag(&direction) == 0.0f) {
        return 0;
    }
    PSVECNormalize(&direction, &direction);

    MapObjectLink* end = &linkedMapObjects.tail;
    MapObjectLink* it = linkedMapObjects.head.next;
    for (; it != end; it = it->next) {
        MapObjectBase* object = it->value;
        if (!object->enabled) {
            continue;
        }
        s32 room = object->Kind();
        Vec position = *object->Position();
        Vec heading = *object->Heading();
        if (CurrentMap(gSceneController) != room || !(object->options & 2)) {
            continue;
        }
#ifdef AWL_HOST
        s32 actor = object->ContactActorId();
        if (actor < 0) {
            continue;
        }
#endif

        Vec result, facing;
        u32 contact;
        object->Matrices(world, inverse);
        CollisionRecord* record = object->Collision();
        if (!record->MoveTransformed(&result, from, to, CollisionRecord::AllSurfaces, 0, world,
                                     inverse, &contact, 0.3f)) {
            continue;
        }
        for (s32 i = 0; i < 4; ++i) {
            if (contact & contactSides[i].bit) {
                f32 angle = atan2(heading.x, heading.z);
                f32 offset = 0.017453292f * contactSides[i].degrees;
                PSMTXRotRad(rotation, 'y', offset + angle);
                PSMTXMultVec(rotation, &unitZ, &facing);
                if (-PSVECDotProduct(&facing, &direction) >= 0.8660254f) {
                    switch (i) {
                    case 0:
                        *side = 0;
                        break;
                    case 1:
                        *side = 1;
                        break;
                    case 2: {
                        s32 value = 3;
                        if (contact & contactSides[0].bit) {
                            value = 2;
                        }
                        *side = value;
                        break;
                    }
                    case 3: {
                        s32 value = 5;
                        if (contact & contactSides[0].bit) {
                            value = 4;
                        }
                        *side = value;
                        break;
                    }
                    }
#ifdef AWL_HOST
                    *target = actor;
#else
                    MapObjectPose* pose = static_cast<LinkedMapObject*>(object)->pose;
                    *target = Field<s32>(Field<void*>(pose, 0x14), 4);
#endif
                    CopyVector(outPosition, &position);
                    CopyVector(outHeading, &heading);
                    return 1;
                }
            }
        }
    }
    return 0;
}
