#pragma once

#include "dolphin/types.h"

struct EffectManager;
struct MapItemObjectManager;
struct Scene;
struct Task;

// Allocate each scene object in the source file that owns its native layout.
Scene* AwlCreateWorldScene(u32 events);
Task* AwlCreateWorldPlayer();
Task* AwlCreateShortcutMenu();
Task* AwlCreateWorldTimer();
Task* AwlCreateFishingManager();
bool AwlFishingManagerEnabled();
EffectManager* AwlCreateWorldEffects();
void AwlDestroyWorldEffects(EffectManager*);
MapItemObjectManager* AwlCreateWorldItems();
void AwlDestroyWorldItems(MapItemObjectManager*);
