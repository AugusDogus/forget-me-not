#ifndef GAME_ACTOR_MODEL_H
#define GAME_ACTOR_MODEL_H

#include "game/Animation.h"
#include "game/DisplayObject.h"
#include "game/Skeleton.h"

struct ModelNode {
    u8 inherit;
    u8 priority;
    u16 parent;
    u32 section;
    GplInstance* object;
    MtxPtr bind;
    MtxPtr correction;
    ModelNode* next;
};

struct ModelFiles {
    Skeleton* skeleton;
    GplResource* geometry;

    void Load(const char* path, const char* palette);
};

typedef void (*BoneCallback)(u32 index, Mtx matrix, void* context);

struct ActorModel {
    enum { OwnPalette = 1, OwnSkeleton = 2, OwnStorage = 4 };
    enum { UpdateChild = 1, RenderChild = 2, DetachChildren = 4, InheritScale = 8 };
    enum { Slots = 4, NoNode = 0xFFFF };

    Skeleton* skeleton;
    u32 count;
    ModelNode* nodes;
    GplResource* geometry;
    void* buffer;
    GplInstance* object;
    Mtx* inverseBind;
    AnimationPose pose;
    ModelNode* drawList;
    // Three consecutive rows form one correction matrix.
    f32 corrections[Slots * 3][4];
    u8 inUse[Slots];
    BoneCallback callback;
    void* context;
    Mtx parentMatrix;
    ActorModel* parent;
    ActorModel* matrixParent;
    u32 attachmentFlags;
    ActorModel* children[Slots];
    u16 joints[Slots];
    u32 flags;
    Playback* playback;

    ModelNode* Node(u32 index);
    // Returns the node index, falling back to the root.
    u32 FirstSection() const;
    void SetFirstObject(GplInstance* object);
    void SetObject(GplInstance* object, u32 index);
    void ClearFirstObject();
    void ClearObject(u32 index);
    void SetTexture(u32 slot, TextureEntry* texture);
    void SetOverrides(TextureOverride* table, u32 count);
    void Render();
    void Draw(const Mtx view, ...);
    void DrawNodes();
    void WorldMatrix(Mtx out);
    void Update();
    void UpdateRigid();
    void UpdateMatrices(u8 skin, u8 allNodes);
    MtxPtr AllocateCorrection();
    void SetCorrection(const Mtx transform, u32 index);
    void CorrectFirst(const Mtx transform, u32 mode = 1);
    void JointMatrix(u32 index, Mtx out);
    void LookAt(const Vec* origin, const Vec* target, u32 index, f32 degrees, f32 blend);
    void Relax(u32 index, f32 blend);
    void Detach();
    void SetVertices(void* data);
    void* CopyVertices(void* data);
    void SetCallback(BoneCallback fn, void* arg);
    void Hide();
    void Show();
    void BuildGeometry(GplResource* resource, DisplayArena* arena);
    void BuildObjects(GplResource* resource, DisplayArena* arena);
    void Sort();
    void InvertBind();
    AnimationPose* Pose();
    void Attach(ActorModel* child, u16 joint);
    void AttachDefault(ActorModel* child);
    void ClearAttachmentFlags(u32 mask);
    void SetAnimation(AnimationBank* bank, u32 group, u16 index, f32 time);
    void SetRate(f32 speed);
    bool Advance();
    void SetLoop(u8 loop);
    u32 Looping() const;
    void Rewind();
    void Unlink();
    f32 Position() const;
    Playback* Player() const;
    void Restore(const Playback* player);
    bool Compatible(const Skeleton* other) const;
};

void* CreateModel(ActorModel** out, Skeleton* skeleton, GplResource* geometry, void* storage);
void LoadModel(ActorModel** out, const char* path);
void ReleaseModel(ActorModel** out);
u32 ModelBytes(Skeleton* skeleton, GplResource* geometry);
void* CreateSkinnedModel(ActorModel** out, Skeleton* skeleton, GplResource* geometry, void* storage);
u32 SkinnedModelBytes(Skeleton* skeleton, GplResource* geometry);
void CloneModel(ActorModel** out, ActorModel** source);

#endif
