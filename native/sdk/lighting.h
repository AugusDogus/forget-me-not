#pragma once

struct Task;
struct CameraPreset;

extern "C" Task* AwlCreateLightingTask(const char* file, int line, const char* lights,
                                       const char* ambient, const char* fog);
extern "C" void AwlReleaseLightingTask(Task* task);
extern "C" const CameraPreset* AwlFieldViewSettings();
