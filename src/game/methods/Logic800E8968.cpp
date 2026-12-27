#include "game/Motion.h"
#include "game/ActorModel.h"
#include "game/CharacterProfile.h"
#include "game/Directions.h"
#include "game/Task.h"
#include "game/Virtual.h"

namespace Preview {
struct RenderTask : DrawTask {
    virtual ~RenderTask() {}

    s32 Draw(u32 events);
    void* context;
};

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

struct RecordFields : ProfileRecord {
    u8 data[0x18];
};

struct Record : RecordFields {
    virtual s32 GetVariant();
};

struct View;

struct ViewUpdate : UpdateTask {
    View* preview;
};

struct View : VirtualSlots<4, 0x2C> {
    virtual DrawTask* GetDrawTask();
    f32 x;
    f32 y;
    Vec angles;
    ViewUpdate update;
    u8 data38[0x1C];
    RenderTask backdrop;
    RenderTask foreground;
    s32 id;
    s32 kind;
    s32 mode;
    s32 field98;
    Character* character;
    Animal* animal;
    Guest* guest;
    u8 dataA8[8];
    GplInstance* object;
    f32 depth;
    f32 scale;
    f32 height;
    f32 width;
    f32 fov;
    f32 zoom;
    bool updateRender;
    bool fieldCD;
    bool usePreset;

    template <class T> T* Part(T Character::* member) {
        switch (kind) {
        case 1:
            if (character) {
                return &(character->*member);
            }
            break;
        case 2:
        case 3:
            if (animal) {
                return &(animal->*member);
            }
            break;
        case 4:
            if (guest) {
                return &(guest->*member);
            }
            break;
        }
        return NULL;
    }

    void Clear() {
        id = -1;
        kind = 6;
        mode = 6;
    }
};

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
extern u8* gSaveGame;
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
Record* FindAnimalRecord(void*, s32);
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
    return self->Part(&Character::render);
}

extern "C" void SetPreviewAnimalTextureFrame(View* self, s32 action) {
    Record* record = FindAnimalRecord(gSaveGame + 0x27E60, self->id);
    if (!record && self->id >= 49 && self->id <= 64) {
        return;
    }
    if (record) {
        s32 kind = record->kind;
        s32 subtype = record->subtype;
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
        PlayActorStateMotionAtSpeed(self->character, self->id, action, 0, 0, speed);
        break;
    case 2: {
        Record* record = FindAnimalRecord(gSaveGame + 0x27E60, self->id);
        if (!record && self->id >= 49 && self->id <= 64) {
            return;
        }
        s32 kind = record->kind;
        if (kind == 29) {
            s32 subtype = record->subtype;
            PlayBirdStateMotionAtSpeed(self->animal, subtype, action, record->GetVariant(), 0, speed);
        } else {
            PlayLivestockStateMotionAtSpeed(self->animal, kind, action, record->GetVariant(), speed);
        }
        break;
    }
    case 3:
        PlayActorStateMotionAtSpeed(self->animal, self->id, action, 0, 0, speed);
        break;
    case 4:
        PlayActorStateMotionAtSpeed(self->guest, self->id, action, 0, 0, speed);
        break;
    }
}

extern "C" void PlayCriticalStaminaPreviewMotion(View* self, f32 speed) {
    if (self->kind == 1) {
        PlayActorMotionSequence(self->character, previewMotionA);
        SetMotionSequenceSpeed(self->Part(&Character::playback), speed);
    }
}

extern "C" void PlayLowStaminaPreviewMotion(View* self, f32 speed) {
    if (self->kind == 1) {
        PlayActorMotionSequence(self->character, previewMotionB);
        SetMotionSequenceSpeed(self->Part(&Character::playback), speed);
    }
}

extern "C" bool IsPreviewMotionFinished(View* self) {
    switch (self->kind) {
    case 1:
        if (self->character) {
            return IsMotionSequenceComplete(&self->character->playback);
        }
        break;
    case 2:
    case 3:
        if (self->animal) {
            return IsMotionSequenceComplete(&self->animal->playback);
        }
        break;
    case 4:
        if (self->guest) {
            return IsMotionSequenceComplete(&self->guest->playback);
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
        CreateEffectOnJoint(manager, effect->kind, self->Part(&Character::render)->model, effect->joint,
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
    if (self->character) {
        self->character->Release();
        delete self->character;
        self->character = NULL;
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
    if (self->guest) {
        self->guest->Release();
        delete self->guest;
        if (self->id != 43) {
            ReleaseCatPalettes(self->id);
        }
        self->guest = NULL;
        self->Clear();
    }
    self->object->Initialize();
    self->id = 0;
    self->kind = 6;
    self->mode = 6;
    ReleasePreviewGround(self);
}

extern "C" s32 DrawModelPreview(View* self, u32 events) {
    if (self->kind != 6) {
        if (IsEmpty(self->object)) {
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
    DrawTask* draw = self->GetDrawTask();
    if (!draw->owner) {
        tasks->DrawQueue::Register(draw, 0x2001);
    }
    draw = &self->foreground;
    if (!draw->owner) {
        tasks->DrawQueue::Register(draw, 0xCF02);
    }
    draw = &self->backdrop;
    if (!draw->owner) {
        tasks->DrawQueue::Register(draw, 0xC603);
    }
    return 1;
}

extern "C" s32 UpdateModelPreviewPose(ViewUpdate* task, u32) {
    View* self = task->preview;
    bool visible = false;
    if (self->kind != 0 && self->kind != 6) {
        visible = true;
    }
    if (visible) {
        Vec position = origin;
        Render* render = self->Part(&Character::render);
        render->model->Pose()->SetEuler(57.29578f * self->angles.x, 57.29578f * self->angles.y,
                                        57.29578f * self->angles.z);
        render->model->Pose()->SetTranslation(position.x, position.y - self->height / 2.0f,
                                              position.z);
        f32 scale = self->scale;
        render->model->Pose()->SetScale(scale, scale, scale);
        render->model->Update();
        switch (self->kind) {
        case 1:
            ApplyCharacterFaceTextures(self->character->face, render->model, render->palette, render->overlay,
                        NULL);
            break;
        case 2:
        case 3:
            ApplyAnimalEyeTexture(self->animal->face, render->model, render->palette);
            break;
        case 4:
            ApplyCatFaceTextures(self->guest->face, render->model, render->palette, render->overlay);
            break;
        }
        if (self->updateRender) {
            RegisterActorShadowDraw(render);
        }
    }
    return 0;
}
} // namespace Preview
