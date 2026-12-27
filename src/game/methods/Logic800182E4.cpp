#include "game/Field.h"
#include "game/FileBuffer.h"
#include "game/Virtual.h"

extern "C" {
void ClearParticleBank(void*);
void KillAllParticles();
void KillAllParticleGenerators();
extern FileBuffer* mapParticleFile;
extern Polymorphic<0x14>* mapParticleTable;
extern u8* gParticleManager;

void ReleaseMapParticles(void* self) {
    KillAllParticles();
    KillAllParticleGenerators();
    ClearParticleBank(gParticleManager + Field<s32>(self, 0x4C) * 0x10);
    delete mapParticleTable;
    mapParticleTable = NULL;
    delete Field<Polymorphic<4>*>(self, 0x50);
    Field<Polymorphic<4>*>(self, 0x50) = NULL;
    delete mapParticleFile;
    mapParticleFile = NULL;
}
}
