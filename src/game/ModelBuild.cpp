#include "game/ActorModel.h"
#include "game/Debug.h"
#include "game/VectorMath.h"
#include "dolphin/os.h"
#include "dolphin/gx/GXGeometry.h"
#include "charPipeline/SKNControl.h"
#include "game/TextureBlocks.h"

#ifdef __MWERKS__
extern "C" double sin(double);
extern "C" double cos(double);
extern "C" double atan2(double, double);
#define fabs __fabs
#endif

// Keep unused retail diagnostics in the shared string pool on GameCube.
static char modelLabel[] = "ACTCreate";
static char actorFile[] = "actor.cpp";
static char countError[] = "Incorrect number of bones in actor";
#ifdef __MWERKS__
static char attachLabel[] = "ACTAttachFullDisplayObj";
#endif
static char actorWarning[] = "*** WARNING ***:%s(%d):%s\n";
#ifdef __MWERKS__
static char objectWarning[] = "previous DisplayObj buf is not released.";
#endif
static char parentWarning[] = "parent mtx is not calculated yet.";
static char staleWarning[] = "parent mtx is from old-attached parent.";
static char slotWarning[] = "FixMtx slot is full.";

static void* BuildModel(ActorModel** out, Skeleton* skeleton, GplResource* geometry, void* storage);
static u32 ModelCoreBytes(Skeleton* skeleton);
static void BuildNodes(ActorModel** out, Skeleton* skeleton, DisplayArena* arena);
static void FlattenBones(u16 parent, SkeletonBone* bone, ActorModel* model, u16* index);
static u32 GeometryBytes(Skeleton* skeleton, GplResource* geometry);
static u32 ObjectBytes(GplResource* geometry, SkeletonBone* bone);

void* CreateModel(ActorModel** out, Skeleton* skeleton, GplResource* geometry, void* storage) {
    bool own = false;
    if (!storage) {
        own = true;
        storage = DisplayAlloc(ModelBytes(skeleton, geometry), modelLabel);
    }
    void* end = BuildModel(out, skeleton, geometry, storage);
    (*out)->flags = 0;
    if (own) {
        (*out)->flags |= ActorModel::OwnStorage;
        return 0;
    }
    return end;
}

void LoadModel(ActorModel** out, const char* path) {
    ModelFiles files;
    files.Load(path, reinterpret_cast<const char*>(1));
    CreateModel(out, files.skeleton, files.geometry, 0);
    (*out)->flags |= ActorModel::OwnPalette | ActorModel::OwnSkeleton;
}

void ReleaseModel(ActorModel** out) {
    if (*out) {
        if (((*out)->flags & ActorModel::OwnSkeleton) && (*out)->skeleton) {
            CloseSkeleton(&(*out)->skeleton);
        }
        if (((*out)->flags & ActorModel::OwnPalette) && (*out)->geometry) {
            CloseGpl(&(*out)->geometry);
        }
        if ((*out)->object) {
            (*out)->object->ReleaseVertices();
        }
        if ((*out)->flags & ActorModel::OwnStorage) {
            if ((*out)->buffer) {
                DisplayFree((*out)->buffer);
            }
            DisplayFree(*out);
        }
        *out = 0;
    }
}

u32 ModelBytes(Skeleton* skeleton, GplResource* geometry) {
    u32 size = ModelCoreBytes(skeleton);
    if (geometry) {
        size += GeometryBytes(skeleton, geometry);
    }
    return size + ActorModel::Slots * sizeof(TextureOverride);
}

void* CreateSkinnedModel(ActorModel** out, Skeleton* skeleton, GplResource* geometry, void* storage) {
    void* end = CreateModel(out, skeleton, geometry, storage);
    storage = reinterpret_cast<void*>((reinterpret_cast<unsigned long>(end) + 31) & ~31UL);
    storage = (*out)->CopyVertices(storage);
    return storage;
}

u32 SkinnedModelBytes(Skeleton* skeleton, GplResource* geometry) {
    u32 size = (ModelBytes(skeleton, geometry) + 31) & ~31UL;
    size += geometry->SkinBytes();
    return size;
}

