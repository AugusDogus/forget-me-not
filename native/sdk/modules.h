#pragma once

#include "dolphin/types.h"
#include "game/Module.h"

struct CameraPreset;
struct GplResource;
struct OrbitView;
struct Task;

// The executable owns one descriptor while the scene is live. Each image
// gets its original data, zero-initialized BSS and independent REL entry points.
struct SceneModule {
    explicit SceneModule(const char* path) : name(path), handle(NULL), prolog(NULL), epilog(NULL) {}

    const char* name;
    void* handle;
    ModuleCallback prolog;
    ModuleCallback epilog;
};

extern "C" {
BOOL OSLink(SceneModule* module, void* bss);
BOOL OSUnlink(SceneModule* module);

// The declaring translation units know the native sizes of these scene objects.
Task* AwlCreateFieldView(const char* source, int line, CameraPreset* preset);
const OrbitView* AwlFieldOrbitView();
Task* AwlCreatePanView(const char* source, int line);
Task* AwlCreateSkyTask(const char* source, int line);
void AwlCreateRuntimeState(const char* source, int line, s32 mode);
void AwlDestroyRuntimeState();
s32 AwlCardChannel();
s32 AwlCardSlot();
void AwlRememberCardSelection(s32 channel, s32 slot);
Task* AwlCreateRoomActor38();
Task* AwlCreateRoomActor39();
Task* AwlCreateRoomCharacter(s32 actor, s32 objectId);
Task* AwlCreateRoomChapterTask(u32 chapter);
void AwlClearRoomChapterTask(Task* task);
Task* AwlCreateRoomTelevision(GplResource* model);
}
