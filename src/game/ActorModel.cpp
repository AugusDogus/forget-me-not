#include "game/ActorModel.h"

void ActorModel::SetVertices(void* data) {
    if (object) {
        object->SetVertices(data);
    }
}

void ActorModel::SetObject(GplInstance* value, u32 index) {
    ModelNode* node = &nodes[index];
    if (node->object) {
        node->object = value;
    } else {
        node->object = value;
        Sort();
    }
}

void ActorModel::ClearObject(u32 index) {
    ModelNode* node = &nodes[index];
    if (node->object) {
        node->object = 0;
        Sort();
    }
}

void ActorModel::SetTexture(u32 slot, TextureEntry* texture) {
    if (object) {
        object->SetTexture(slot, texture);
    }
    for (ModelNode* node = drawList; node; node = node->next) {
        node->object->SetTexture(slot, texture);
    }
}

void ActorModel::SetOverrides(TextureOverride* table, u32 size) {
    if (object) {
        object->SetOverrides(table, size);
    }
    for (ModelNode* node = drawList; node; node = node->next) {
        node->object->SetOverrides(table, size);
    }
}

void ActorModel::SetCallback(BoneCallback fn, void* arg) {
    callback = fn;
    context = arg;
}

void ActorModel::Hide() {
    if (object) object->Hide();
    for (u16 i = 0; i < count; ++i) {
        if (nodes[i].object) nodes[i].object->Hide();
    }
}

void ActorModel::Show() {
    if (object) object->Show();
    for (u16 i = 0; i < count; ++i) {
        if (nodes[i].object) nodes[i].object->Show();
    }
}

AnimationPose* ActorModel::Pose() {
    return &pose;
}

void ActorModel::Sort() {
    ModelNode* node;
    ModelNode* prev;
    ModelNode* next;
    drawList = 0;
    for (u32 i = 0; i < count; ++i) {
        node = &nodes[i];
        if (node->object) {
            next = drawList;
            prev = 0;
            while (next) {
                if (next->priority > node->priority) {
                    break;
                }
                prev = next;
                next = next->next;
            }
            if (!prev) {
                node->next = next;
                drawList = node;
            } else {
                node->next = next;
                prev->next = node;
            }
        }
    }
}

void ActorModel::Attach(ActorModel* child, u16 joint) {
    for (u32 i = 0; i < Slots; ++i) {
        if (!children[i]) {
            child->parent = this;
            children[i] = child;
            joints[i] = joint;
            children[i]->attachmentFlags = UpdateChild | RenderChild | DetachChildren | InheritScale;
            return;
        }
    }
}

void ActorModel::AttachDefault(ActorModel* child) {
    Attach(child, child->skeleton->Attachments()[0]);
}

void ActorModel::ClearAttachmentFlags(u32 mask) {
    attachmentFlags &= ~mask;
}

void ModelFiles::Load(const char* path, const char* palette) {
    LoadSkeleton(&skeleton, path);
    // A path of 1 means to use the embedded GPL name.
    if (palette == reinterpret_cast<const char*>(1)) {
        UnpackSkeleton(skeleton);
        palette = skeleton->paletteName;
    }
    if (palette) {
        LoadTexturedGpl(&geometry, palette);
    } else {
        geometry = 0;
    }
}

void* ActorModel::CopyVertices(void* data) {
    return object->CopyVertices(geometry, data);
}

void ActorModel::SetAnimation(AnimationBank* bank, u32 group, u16 index, f32 time) {
    playback->SetClip(bank->Clip(group, index), time);
}

void ActorModel::SetRate(f32 speed) {
    playback->SetRate(speed);
}

bool ActorModel::Advance() {
    return playback->Advance();
}

void ActorModel::SetLoop(u8 loop) {
    playback->SetLoop(loop);
}

u32 ActorModel::Looping() const {
    return playback->Looping();
}

void ActorModel::Rewind() {
    playback->Rewind();
}

void ActorModel::Unlink() {
    Player()->Unlink();
}

f32 ActorModel::Position() const {
    return !playback->next ? playback->position : playback->next->position;
}

Playback* ActorModel::Player() const {
    return playback;
}

void ActorModel::Restore(const Playback* player) {
    *playback = *player;
}

bool ActorModel::Compatible(const Skeleton* other) const {
    return count == other->count;
}