static void* BuildModel(ActorModel** out, Skeleton* skeleton, GplResource* geometry, void* storage) {
    DisplayArena arena;
    arena.Init(storage);
    UnpackSkeleton(skeleton);
    BuildNodes(out, skeleton, &arena);
    if (geometry) {
        (*out)->geometry = geometry;
        (*out)->BuildGeometry(geometry, &arena);
    } else {
        (*out)->geometry = 0;
    }
    (*out)->Sort();
    (*out)->SetOverrides(static_cast<TextureOverride*>(
        arena.Allocate(ActorModel::Slots * sizeof(TextureOverride))), ActorModel::Slots);
    return arena.End();
}

void CloneModel(ActorModel** out, ActorModel** source) {
    CreateModel(out, (*source)->skeleton, (*source)->geometry, 0);
}

static u32 ModelCoreBytes(Skeleton* skeleton) {
    u16 empty = 0xFFFF;
    BOOL skinned = static_cast<u8>(skeleton->skinSection != empty);
    UnpackSkeleton(skeleton);
    u32 stride = sizeof(ModelNode);
    if (skinned) {
        // The size calculation reserves two matrices per bone. Only the
        // inverse bind matrix is persistent. Updates use scratch storage.
        stride += 2 * sizeof(Mtx);
    }
    u32 size = 0;
    size += sizeof(ActorModel) + sizeof(Playback) + stride * skeleton->count;
    return size;
}

static void BuildNodes(ActorModel** out, Skeleton* skeleton, DisplayArena* arena) {
    u16 index = 0;
    u16 empty = 0xFFFF;
    BOOL skinned = static_cast<u8>(skeleton->skinSection != empty);
    *out = static_cast<ActorModel*>(arena->Allocate(sizeof(ActorModel)));
    (*out)->skeleton = skeleton;
    (*out)->count = skeleton->count;
    (*out)->drawList = 0;
    (*out)->playback = static_cast<Playback*>(arena->Allocate(sizeof(Playback)));
    (*out)->playback->Reset();
    (*out)->geometry = 0;
    (*out)->buffer = 0;
    (*out)->object = 0;
    (*out)->nodes = static_cast<ModelNode*>(arena->Allocate(skeleton->count * sizeof(ModelNode)));
    if (skinned) {
        (*out)->inverseBind = static_cast<Mtx*>(arena->Allocate(skeleton->count * sizeof(Mtx)));
    } else {
        (*out)->inverseBind = 0;
    }
    (*out)->pose.flags = 0;
    if (skeleton->root) {
        FlattenBones(ActorModel::NoNode, skeleton->root, *out, &index);
    }
    if (index != (*out)->count) {
        GameDebugReport(actorFile, 395, countError);
    }
    if (skinned) {
        (*out)->InvertBind();
    }
    for (u32 i = 0; i < ActorModel::Slots; ++i) {
        (*out)->inUse[i] = 0;
    }
    (*out)->callback = 0;
    (*out)->context = 0;
    (*out)->parent = 0;
    (*out)->matrixParent = 0;
    for (u32 i = 0; i < ActorModel::Slots; ++i) {
        (*out)->children[i] = 0;
        (*out)->joints[i] = ActorModel::NoNode;
    }
}

ModelNode* ActorModel::Node(u32 index) {
    return &nodes[index];
}

void ActorModel::InvertBind() {
    ModelNode* node;
    u16 index;
    u32 i;
    for (i = 0; i < count; ++i) {
        node = Node(i);
        index = node->parent;
        if (node->inherit == 1 && index != NoNode) {
            PSMTXConcat(inverseBind[index], node->bind, inverseBind[i]);
        } else {
            PSMTXCopy(node->bind, inverseBind[i]);
        }
    }
    for (i = 0; i < count; ++i) {
        PSMTXInverse(inverseBind[i], inverseBind[i]);
    }
}

