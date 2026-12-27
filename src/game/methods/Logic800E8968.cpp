#include "game/Motion.h"
#include "game/ActorModel.h"
#include "game/CharacterProfile.h"
#include "game/Directions.h"
#include "game/Task.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/ModelPreview.h"
#include "game/SaveGame.h"
#endif

namespace Preview {
struct RenderTask : DrawTask {
    virtual ~RenderTask() {}

    s32 Draw(u32 events);
    void* context;
};

#ifdef AWL_HOST
typedef ResidentResources Render;
typedef ResidentPlayback Playback;
typedef ResidentSlot Character;
typedef SmallResidentSlot Animal;
typedef LargeResidentSlot Guest;
#else
struct Render {
    s32 state;
    ActorModel* model;
    u8 data08[8];
    TexturePalette* palette;
    TexturePalette* overlay;
    u8 data18[0x10];
    RenderTask task;
};

struct Playback {
    ~Playback();
    u8 data[0xD0];
};

struct Attachment {
    ~Attachment();
    u8 data[0x1C];
};

struct Character {
    virtual void Release();
    virtual void Update();
    virtual void Draw();

    s32 kind;
    s32 variant;
    bool active;
    Render render;
    Playback playback;
    u8 face[0x3C];
    Attachment attachment;
};

struct Animal : Character {
    void Release();
    void Update();
    void Draw();
    u8 face[0x1C];
};

struct Guest : Character {
    void Release();
    void Update();
    void Draw();
    u8 face[0x30];
};
#endif

#ifdef AWL_HOST
typedef AnimalRecord Record;
#else
struct RecordFields : ProfileRecord {
    u8 data[0x18];
};

struct Record : RecordFields {
    virtual s32 GetVariant();
};
#endif

#ifdef AWL_HOST
typedef ModelPreview View;
typedef PreviewUpdate ViewUpdate;
#else
struct View;

struct ViewUpdate : UpdateTask {
    View* owner;
};

struct View : VirtualSlots<4, 0x2C> {
    virtual DrawTask* GetDrawTask();
    f32 x;
    f32 y;
    Vec rotation;
    ViewUpdate update;
    u8 data38[0x1C];
    RenderTask draw;
    RenderTask foreground;
    s32 id;
    s32 kind;
    s32 variant;
    s32 field98;
    Character* actor;
    Animal* animal;
    Guest* pet;
    u8 dataA8[8];
    GplInstance* item;
    f32 depth;
    f32 width;
    f32 height;
    f32 scale;
    f32 fov;
    f32 zoom;
    bool active;
    bool fieldCD;
    bool usePreset;

    template <class T> T* Part(T Character::* member) {
        switch (kind) {
        case 1:
            if (actor) {
                return &(actor->*member);
            }
            break;
        case 2:
        case 3:
            if (animal) {
                return &(animal->*member);
            }
            break;
        case 4:
            if (pet) {
                return &(pet->*member);
            }
            break;
        }
        return NULL;
    }

    void Clear() {
        id = -1;
        kind = 6;
        variant = 6;
    }
};

#endif

struct Effect {
    s32 flags;
    s32 kind;
    u8 joint;
    Vec offset;
    f32 time;
};

struct Sound {
    s32 flags;
    u16 id;
};

struct Event {
    Effect* effect;
    Sound* sound;
};

struct Events {
    u8 data[8];
    Event* start;
};

struct Clip {
    s32 flags;
    Events* events;
};

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern void* gEffectManager;
extern void* gSoundManager;

MotionStep previewMotionA[] = {
    {0x412, 0x3FFC1, 0},
    {0xFFFFFFFF, 0xFFFFFFFF, 0},
};

MotionStep previewMotionB[] = {
    {0x414, 0x3FFC3, 0},
    {0xFFFFFFFF, 0xFFFFFFFF, 0},
};

void ReleaseCatPalettes(s32);
void ReleaseAllDogModels();
void ReleaseAllDogPalettes();
void ApplyCharacterFaceTextures(void*, ActorModel*, TexturePalette*, TexturePalette*, TexturePalette*);
void ApplyAnimalEyeTexture(void*, ActorModel*, TexturePalette*);
void ApplyCatFaceTextures(void*, ActorModel*, TexturePalette*, TexturePalette*);
void RegisterActorShadowDraw(Render*);
void PlayActorStateMotionAtSpeed(Character*, s32, s32, s32, s32, f32);
void PlayLivestockStateMotionAtSpeed(Animal*, s32, s32, s32, f32);
void PlayBirdStateMotionAtSpeed(Animal*, s32, s32, s32, s32, f32);
void PlayActorMotionSequence(Character*, const MotionStep*);
void SetLivestockModelTextureFrame(Animal*, s32, s32);
void SetBirdModelTextureFrame(Animal*, s32, s32);
void SetDogModelTextureFrame(Animal*, s32, s32);
#ifndef AWL_HOST
Record* FindAnimalRecord(void*, s32);
#endif
void CreateEffectOnJoint(void*, s32, ActorModel*, u32, Vec*, Vec*, f32);
void ReleasePreviewGround(View*);
s32 DrawActorModelPreview(View*, u32);
s32 DrawItemModelPreview(View*, u32);
void PlaySoundEffect(void*, u32, s32);
Clip* GetAnimationEventTrack(s32);
void SetMotionSequenceSpeed(Playback*, f32);
bool IsMotionSequenceComplete(Playback*);
}

