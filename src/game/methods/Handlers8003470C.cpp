#include "game/Field.h"
#include "game/FishingSession.h"
#include "game/ScreenFade.h"
#include "game/states/ObjectSyosakuState.h"

struct PlayerStatus;
struct SoundManager;
struct SoundVoice;
struct SoundSystem {
    u8 data[0x54];
    SoundManager* manager;
};

extern "C" {
s32 ChangePlayerState(ObjectSyosakuState*, s32);
s32 AdvancePlayerState(ObjectSyosakuState*);
void ClearPlayerStaminaWarnings(PlayerStatus*);
s32 IsPlayerStaminaBelow30(PlayerStatus*);
void ClearFishingData(FishingData*);
bool IsScreenFading(const ScreenFade*);
u8 ReleaseSoundEffectVoice(SoundVoice*);
SoundVoice* FindNextSoundEffectVoice(SoundManager*, u16, SoundVoice*);
extern void* gRuntimeState;
extern ScreenFade* gScreenEffectsAlias;
extern SoundSystem* gSoundManager;

void FinishPlayerStaminaRest(ObjectSyosakuState* self) {
    u8 lowStamina = IsPlayerStaminaBelow30(Field<PlayerStatus*>(self, 0x135C));
    if (!lowStamina) {
        ClearPlayerStaminaWarnings(Field<PlayerStatus*>(self, 0x135C));
        SoundVoice* voice = FindNextSoundEffectVoice(gSoundManager->manager, 0xFD, NULL);
        if (voice) {
            ReleaseSoundEffectVoice(voice);
        }
        Field<u8>(Field<PlayerStatus*>(self, 0x135C), 0x16C) = 0;
        ChangePlayerState(self, 0);
        if (Field<bool>(gRuntimeState, 0x3F1)) {
            ClearFishingData(&Field<FishingData>(gRuntimeState, 0x50));
        }
    }
}

void AdvanceAfterAnimalCallFade(ObjectSyosakuState* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        AdvancePlayerState(self);
    }
}
}