static void FlattenBones(u16 parent, SkeletonBone* bone, ActorModel* model, u16* index) {
    while (bone) {
        ModelNode* node = model->Node(*index);
        node->correction = 0;
        node->parent = parent;
        node->inherit = bone->inherit;
        node->priority = bone->priority;
        node->bind = bone->bind;
        node->section = bone->section;
        node->object = 0;
        ++*index;
        if (bone->child) {
            FlattenBones(*index - 1, bone->child, model, index);
        }
        bone = bone->next;
    }
}

static u32 GeometryBytes(Skeleton* skeleton, GplResource* geometry) {
    u32 size = 0;
    if (skeleton->skinSection != ActorModel::NoNode) {
        size = DisplayObjectSize();
    }
    if (skeleton->root) {
        size += ObjectBytes(geometry, skeleton->root);
    }
    return size;
}

void ActorModel::BuildGeometry(GplResource* resource, DisplayArena* arena) {
    ActorModel* model = this;
    Mtx identity;
    u16 empty = NoNode;
    BOOL skinned = static_cast<u8>(model->skeleton->skinSection != empty);
    PSMTXIdentity(identity);
    if (skinned) {
        void* end = PlaceDisplayObject(&model->object, resource, model->skeleton->skinSection, arena->End());
        arena->Init(end);
        model->object->SetMatrix(identity);
    }
    if (model->skeleton->root) {
        model->BuildObjects(resource, arena);
    }
}

static u32 ObjectBytes(GplResource* geometry, SkeletonBone* bone) {
    u32 size = 0;
    while (bone) {
        if (bone->section != ActorModel::NoNode) {
            size += DisplayObjectSize();
        }
        if (bone->child) {
            size += ObjectBytes(geometry, bone->child);
        }
        bone = bone->next;
    }
    return size;
}

void ActorModel::BuildObjects(GplResource* resource, DisplayArena* arena) {
    ModelNode* node;
    u32 i;
    for (i = 0; i < count; ++i) {
        node = &nodes[i];
        if (node->section != NoNode) {
            void* end = PlaceDisplayObject(&node->object, resource, node->section, arena->End());
            arena->Init(end);
        }
    }
}

u32 ActorModel::FirstSection() const {
    for (u32 i = 0; i < count; ++i) {
        if (nodes[i].section != NoNode) {
            return i;
        }
    }
    return 0;
}

void ActorModel::SetFirstObject(GplInstance* value) {
    SetObject(value, FirstSection());
}

void ActorModel::ClearFirstObject() {
    ClearObject(FirstSection());
}

void ActorModel::Draw(const Mtx view, ...) {
    SetDisplayMatrix(1, view);
    Render();
}

void ActorModel::Render() {
    if (object) {
        SetDisplayVertices(static_cast<u8*>(object->SkinArray()));
        RenderObject(object);
        SetDisplayVertices(0);
    }
    for (ModelNode* node = drawList; node; node = node->next) {
        RenderObject(node->object);
    }
    for (int i = 0; i < Slots; ++i) {
        if (children[i] && (children[i]->attachmentFlags & RenderChild)) {
            children[i]->Render();
        }
    }
}

void ActorModel::DrawNodes() {
    MtxPtr matrix;
    u16 index;
    u16 i;
    u32 joint;
    Mtx world;
    Mtx transform;
    AnimationPose sample;
    WorldMatrix(world);
    Mtx* matrices = static_cast<Mtx*>(AllocateDisplayScratch(count * sizeof(Mtx)));
    for (i = 0; i < count; ++i) {
        joint = i;
        ModelNode* node = Node(joint);
        matrix = matrices[joint];
        if (playback->Sample(joint, &sample)) {
            PoseMatrix(&sample, matrix);
        } else {
            PSMTXCopy(node->bind, matrix);
        }
        if (node->correction) {
            PSMTXConcat(matrix, node->correction, matrix);
        }
        index = node->parent;
        if (node->inherit == 1 && index != NoNode) {
            PSMTXConcat(matrices[index], matrix, matrix);
        }
        if (node->object) {
            PSMTXConcat(world, matrix, transform);
            if (callback) {
                callback(joint, transform, context);
            }
            node->object->SetMatrix(transform);
            RenderObject(node->object);
        }
    }
    if (matrices) {
        FreeDisplayScratch(matrices);
    }
}

