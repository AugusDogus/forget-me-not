#include "dolphin/gx/GXTev.h"
#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/Memory.h"
#include "game/Message.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "sdk/particles.h"
#endif

struct HSD_CObj;
struct HSD_JObj;

#ifndef AWL_HOST
struct ParticleGenerator {
    ParticleGenerator* next;
    u32 kind;
    f32 random, count;
    HSD_JObj* joint;
    u16 lifetime;
};
#endif

struct ParticleHandle {
    ParticleGenerator* generator;
    bool infinite;
    union {
        Vec initialVelocity;
    };
};

struct ParticleBank {
    void* commands;
    void* textures;
    void* references;
    void* forms;
};

struct ParticleManager {
    ParticleBank banks[64];
    HSD_CObj* camera;
};

extern "C" {
void HSD_CObjSetEyePosition(HSD_CObj*, const Vec*);
void HSD_CObjSetInterest(HSD_CObj*, const Vec*);
void __assert(const char*, s32, const char*);
void ClearParticleBank(ParticleBank*);
BOOL SetCurrentHsdCamera(HSD_CObj*);
void EndCurrentHsdCamera();
void SetHsdCameraUpVector(HSD_CObj*, const Vec*);
HSD_CObj* AllocateHsdCamera();
void InterpretParticleCommands(u32);
void RunParticleGenerators(u32);
void DrawParticlePass(u32, u32);

bool IsParticleHandleFinished(const ParticleHandle* self) {
    ParticleGenerator* generator = self->generator;
    if (generator == NULL) {
        return true;
    }
    if (self->infinite == true) {
        return false;
    }
    return generator->lifetime == 0;
}

ParticleBank* ConstructParticleBank(ParticleBank* bank) {
    bank->commands = NULL;
    bank->textures = NULL;
    bank->references = NULL;
    bank->forms = NULL;
    return bank;
}

ParticleBank* DestroyParticleBank(ParticleBank* bank, s16 deleteFlag) {
    if (bank) {
        ClearParticleBank(bank);
        if (deleteFlag > 0) {
            operator delete(bank);
        }
    }
    return bank;
}

void ConfigureParticleCamera(ParticleManager* self, const Vec* eye, const Vec* interest,
                             const Vec* up) {
    if (self->camera == NULL) {
        self->camera = AllocateHsdCamera();
    }
    if (eye) {
        HSD_CObjSetEyePosition(self->camera, eye);
    }
    if (interest) {
        HSD_CObjSetInterest(self->camera, interest);
    }
    if (up) {
        SetHsdCameraUpVector(self->camera, up);
    }
}

void UpdateParticleSystem(ParticleManager*, u32 mask) {
    InterpretParticleCommands(mask);
    RunParticleGenerators(mask);
}

void DrawParticleSystem(ParticleManager* self, MtxPtr view, u32 mask) {
    HSD_CObj* camera = self->camera;
    if (camera == NULL) {
        __assert("cobj.h", 418, "cobj");
    }
#ifdef AWL_HOST
    AwlSetParticleView(camera, view);
#else
    Field<u32>(camera, 8) |= 0x80000002;
    PSMTXCopy(view, Field<Mtx>(camera, 0x54));
#endif
    if (!SetCurrentHsdCamera(self->camera)) {
        return;
    }
    for (u32 pass = 0; pass < 3; ++pass) {
        DrawParticlePass(mask, pass);
    }
    EndCurrentHsdCamera();
}

void* AllocateKernelArray(u32 size) {
    return operator new[](size, "CKernel.cpp", 41);
}

void FreeKernelArray(void* block) {
    operator delete[](block);
}
}

struct WindowTimer {
    u32 current;
    u32 end;
    u32 start;
    u32 duration;

    // The caller receives the clock sample before it is clamped.
    u32 Clamp() {
        u32 now = current;
        u32 minimum = start;
        if (now < minimum) {
            current = minimum;
        } else {
            u32 maximum = end;
            if (maximum < now) {
                current = maximum;
            }
        }
        return now;
    }
};

struct Agc;
enum WindowState { Opening, Closing, Open, Closed };

struct AgcWindow {
    virtual ~AgcWindow();
    virtual void Draw(Agc* atlas);

    f32 left, top, width, height, depth;
    GXColor color;
    u32 root;
    WindowState state;
    u8 alignment;
    bool visible;
    WindowTimer timer;
};

struct TextRenderer {
    virtual ~TextRenderer();
    Vec origin, position;
    f32 spacing;
    u32 color, outline, foreground;
    u32 column, count, line;
    f32 glyphWidth, glyphHeight;
};

