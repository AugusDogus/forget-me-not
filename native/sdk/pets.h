#pragma once

#include "game/PetSave.h"

struct ActorModel;
struct PetController;

PetController*& AwlActivePet();
PetSave& AwlTemporaryPet(u8 index);
GameTime& AwlPetLastUpdate();
ActorModel* AwlGetCarriedPetModel();
void AwlSetCarriedPetModel(ActorModel* model);
void AwlSetPetFeeding(bool value);
void AwlSetPetLocation(s32 id, s32 room, const Vec& position, const Vec& heading);
