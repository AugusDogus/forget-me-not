#pragma once

// Allocate each object in the translation unit that defines its full layout.
// The console main used opaque storage sized for the original 32-bit classes.
struct Task;
struct SoundManager;
extern "C" {
void AwlCreateSoundListener(const char*, int);
void AwlCreateParticleManager(const char*, int);
SoundManager* AwlCreateSoundManager(const char*, int);
void AwlCreateText(const char*, int, int load);
void AwlCreateFileUpdater(const char*, int);
void AwlCreateWindowAtlas(const char*, int);
void AwlCreateDialogTask(const char*, int);
void AwlCreateEraseManager(const char*, int);
void AwlCreateOcclusionManager(const char*, int);
void AwlCreateFieldManager(const char*, int);
void AwlCreateCropField(const char*, int);
void AwlCreateIconManager(const char*, int);
void AwlDestroyIconManager();
Task* AwlCreateWildPlantManager(const char*, int);
void AwlDestroyWildPlantManager();
Task* AwlCreateTaskQueues(const char*, int);
void* AwlGetSoundArchives(void*);
void* AwlGetSoundStudio(void*);
void AwlObserveFrame(unsigned events);
}
