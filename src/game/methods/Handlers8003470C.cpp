#include "game/PlayerFields.h"
#include "game/FishingSession.h"
#include "game/ScreenFade.h"
#include "game/states/ObjectSyosakuState.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#else
struct PlayerStatus;
struct SoundManager;
struct SoundVoice;
struct SoundSystem {
    u8 data[0x54];
    SoundManager* voices;
};
#endif

extern "C" {
s32 ChangePlayerState(ObjectSyosakuState*, s32);
s32 AdvancePlayerState(ObjectSyosakuState*);
void ClearPlayerStaminaWarnings(PlayerStatus*);
s32 IsPlayerStaminaBelow30(PlayerStatus*);
void ClearFishingData(FishingData*);
bool IsScreenFading(const ScreenFade*);
#ifndef AWL_HOST
u8 ReleaseSoundEffectVoice(SoundVoice*);
SoundVoice* FindNextSoundEffectVoice(SoundManager*, u16, SoundVoice*);
extern void* gRuntimeState;
extern SoundSystem* gSoundManager;
#endif
extern ScreenFade* gScreenEffectsAlias;

void FinishPlayerStaminaRest(ObjectSyosakuState* self) {
    u8 lowStamina = IsPlayerStaminaBelow30(PLAYER_FIELD(self, status, PlayerStatus*, 0x135C));
    if (!lowStamina) {
        ClearPlayerStaminaWarnings(PLAYER_FIELD(self, status, PlayerStatus*, 0x135C));
        SoundVoice* voice = FindNextSoundEffectVoice(gSoundManager->voices, 0xFD, NULL);
        if (voice) {
            ReleaseSoundEffectVoice(voice);
        }
#ifdef AWL_HOST
        Player(self).status->staminaResting = false;
        ChangePlayerState(self, 0);
        if (AwlFishingActive()) {
            ClearFishingData(&AwlFishingData());
        }
#else
        Field<u8>(Field<PlayerStatus*>(self, 0x135C), 0x16C) = 0;
        ChangePlayerState(self, 0);
        if (Field<bool>(gRuntimeState, 0x3F1)) {
            ClearFishingData(&Field<FishingData>(gRuntimeState, 0x50));
        }
#endif
    }
}

void AdvanceAfterAnimalCallFade(ObjectSyosakuState* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        AdvancePlayerState(self);
    }
}
}
