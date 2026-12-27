#include "game/FileManager.h"
#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/Agc.h"
#include "game/Gpl.h"
#include "game/TextureBlocks.h"
#ifdef AWL_HOST
#include "game/Memory.h"
#include "sdk/particles.h"
#endif

static inline void Swap(void*& left, void*& right) {
    void* previous = left;
    left = right;
    right = previous;
}

struct ParticleBankHeader {
    u16 type;
    u16 index;
};

struct ParticleBank;

struct ParticleFile {
    const char* extension;
    void* ParticleBank::* slot;
};

extern "C" {
extern const ParticleFile lbl_8026AB24[3];
u32 strlen(const char*);
char* strcpy(char*, const char*);
int sprintf(char*, const char*, ...);
void InitializeParticleDataBank(s32 bank, void* commands, void* textures, void* references, void* forms);
}

struct ParticleBank {
    void* commands;
    void* textures;
    void* references;
    void* forms;

    ParticleBank() : commands(NULL), textures(NULL), references(NULL), forms(NULL) {}

    ~ParticleBank() {
        Clear();
    }

    void Exchange(ParticleBank& previous) {
        Swap(previous.commands, commands);
        Swap(previous.textures, textures);
        Swap(previous.references, references);
        Swap(previous.forms, forms);
    }

#ifdef AWL_HOST
    bool Read(const char* name, u32 sizes[3]) {
#else
    bool Read(const char* name) {
#endif
        FileManager* files = gFiles;
        char path[112];
        Clear();
        u32 prefix = strlen(name) + 1;
        sprintf(path, "%s.", name);
        bool found;
        for (u32 i = 0; i < 3; ++i) {
            const ParticleFile& file = lbl_8026AB24[i];
            strcpy(path + prefix, file.extension);
            if (files->Exists(path)) {
                void*& data = this->*file.slot;
                data = files->Load(path);
#ifdef AWL_HOST
                sizes[i] = files->Size(path);
#endif
                found = true;
            } else {
                found = false;
            }
        }
        // Only the last extension (.ref) controls the result.
        return found;
    }

    s32 Index() const {
        return static_cast<ParticleBankHeader*>(commands)->index;
    }

    void Clear();
};

void ParticleBank::Clear() {
    for (u32 i = 0; i < 3; ++i) {
        void*& file = this->*lbl_8026AB24[i].slot;
        gFiles->Release(file);
        file = NULL;
    }
}

extern "C" s32 LoadParticleBank(ParticleBank* banks, const char* name) {
    ParticleBank bank;
#ifdef AWL_HOST
    u32 sizes[3] = {};
    if (!bank.Read(name, sizes)) return -1;
    s32 index = AwlLoadParticleBank(bank.commands, bank.textures, bank.references, sizes);
#else
    if (!bank.Read(name)) {
        return -1;
    }
    s32 index = bank.Index();
    InitializeParticleDataBank(index, bank.commands, bank.textures, bank.references, bank.forms);
#endif
    bank.Exchange(banks[index]);
    return index;
}

struct ParticleManager;
struct ParticleGenerator;

#ifdef AWL_HOST
typedef HSD_Particle Particle;
#else
struct Particle {
    u8 state[0x94];
    f32 parameter;
    s32 (*callback)(Particle*);
};
#endif

typedef s32 (*ParticleCallback)(Particle*);
typedef ParticleGenerator* (*StartGenerator)(s32, s32, s32, void*);

static const Vec eye = {0.0f, 20.0f, 200.0f};
static const Vec interest = {0.0f, 0.0f, 0.0f};
static const Vec up = {0.0f, 1.0f, 0.0f};

extern "C" {
extern ParticleManager* gParticleManager;
void psInit(s32 count);
void InitializeParticleGenerators(s32 count);
s32 InitializeParticleTransformPool(s32 count, s32 size);
ParticleGenerator* hsd_8039F6CC(s32 link, s32 bank, s32 id, void* joint);
ParticleGenerator* StartJointParticleGenerator(s32 link, s32 bank, s32 id, void* joint);
void psSetTargetJObj(void* joint, s32 index);
void SetJointDisplayParticleCallback(StartGenerator callback);
void SetJointAnimationParticleCallback(StartGenerator callback);
void SetJointParticleTargetCallback(void (*callback)(void*, s32));
void ConfigureParticleCamera(void* manager, const Vec* eye, const Vec* interest, const Vec* up);
void SetParticleBillboardCamera(void* camera);
void SetParticleCallbackTable(ParticleCallback* callbacks);
}

struct ParticleManager : Singleton<ParticleManager, &gParticleManager> {
    ParticleBank banks[64];
    void* camera;
    ParticleCallback callbacks[256];