void ActorModel::WorldMatrix(Mtx out) {
    if (!parent) {
        PoseMatrix(&pose, out);
    } else if (!matrixParent) {
        OSReport(actorWarning, actorFile, 1068, parentWarning);
        PoseMatrix(&pose, out);
    } else {
        if (parent != matrixParent) {
            OSReport(actorWarning, actorFile, 1076, staleWarning);
        }
        if (attachmentFlags & InheritScale) {
            pose.flags &= 1;
            PoseMatrix(&pose, out);
            PSMTXConcat(parentMatrix, out, out);
        } else {
            PSMTXCopy(parentMatrix, out);
        }
    }
}

void ActorModel::Update() {
    UpdateMatrices(1, 1);
}

void ActorModel::UpdateRigid() {
    UpdateMatrices(0, 1);
}

static inline u8 SkinEnabled(const ActorModel* model, u8 skin) {
    u8 skinned = skin;
    if (skin) {
        BOOL hasSkin;
        if (!model->geometry || !model->geometry->skin) {
            hasSkin = FALSE;
        } else {
            hasSkin = TRUE;
        }
        skinned = hasSkin != 0;
    }
    return skinned;
}

void ActorModel::UpdateMatrices(u8 skin, u8 allNodes) {
    u16 i;
    Mtx world;
    Mtx transform;
    AnimationPose sample;
    WorldMatrix(world);
    u8 skinned = SkinEnabled(this, skin);
    Mtx* matrices = 0;
    Mtx* deformation = 0;
    if (allNodes) {
        if (!skinned) {
            matrices = static_cast<Mtx*>(AllocateDisplayScratch(count * sizeof(Mtx)));
        } else {
            matrices = static_cast<Mtx*>(AllocateDisplayScratch(count * 2 * sizeof(Mtx)));
            deformation = matrices + count;
        }
        for (i = 0; i < count; ++i) {
            ModelNode* node = Node(i);
            MtxPtr matrix = matrices[i];
            if (playback->Sample(i, &sample)) {
                PoseMatrix(&sample, matrix);
            } else {
                PSMTXCopy(node->bind, matrix);
            }
            if (node->correction) {
                PSMTXConcat(matrix, node->correction, matrix);
            }
            u16 index = node->parent;
            if (node->inherit == 1 && index != NoNode) {
                PSMTXConcat(matrices[index], matrix, matrix);
            }
            if (node->object) {
                PSMTXConcat(world, matrix, transform);
                node->object->SetMatrix(transform);
            }
            if (skinned) {
                PSMTXConcat(matrix, inverseBind[i], deformation[i]);
            }
        }
        if (skinned) {
            SKNIt(deformation, geometry->skin, static_cast<Ptr>(object->PositionArray()));
            GXInvalidateVtxCache();
        }
    }
    if (geometry && geometry->skin) {
        object->SetMatrix(world);
    }
    for (u32 i = 0; i < Slots; ++i) {
        ActorModel* child = children[i];
        if (child) {
            if (allNodes) {
                PSMTXConcat(world, matrices[joints[i]], child->parentMatrix);
            } else {
                Mtx joint;
                JointMatrix(joints[i], joint);
                PSMTXConcat(world, joint, child->parentMatrix);
            }
            child->matrixParent = this;
        }
    }
    if (matrices) {
        FreeDisplayScratch(matrices);
    }
    for (u32 i = 0; i < Slots; ++i) {
        ActorModel* child = children[i];
        if (child && (child->attachmentFlags & UpdateChild)) {
            child->UpdateMatrices(skin, allNodes);
        }
    }
}

inline MtxPtr ActorModel::AllocateCorrection() {
    for (u32 i = 0; i < Slots; ++i) {
        if (!inUse[i]) {
            inUse[i] = 1;
            return &corrections[i * 3];
        }
    }
    OSReport(actorWarning, actorFile, 1506, slotWarning);
    return 0;
}

