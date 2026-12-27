#ifndef GAME_INGREDIENTS_H
#define GAME_INGREDIENTS_H

#include "dolphin/types.h"

// Recipes compare these IDs to collapse quality grades of the same ingredient.
enum { NoIngredient = 116 };
s32 IngredientId(s32 item);

bool IsMilk(s32 item);
bool IsEgg(s32 item);
bool IsTomato(s32 item);
bool IsHybridVegetable(s32 item);
bool IsRootVegetable(s32 item);
bool IsHybridRoot(s32 item);
bool IsFruit(s32 item);
bool IsHybridFruit(s32 item);
bool IsFish(s32 item);
bool IsButter(s32 item);
bool IsCheese(s32 item);
bool IsWildHerb(s32 item);
bool IsMushroom(s32 item);
bool IsSpice(s32 item);
bool IsAnimalSupply(s32 item);
bool IsFarmTool(s32 item);
bool IsDish(s32 item);

#endif