extern "C" Render* GetPreviewActorRender(View* self) {
#ifdef AWL_HOST
    return self->Part(&Character::resources);
#else
    return self->Part(&Character::render);
#endif
}

extern "C" void SetPreviewAnimalTextureFrame(View* self, s32 action) {
#ifdef AWL_HOST
    Record* record = FindAnimalRecord(&gSaveGame->animals, self->id);
#else
    Record* record = FindAnimalRecord(gSaveGame + 0x27E60, self->id);
#endif
    if (!record && self->id >= 49 && self->id <= 64) {
        return;
    }
    if (record) {
        s32 kind = record->kind;
#ifdef AWL_HOST
        s32 subtype = record->variant;
#else
        s32 subtype = record->subtype;
#endif
        if (kind == 29) {
            SetBirdModelTextureFrame(self->animal, subtype, action);
        } else {
            SetLivestockModelTextureFrame(self->animal, kind, action);
        }
    } else {
        SetDogModelTextureFrame(self->animal, self->id, action);
    }
}

extern "C" void PlayPreviewActorMotion(View* self, s32 action, f32 speed) {
    switch (self->kind) {
    case 1:
        PlayActorStateMotionAtSpeed(self->actor, self->id, action, 0, 0, speed);
        break;
    case 2: {
#ifdef AWL_HOST
        Record* record = FindAnimalRecord(&gSaveGame->animals, self->id);
#else
        Record* record = FindAnimalRecord(gSaveGame + 0x27E60, self->id);
#endif
        if (!record && self->id >= 49 && self->id <= 64) {
            return;
        }
        s32 kind = record->kind;
        if (kind == 29) {
#ifdef AWL_HOST
            PlayBirdStateMotionAtSpeed(self->animal, record->variant, action, record->Sick(), 0, speed);
        } else {
            PlayLivestockStateMotionAtSpeed(self->animal, kind, action, record->Sick(), speed);
#else
            s32 subtype = record->subtype;
            PlayBirdStateMotionAtSpeed(self->animal, subtype, action, record->GetVariant(), 0, speed);
        } else {
            PlayLivestockStateMotionAtSpeed(self->animal, kind, action, record->GetVariant(), speed);
#endif
        }
        break;
    }
    case 3:
        PlayActorStateMotionAtSpeed(self->animal, self->id, action, 0, 0, speed);
        break;
    case 4:
        PlayActorStateMotionAtSpeed(self->pet, self->id, action, 0, 0, speed);
        break;
    }
}

extern "C" void PlayCriticalStaminaPreviewMotion(View* self, f32 speed) {
    if (self->kind == 1) {
        PlayActorMotionSequence(self->actor, previewMotionA);
        SetMotionSequenceSpeed(self->Part(&Character::playback), speed);
    }
}

extern "C" void PlayLowStaminaPreviewMotion(View* self, f32 speed) {
    if (self->kind == 1) {
        PlayActorMotionSequence(self->actor, previewMotionB);
        SetMotionSequenceSpeed(self->Part(&Character::playback), speed);
    }
}

extern "C" bool IsPreviewMotionFinished(View* self) {
    switch (self->kind) {
    case 1:
        if (self->actor) {
            return IsMotionSequenceComplete(&self->actor->playback);
        }
        break;
    case 2:
    case 3:
        if (self->animal) {
            return IsMotionSequenceComplete(&self->animal->playback);
        }
        break;
    case 4:
        if (self->pet) {
            return IsMotionSequenceComplete(&self->pet->playback);
        }
        break;
    }
    return true;
}