    ParticleManager();
};

ParticleManager::ParticleManager() : Singleton<ParticleManager, &gParticleManager>(this) {
#ifdef AWL_HOST
    camera = NULL;
#endif
    psInit(1500);
    InitializeParticleGenerators(16);
    InitializeParticleTransformPool(8, 0x74);
    SetJointDisplayParticleCallback(hsd_8039F6CC);
    SetJointAnimationParticleCallback(StartJointParticleGenerator);
    SetJointParticleTargetCallback(psSetTargetJObj);
    ConfigureParticleCamera(this, &eye, &interest, &up);
    SetParticleBillboardCamera(camera);
    for (u32 i = 0; i < 256; ++i) {
        callbacks[i] = NULL;
    }
    SetParticleCallbackTable(callbacks);
}

#ifdef AWL_HOST
extern "C" void AwlCreateParticleManager(const char* file, int line) {
    new (file, line) ParticleManager;
}

extern "C" void AwlClearParticleBank(s32 index) {
    if (index < 0 || index >= 64) return;
    AwlUnloadParticleBank(index);
    gParticleManager->banks[index].Clear();
}
#endif

extern "C" s32 SetParticleCallback(Particle* particle, u8 index, f32 parameter) {
    ParticleCallback* callbacks = gParticleManager->callbacks;
#ifdef AWL_HOST
    AwlSetParticleCallback(particle, parameter, callbacks[index]);
#else
    particle->parameter = parameter;
    particle->callback = callbacks[index];
#endif
    return 0;
}

struct ParticleCallbacks {
    ParticleCallback create;
    ParticleCallback destroy;
    s32 (*setParameter)(Particle*, u8, f32);
};

extern "C" {
extern const char lbl_80348998[];
extern const char lbl_8034899C[];
extern const char lbl_803489A0[];

__declspec(section ".rodata") const ParticleFile lbl_8026AB24[3] = {
    {lbl_80348998, &ParticleBank::commands},
    {lbl_8034899C, &ParticleBank::textures},
    {lbl_803489A0, &ParticleBank::references},
};

extern const ParticleCallbacks particleCallbacks = {NULL, NULL, SetParticleCallback};
}

#ifdef AWL_HOST
#include "game/AgcWindow.h"

#else
struct AgcWindow;

struct WindowTimer {
    u32 current;
    u32 end;
    u32 start;
    u32 duration;
};

enum WindowState { Opening, Closing, Open, Closed };

static inline WindowTimer& Timer(AgcWindow* window) {
    return Field<WindowTimer>(window, 0x28);
}

static inline bool Finished(const void* window) {
    return Field<u32>(window, 0x28) == Field<u32>(window, 0x2C);
}
#endif

extern "C" {
u32 AdvanceWindowTimer(void* timer);
u32 FinishWindowTimer(void* timer);
f32 GetWindowAnimationProgress(void* timer);

#ifdef AWL_HOST
void UpdateAgcWindowTransition(AgcWindow* window) {
    AdvanceWindowTimer(&window->timer);
    WindowState& state = window->state;
    if ((state == Opening || state == Closing) && window->timer.current == window->timer.end) {
        state = state == Opening ? Open : Closed;
        FinishWindowTimer(&window->timer);
    }
}

void ComputeAgcWindowBounds(AgcWindow* window, f32* x, f32* y, f32* width, f32* height) {
    WindowState state = window->state;
    bool opening = state == Opening || state == Open;
    f32 scale = opening ? GetWindowAnimationProgress(&window->timer) : 1.0f - GetWindowAnimationProgress(&window->timer);

    const f32& left = window->left;
    const f32& top = window->top;
    const f32& w = window->width;
    const f32& h = window->height;
    switch (window->alignment & 0x30) {
#else
void UpdateAgcWindowTransition(u8* window) {
    AdvanceWindowTimer(window + 0x28);
    WindowState& state = Field<WindowState>(window, 0x20);
    switch (state) {
    case Opening:
        if (Finished(window)) {
            state = Open;
            FinishWindowTimer(window + 0x28);
        }
        break;
    case Closing:
        if (Finished(window)) {
            state = Closed;
            FinishWindowTimer(window + 0x28);
        }
        break;
    }
}

void ComputeAgcWindowBounds(AgcWindow* window, f32* x, f32* y, f32* width, f32* height) {
    WindowState state = Field<WindowState>(window, 0x20);
    bool opening = state == Opening || state == Open;
    f32 scale = opening ? GetWindowAnimationProgress(&Timer(window)) : 1.0f - GetWindowAnimationProgress(&Timer(window));

    const f32& left = Field<f32>(window, 4);
    const f32& top = Field<f32>(window, 8);
    const f32& w = Field<f32>(window, 0xC);
    const f32& h = Field<f32>(window, 0x10);
    switch (Field<u8>(window, 0x24) & 0x30) {
#endif
    case 0x10:
        *y = top;
        *height = h * scale;
        break;
    case 0x20:
        *height = h * scale;
        *y = top + h - *height;
        break;
    case 0x30: {
        f32 half = h / 2.0f;
        f32 extent = half * scale;
        *y = half + top - extent;
        *height = 2.0f * extent;
        break;
    }
    default:
        *y = top;
        *height = h;
        break;
    }

#ifdef AWL_HOST
    switch (window->alignment & 3) {
#else
    switch (Field<u8>(window, 0x24) & 3) {
#endif
    case 1:
        *x = left;
        *width = w * scale;
        break;
    case 2:
        *width = w * scale;
        *x = left + w - *width;
        break;
    case 3: {
        f32 half = w / 2.0f;
        f32 extent = half * scale;
        *x = half + left - extent;
        *width = 2.0f * extent;
        break;
    }
    default:
        *x = left;
        *width = w;
        break;
    }
}
}

char windowLayoutFile[] = "window.agc";
char windowTextureFile[] = "window.tpl";

struct WindowAtlas;
extern WindowAtlas* gWindowAtlas;

struct WindowAtlas : Singleton<WindowAtlas, &gWindowAtlas>, Agc {
    AgcHeader* data;
    TexturePalette* palette;

    virtual ~WindowAtlas();
};

WindowAtlas::~WindowAtlas() {
    gFiles->Release(data);
    CloseTexturePalette(&palette);
}