void ActorModel::SetCorrection(const Mtx transform, u32 index) {
    ModelNode* node = Node(index);
    if (transform) {
        if (!node->correction) {
            node->correction = AllocateCorrection();
        }
        if (node->correction) {
            PSMTXCopy(transform, node->correction);
        }
    } else {
        if (node->correction) {
            int slot = (node->correction - corrections) / 3;
            if (inUse[slot] == 1) {
                inUse[slot] = 0;
            }
            node->correction = 0;
        }
    }
}

// Callers pass a second argument which this version ignores.
void ActorModel::CorrectFirst(const Mtx transform, u32) {
    SetCorrection(transform, FirstSection());
}

void ActorModel::JointMatrix(u32 index, Mtx out) {
    PSMTXIdentity(out);
    Mtx local[2];
    Mtx world;
    MtxPtr current;
    MtxPtr last;
    current = local[0];
    last = 0;
    while (true) {
        ModelNode* node = Node(index);
        AnimationPose sample;
        if (playback->Sample(index, &sample)) {
            PoseMatrix(&sample, current);
        } else {
            PSMTXCopy(node->bind, current);
        }
        if (node->correction) {
            PSMTXConcat(current, node->correction, current);
        }
        if (last) {
            PSMTXConcat(current, last, current);
        } else {
            last = local[1];
        }
        if (node->parent == NoNode) {
            break;
        }
        MtxPtr temp = current;
        current = last;
        index = node->parent;
        last = temp;
    }
    PoseMatrix(&pose, world);
    PSMTXConcat(world, current, out);
}

static const f32 Pi = 3.14159265358979323846f;

static inline f32 AngleDelta(f32 to, f32 from) {
    f32 delta = to - from;
    while (delta >= Pi) delta -= 2.0f * Pi;
    while (delta < -Pi) delta += 2.0f * Pi;
    return delta;
}

static inline void ClearTranslation(Mtx m) {
    m[0][3] = 0.0f;
    m[1][3] = 0.0f;
    m[2][3] = 0.0f;
}

// Limit yaw and pitch in actor space before blending rotations.
static void LookRotation(Mtx out, const Mtx current, const Vec* origin, const Vec* target,
                         f32 facing, f32 degrees, f32 blend) {
    Mtx view;
    Vec delta;
    Vec point;
    Quaternion start, end, result;
    f32 yaw;
    f32 limit = (Pi / 180.0f) * degrees;
    static f32 reverseAngle = 10.0f * (Pi / 180.0f);
    Vec forward = {0.0f, 0.0f, 1.0f};
    Vec up = {0.0f, 1.0f, 0.0f};
    Vec back = {0.0f, 0.0f, -1.0f};
    Vec direction;
    PSMTXMultVecSR(current, &back, &direction);
    if (0.0f == direction.x && 0.0f == direction.z) {
        CopyVector(&direction, &forward);
    }
    f32 previous = (f32)atan2(direction.x, direction.z);
    PSVECSubtract(target, origin, &delta);
    if (0.0f == delta.x && 0.0f == delta.z) {
        delta.z = 0.001f;
    }
    bool clamped = false;
    f32 targetAngle = (f32)atan2(delta.x, delta.z);
    yaw = targetAngle;
    f32 angle = AngleDelta(targetAngle, facing);
    if (fabs(angle) > limit) {
        if (angle < 0.0f) yaw = facing - limit;
        else yaw = facing + limit;
        clamped = true;
    }
    if (fabs(AngleDelta(yaw, Pi + previous)) < reverseAngle) {
        f64 distance = fabs(AngleDelta(facing, previous));
        blend *= Pi / distance;
        yaw = facing;
        clamped = true;
    } else {
        f32 turn = AngleDelta(yaw, previous);
        f32 opposite = AngleDelta(Pi + facing, previous);
        if (turn * opposite >= 0.0f) {
            f64 boundary = fabs(opposite);
            f64 distance = fabs(turn);
            if (distance > boundary) blend = -blend;
        }
    }
    if (clamped) {
        f32 length = SquareRoot(delta.x * delta.x + delta.z * delta.z);
        delta.x = length * (f32)sin(yaw);
        delta.z = length * (f32)cos(yaw);
    }
    if (degrees < 90.0f) {
        f32 radius = SquareRoot(delta.x * delta.x + delta.z * delta.z);
        f32 distance = SquareRoot(delta.z * delta.z + (delta.x * delta.x + delta.y * delta.y));
        f32 pitch = AngleDelta((f32)atan2(delta.y, radius), 0.0f);
        if (fabs(pitch) > limit) {
            delta.y = distance * (f32)sin(pitch < 0.0f ? -limit : limit);
        }
    }
    PSVECAdd(origin, &delta, &point);
    C_MTXLookAt(view, origin, &up, &point);
    PSMTXInverse(view, view);
    ClearTranslation(view);
    C_QUATMtx(&start, current);
    C_QUATMtx(&end, view);
    C_QUATSlerp(&start, &end, &result, blend);
    PSMTXQuat(out, &result);
}