struct MessageProbe : Message {
    s32 result;
};

struct MessageStep : Message {
    bool result;
    TextRenderer* layout;
};

#ifdef AWL_HOST
#include "game/ScriptState.h"
#else
struct ScriptInstruction;

struct ScriptState {
    virtual ~ScriptState();
    virtual s32 Execute(s32 operand) = 0;

    s32 running;
    const ScriptInstruction* code;
    u32 pc;
    u32 codeCount, stringCount;
    const u32* stringOffsets;
    const char* stringData;
    s32 stack[100];
    u8 depth;
    s32 shift;
    s32 vars[200];
    s32 base;
};

struct ScriptTask : ScriptState, Task {
    u32 priority;
    enum Status { Stopped, Running, Paused } status;
};
#endif

extern "C" {
void GXSetCullMode(GXCullMode);
u32 GetFrameClockMilliseconds();
u32 StartWindowTimer(WindowTimer*);
u32 FinishWindowTimer(WindowTimer*);
u32 GetMessageTokenArgument(const Message*, const u8*, s32);
bool LoadRiffScript(ScriptState*, const u8*);

s32 DisableDrawPassCulling() {
    GXSetCullMode(GX_CULL_NONE);
    return 0;
}

s32 RestoreDrawPassCulling() {
    GXSetCullMode(GX_CULL_BACK);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    return 0;
}

void BeginOpeningAgcWindow(AgcWindow* window) {
    window->state = Opening;
    StartWindowTimer(&window->timer);
}

void BeginClosingAgcWindow(AgcWindow* window) {
    window->state = Closing;
    StartWindowTimer(&window->timer);
}

void OpenAgcWindowImmediately(AgcWindow* window) {
    window->state = Open;
    FinishWindowTimer(&window->timer);
}

void CloseAgcWindowImmediately(AgcWindow* window) {
    window->state = Closed;
    FinishWindowTimer(&window->timer);
}

WindowTimer* InitializeWindowTimer(WindowTimer* timer, u32 duration) {
    timer->start = 0;
    timer->end = 0;
    timer->current = 0;
    timer->Clamp();
    timer->duration = duration;
    return timer;
}

u32 AdvanceWindowTimer(WindowTimer* timer) {
    if (timer->current != timer->end) {
        timer->current = GetFrameClockMilliseconds();
        return timer->Clamp();
    }
    return timer->current;
}

TextRenderer* AdvanceTextLineCounter(TextRenderer* layout) {
    ++layout->line;
    layout->column = 0;
    return layout;
}

TextRenderer* AdvanceTextLinePosition(TextRenderer* layout) {
    layout->position.x = layout->origin.x;
    layout->position.y += layout->glyphHeight + layout->spacing;
    return layout;
}

bool MarkMessageProbeEnd(MessageProbe* probe, const u8*) {
    probe->result = 1;
    return true;
}

bool MarkMessageProbeLineBreak(MessageProbe* probe, const u8*) {
    probe->result = 2;
    return true;
}

bool SetMessageTextBlack(MessageStep* step, const u8*) {
    step->layout->foreground = 0x000000FF;
    return false;
}

bool SetMessageTextBlue(MessageStep* step, const u8*) {
    step->layout->foreground = 0x0000FFFF;
    return false;
}

bool SetMessageTextGreen(MessageStep* step, const u8*) {
    step->layout->foreground = 0x00FF00FF;
    return false;
}

bool SetMessageTextRed(MessageStep* step, const u8*) {
    step->layout->foreground = 0xFF0000FF;
    return false;
}

bool SetMessageTextWhite(MessageStep* step, const u8*) {
    step->layout->foreground = 0xFFFFFFFF;
    return false;
}

bool SetMessageTextDarkYellow(MessageStep* step, const u8*) {
    step->layout->foreground = 0x1F1F00FF;
    return false;
}

bool SetMessageTextColorFromToken(MessageStep* step, const u8* token) {
    step->layout->foreground = GetMessageTokenArgument(step, token, 0);
    return false;
}

bool RestoreMessageTextColor(MessageStep* step, const u8*) {
    TextRenderer* layout = step->layout;
    layout->foreground = layout->color;
    return false;
}

bool LoadScriptTask(ScriptTask* task, const u8* data, u32 priority) {
    task->priority = priority;
    return LoadRiffScript(task, data);
}

void PauseScriptTask(ScriptTask* task) {
    if (task->status == ScriptTask::Running) {
        task->status = ScriptTask::Paused;
    }
}
}