static inline void PlayEffect(View* self, s32 id) {
    Sound* sound;
    void* manager = gEffectManager;
    Event* event = GetAnimationEventTrack(id)->events->start;
    Effect* effect = event->effect;
    sound = event->sound;
    if (self->kind == 1) {
#ifdef AWL_HOST
        CreateEffectOnJoint(manager, effect->kind, GetPreviewActorRender(self)->model, effect->joint,
#else
        CreateEffectOnJoint(manager, effect->kind, self->Part(&Character::render)->model, effect->joint,
#endif
                    &effect->offset, NULL, effect->time);
        PlaySoundEffect(gSoundManager, sound->id, 0);
    }
}

extern "C" void PlayLowStaminaPreviewEffect(View* self) {
    PlayEffect(self, 9);
}

extern "C" void PlaySleepyPreviewEffect(View* self) {
    PlayEffect(self, 10);
}

extern "C" void ClearModelPreview(View* self) {
    if (self->actor) {
        self->actor->Release();
        delete self->actor;
        self->actor = NULL;
        self->Clear();
    }
    if (self->animal) {
        self->animal->Release();
        delete self->animal;
        if (self->kind == 3) {
            ReleaseAllDogPalettes();
            ReleaseAllDogModels();
        }
        self->animal = NULL;
        self->Clear();
    }
    if (self->pet) {
        self->pet->Release();
        delete self->pet;
        if (self->id != 43) {
            ReleaseCatPalettes(self->id);
        }
        self->pet = NULL;
        self->Clear();
    }
    self->item->Initialize();
    self->id = 0;
    self->kind = 6;
    self->variant = 6;
    ReleasePreviewGround(self);
}

extern "C" s32 DrawModelPreview(View* self, u32 events) {
    if (self->kind != 6) {
        if (IsEmpty(self->item)) {
            return DrawActorModelPreview(self, events);
        }
        return DrawItemModelPreview(self, events);
    }
    return 0;
}

extern "C" s32 RegisterModelPreviewTasks(View* self, TaskManager* tasks) {
    UpdateTask* update = &self->update;
    if (!update->owner) {
        tasks->UpdateQueue::Register(update, 0x1000);
    }
#ifdef AWL_HOST
    DrawTask* draw = self->FourthPass();
#else
    DrawTask* draw = self->GetDrawTask();
#endif
    if (!draw->owner) {
        tasks->DrawQueue::Register(draw, 0x2001);
    }
    draw = &self->foreground;
    if (!draw->owner) {
        tasks->DrawQueue::Register(draw, 0xCF02);
    }
    draw = &self->draw;
    if (!draw->owner) {
        tasks->DrawQueue::Register(draw, 0xC603);
    }
    return 1;
}

extern "C" s32 UpdateModelPreviewPose(ViewUpdate* task, u32) {
    View* self = task->owner;
    bool visible = false;
    if (self->kind != 0 && self->kind != 6) {
        visible = true;
    }
    if (visible) {
        Vec position = origin;
#ifdef AWL_HOST
        Render* render = GetPreviewActorRender(self);
#else
        Render* render = self->Part(&Character::render);
#endif
        render->model->Pose()->SetEuler(57.29578f * self->rotation.x, 57.29578f * self->rotation.y,
                                        57.29578f * self->rotation.z);
        render->model->Pose()->SetTranslation(position.x, position.y - self->height / 2.0f,
                                              position.z);
        f32 width = self->width;
        render->model->Pose()->SetScale(width, width, width);
        render->model->Update();
        switch (self->kind) {
        case 1:
#ifdef AWL_HOST
            ApplyCharacterFaceTextures(&self->actor->face, render->model, render->eyes, render->mouth,
                                       NULL);
            break;
        case 2:
        case 3:
            ApplyAnimalEyeTexture(&self->animal->expression, render->model, render->eyes);
            break;
        case 4:
            ApplyCatFaceTextures(&self->pet->expression, render->model, render->eyes, render->mouth);
#else
            ApplyCharacterFaceTextures(self->actor->face, render->model, render->palette, render->overlay,
                        NULL);
            break;
        case 2:
        case 3:
            ApplyAnimalEyeTexture(self->animal->face, render->model, render->palette);
            break;
        case 4:
            ApplyCatFaceTextures(self->pet->face, render->model, render->palette, render->overlay);
#endif
            break;
        }
        if (self->active) {
            RegisterActorShadowDraw(render);
        }
    }
    return 0;
}
} // namespace Preview
