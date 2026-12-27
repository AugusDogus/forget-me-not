#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>

#include "game/ActorModel.h"

#if __SIZEOF_POINTER__ == 4
static_assert(sizeof(ActorModel) == 0x17C && sizeof(ModelNode) == 0x18, "model layout");
static_assert(offsetof(ActorModel, parent) == 0x150 && offsetof(ActorModel, playback) == 0x178, "model links");
#endif

static void checkMatrix(const Mtx actual, const Mtx expected) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j) {
            assert(std::fabs(actual[i][j] - expected[i][j]) < 0.0002f * (1 + std::fabs(expected[i][j])));
        }
    }
}

static void checkPose(ActorModel* model) {
    std::unique_ptr<Mtx[]> matrices(new Mtx[model->count]);
    model->Update();
    for (u32 i = 0; i < model->count; ++i) {
        ModelNode& node = model->nodes[i];
        AnimationPose pose = {};
        if (model->Player()->Sample(i, &pose)) {
            PoseMatrix(&pose, matrices[i]);
        } else {
            PSMTXCopy(node.bind, matrices[i]);
        }
        if (node.parent != ActorModel::NoNode && node.inherit == 1) {
            PSMTXConcat(matrices[node.parent], matrices[i], matrices[i]);
        }
        if (node.object) checkMatrix(node.object->Matrix(), matrices[i]);
        if (model->inverseBind && !model->Player()->HasClip()) {
            Mtx identity, result;
            PSMTXIdentity(identity);
            // Bone 7 of tin11 is scaled to zero. The SDK leaves an in-place
            // inverse unchanged if the determinant is zero.
            if (i == 7 && !std::strcmp(model->skeleton->paletteName, "tin11.gpl")) {
                for (int r = 0; r < 3; ++r) {
                    for (int c = 0; c < 3; ++c) assert(matrices[i][r][c] == 0);
                }
                checkMatrix(model->inverseBind[i], matrices[i]);
            } else {
                PSMTXConcat(matrices[i], model->inverseBind[i], result);
                checkMatrix(result, identity);
            }
        }
    }
    Mtx root;
    model->JointMatrix(0, root);
    checkMatrix(root, matrices[0]);
}

void checkModelAnimation(ActorModel* model, AnimationBank* bank) {
    model->SetAnimation(bank, 0, 0, 0);
    assert(model->Player()->HasClip() && !model->Looping());
    model->SetLoop(1);
    model->SetRate(0.5f * model->Player()->duration);
    assert(!model->Advance() && model->Looping());
    assert(model->Position() == model->Player()->rate);
    checkPose(model);
    model->Rewind();
    assert(model->Position() == 0);
}

void checkModel(Skeleton* sk, GplResource* handle) {
    const bool skin = handle && handle->skin;
    u32 capacity = skin ? SkinnedModelBytes(sk, handle) : ModelBytes(sk, handle);
    std::unique_ptr<u8[]> storage(new u8[capacity + 32]);
    std::memset(storage.get(), 0xA5, capacity + 32);
    ActorModel* model;
    void* end = skin ? CreateSkinnedModel(&model, sk, handle, storage.get())
                     : CreateModel(&model, sk, handle, storage.get());
    assert(reinterpret_cast<u8*>(model) == storage.get());
    assert(static_cast<u8*>(end) > storage.get() && static_cast<u8*>(end) <= storage.get() + capacity);
    assert(model->flags == 0 && model->count == sk->count && model->geometry == handle);
    assert(model->Compatible(sk) && !model->Player()->HasClip() && !model->Pose()->flags);
    assert((model->inverseBind != nullptr) == (sk->skinSection != ActorModel::NoNode));
    assert((model->object != nullptr) == skin);
    if (skin) {
        assert(model->object->section == handle->palette->entries[sk->skinSection].section);
        assert(!std::memcmp(model->object->vertices, handle->skinBuffer, handle->skinSize));
        assert(static_cast<u8*>(model->object->vertices) + handle->skinSize == end);
        assert((model->object->flags & GplInstance::OwnVertices) == 0);
    }
    unsigned visible = 0;
    for (u32 i = 0; i < model->count; ++i) {
        ModelNode& node = model->nodes[i];
        const SkeletonBone& bone = sk->bones[i];
        assert(node.bind == bone.bind && !node.correction && bone.inherit == node.inherit);
        assert(node.parent == (bone.parent ? bone.parent->index : static_cast<u16>(ActorModel::NoNode)));
        assert(node.priority == bone.priority && node.section == bone.section);
        if (handle && bone.section != ActorModel::NoNode) {
            assert(node.object && node.object->section == handle->palette->entries[node.section].section);
            ++visible;
        } else {
            assert(!node.object);
        }
    }
    ModelNode* previous = nullptr;
    for (ModelNode* it = model->drawList; it; it = it->next) {
        assert(visible && it->object);
        assert(!previous || previous->priority < it->priority ||
               (previous->priority == it->priority && previous < it));
        previous = it;
        --visible;
    }
    assert(!visible);
    checkPose(model);
    model->Hide();
    if (model->object) assert(!model->object->visible);
    for (ModelNode* it = model->drawList; it; it = it->next) assert(!it->object->visible);
    model->Show();
    if (model->object) assert(model->object->visible);
    for (ModelNode* it = model->drawList; it; it = it->next) assert(it->object->visible);

    ActorModel* clone;
    CloneModel(&clone, &model);
    assert(clone->skeleton == sk && clone->geometry == handle);
    assert(clone->nodes != model->nodes && clone->Player() != model->Player());
    ReleaseModel(&clone);
    ReleaseModel(&model);
    assert(!model && !clone);
    for (u32 i = 0; i < 32; ++i) assert(storage[capacity + i] == 0xA5);
}