void ActorModel::LookAt(const Vec* origin, const Vec* target, u32 index, f32 degrees, f32 blend) {
    Mtx joint;
    Mtx inverse;
    Mtx view;
    Mtx current;
    Mtx offset;
    Mtx undo;
    Mtx result;
    Mtx temp;
    Vec position;
    Vec direction;
    Vec point;

    if (blend < 0.0f) blend = 0.0f;
    if (blend > 1.0f) blend = 1.0f;
    const Vec forward = {0.0f, 0.0f, 1.0f};
    const Vec up = {0.0f, 1.0f, 0.0f};
#ifdef __MWERKS__
    Vec back = {0.0f, 0.0f, -1.0f};
#endif
    ModelNode* node = Node(index);
    MtxPtr saved = node->correction;
    // Measure the uncorrected joint while retaining the current rotation.
    node->correction = 0;
    JointMatrix(index, joint);
    node->correction = saved;

    if (origin) {
        CopyVector(&position, origin);
    } else {
        position.x = joint[0][3];
        position.y = joint[1][3];
        position.z = joint[2][3];
    }
    ClearTranslation(joint);
    PSMTXInverse(joint, inverse);
    PoseMatrix(&pose, temp);
    PSMTXMultVecSR(temp, &forward, &direction);
    if (0.0f == direction.x && 0.0f == direction.z) {
        CopyVector(&direction, &forward);
    }
    f32 facing = (f32)atan2(direction.x, direction.z);
    PSVECAdd(&position, &direction, &point);
    C_MTXLookAt(view, &position, &up, &point);
    PSMTXInverse(view, view);
    ClearTranslation(view);
    PSMTXConcat(inverse, view, offset);
    ClearTranslation(offset);
    PSMTXInverse(offset, undo);
    if (node->correction) {
        PSMTXConcat(joint, node->correction, temp);
    } else {
        PSMTXCopy(joint, temp);
    }
    PSMTXConcat(temp, offset, current);
    ClearTranslation(current);
    LookRotation(result, current, &position, target, facing, degrees, blend);
    PSMTXConcat(inverse, result, temp);
    PSMTXConcat(temp, undo, temp);
    SetCorrection(temp, index);
}

void ActorModel::Relax(u32 index, f32 blend) {
    Quaternion start, identity, result;
    if (blend < 0.0f) blend = 0.0f;
    if (blend > 1.0f) blend = 1.0f;
    static f32 epsilon = 0.00001f;
    ModelNode* node = Node(index);
    if (node->correction) {
        C_QUATMtx(&start, node->correction);
        identity.x = identity.y = identity.z = 0.0f;
        identity.w = 1.0f;
        C_QUATSlerp(&start, &identity, &result, blend);
        if (PSQUATDotProduct(&identity, &result) > 1.0f - epsilon) {
            SetCorrection(0, index);
        } else {
            PSMTXQuat(node->correction, &result);
        }
    }
}

void ActorModel::Detach() {
    ActorModel* child;
    for (int i = 0; i < Slots; ++i) {
        child = children[i];
        if (child) {
            child->parent = 0;
            if (child->attachmentFlags & DetachChildren) {
                child->Detach();
            }
            children[i] = 0;
        }
    }
}