static void checkBuffers() {
    GplInstance* object;
    assert(!PlaceDisplayObject(&object, nullptr, 0, nullptr));
    assert(object->flags == GplInstance::OwnInstance && !object->textures);
    ReleaseDisplayObject(&object);
    assert(!PlaceDisplayObjectWithTextures(&object, nullptr, 0, 2, nullptr));
    assert(object->flags == GplInstance::OwnInstance && object->textureCount == 2);
    assert(object->textures[0].slot == -1 && object->textures[1].slot == -1);
    ReleaseDisplayObject(&object);
    std::unique_ptr<u8[]> memory(new u8[DisplayObjectSize(3)]);
    void* end = PlaceDisplayObjectWithTextures(&object, nullptr, 0, 3, memory.get());
    assert(end == memory.get() + DisplayObjectSize(3) && !object->flags);
    assert(object->textures == reinterpret_cast<TextureOverride*>(object + 1));
    ReleaseDisplayObject(&object);
    assert(!object);
}

static void checkRotation(ActorModel& model) {
    Vec target = {5, 0, 0};
    model.LookAt(nullptr, &target, 0, 30, 2);
    Mtx expected;
    PSMTXRotRad(expected, 'y', 0.5235987756f);
    assert(model.nodes[0].correction && model.inUse[0]);
    checkMatrix(model.nodes[0].correction, expected);
    model.Relax(0, -1);
    checkMatrix(model.nodes[0].correction, expected);
    model.Relax(0, 0.5f);
    PSMTXRotRad(expected, 'y', 0.2617993878f);
    checkMatrix(model.nodes[0].correction, expected);
    model.Relax(0, 1);
    assert(!model.nodes[0].correction && !model.inUse[0]);
    Vec origin = {10, 0, 0};
    model.LookAt(&origin, &target, 0, 90, 0.5f);
    PSMTXRotRad(expected, 'y', -0.7853981634f);
    checkMatrix(model.nodes[0].correction, expected);
    model.SetCorrection(nullptr, 0);
}

static void visit(u32 index, Mtx matrix, void* context) {
    auto count = static_cast<u32*>(context);
    assert(index == *count);
    ++*count;
    matrix[2][3] += 10;
}

void checkModelLogic() {
    checkBuffers();
    ModelNode nodes[3] = {};
    GplInstance objects[3] = {};
    Mtx bind[3];
    Playback player = {};
    player.Reset();
    ActorModel model = {};
    model.nodes = nodes;
    model.playback = &player;
    model.count = 3;
    for (u32 i = 0; i < 3; ++i) {
        PSMTXIdentity(bind[i]);
        nodes[i].bind = bind[i];
        nodes[i].inherit = 1;
        nodes[i].parent = i ? i - 1 : 0xFFFF;
        nodes[i].section = i;
        nodes[i].priority = i == 2 ? 0 : 1;
        model.SetObject(&objects[i], i);
    }
    assert(model.drawList == &nodes[2] && nodes[2].next == &nodes[0] && nodes[0].next == &nodes[1]);
    model.ClearFirstObject();
    assert(!nodes[0].object && nodes[2].next == &nodes[1]);
    model.SetFirstObject(&objects[0]);
    assert(nodes[2].next == &nodes[0]);
    checkRotation(model);

    bind[0][0][3] = 2;
    bind[1][1][3] = 3;
    bind[2][2][3] = 4;
    model.Pose()->SetTranslation(6, 0, 0);
    Mtx correction;
    PSMTXIdentity(correction);
    correction[0][3] = 1;
    model.CorrectFirst(correction);
    model.UpdateRigid();
    Mtx expected;
    PSMTXIdentity(expected);
    PSMTXTransApply(expected, expected, 9, 3, 4);
    checkMatrix(objects[2].Matrix(), expected);
    u32 visits = 0;
    model.SetCallback(visit, &visits);
    model.DrawNodes();
    assert(visits == 3);
    expected[2][3] += 10;
    checkMatrix(objects[2].Matrix(), expected);
    model.SetCallback(nullptr, nullptr);
    model.CorrectFirst(nullptr);
    assert(!model.inUse[0] && !nodes[0].correction);
    nodes[1].inherit = 0;
    model.UpdateRigid();
    assert(objects[2].Matrix()[0][3] == 6 && objects[2].Matrix()[1][3] == 3);
    nodes[1].inherit = 1;

    ActorModel child = {}, grandchild = {};
    Skeleton skeleton = {};
    u16 joint = 2;
    skeleton.version = 0xFFFFFFFF;
    skeleton.userData = &joint;
    child.skeleton = &skeleton;
    child.pose.SetTranslation(1, 2, 3);
    child.pose.SetScale(2, 3, 4);
    model.AttachDefault(&child);
    assert(model.children[0] == &child && model.joints[0] == 2 && child.parent == &model);
    child.ClearAttachmentFlags(ActorModel::UpdateChild);
    model.Update();
    Mtx world;
    child.WorldMatrix(world);
    PSMTXScale(expected, 2, 3, 4);
    PSMTXTransApply(expected, expected, 8, 3, 4);
    checkMatrix(world, expected);
    assert(child.pose.flags == 1 && child.matrixParent == &model);
    child.ClearAttachmentFlags(ActorModel::InheritScale);
    child.WorldMatrix(world);
    checkMatrix(world, child.parentMatrix);
    child.Attach(&grandchild, 0);
    model.Detach();
    assert(!child.parent && !grandchild.parent && !child.children[0] && !model.children[0]);
}
