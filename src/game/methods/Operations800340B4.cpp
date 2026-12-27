#include "game/Field.h"
#include "game/FieldActor.h"
#include "game/FrameEvents.h"
#include "game/Rucksack.h"
#include "game/Scene.h"
#include "game/State.h"

struct SoundManager;

struct MilkYield {
    s32 item;
    u32 count;
};

extern "C" {
void ChangePlayerState(void*, s32);
s32 AdvancePlayerState(void*);
bool ChangeRucksackItem(Rucksack*, s32, s32, s32);
void CloseShortcutMenu(Task*);
s32 PlaySoundEffect(SoundManager*, s32, s32);
void RequestSceneChange(SceneController*, int, bool);
extern const ItemInfo itemTableBytes[];
extern u32 padCopyStatus[];
extern void* gSaveGame;
extern SoundManager* gSoundManager;
extern SceneController* gSceneController;
extern GameClock* gClockAlias;

static inline void ReleasePlayerShortcutMenu(void* self) {
    CloseShortcutMenu(Field<Task*>(self, 0x1358));
    delete Field<Task*>(self, 0x1358);
    Field<Task*>(self, 0x1358) = NULL;
}

void HandlePlayerShortcutMenuInput(void* self) {
    if (padCopyStatus[2] & 0x1000) {
        ReleasePlayerShortcutMenu(self);
        RequestSceneChange(gSceneController, 0x11, false);
        return;
    }
    if (padCopyStatus[2] & 0x100) {
        s32 item = Field<s32>(Field<Task*>(self, 0x1358), 0x93C);
        if (item != NoItem) {
            PlaySoundEffect(gSoundManager, 3, 0);
            ReleasePlayerShortcutMenu(self);
            Field<s32>(Field<void*>(self, 0x135C), 0x144) = item;
            ChangeRucksackItem(&Field<Rucksack>(gSaveGame, 0x50), item, -1, -1);
            gClockAlias->running = true;
            ChangePlayerState(self, 8);
        }
    } else if (padCopyStatus[2] & 0x200) {
        PlaySoundEffect(gSoundManager, 2, 0);
        ReleasePlayerShortcutMenu(self);
        gClockAlias->running = true;
        ChangePlayerState(self, 1);
    }
}

void* SelectHorseForAnimalCall(void* self) {
    if (padCopyStatus[2] & 0x02000000) {
        Field<u8>(self, 0x14C8) = 0;
    }
    return self;
}

s32 HandlePlayerMilkYield(void* self, StateEvent* event) {
    if (Field<s32>(event, 0) == Field<ActorId*>(self, 0x14)->id) {
        return 3;
    }
    if (event->kind == 0x1C) {
        const MilkYield* milk = Field<const MilkYield*>(event, 8);
        Field<s32>(self, 0x14A4) = milk->item;
        Field<u32>(self, 0x14A8) = milk->count;
        s32 held = Field<s32>(Field<void*>(self, 0x135C), 0x144);
        if (int(itemTableBytes[held].category) == 5) {
            PlaySoundEffect(gSoundManager, 0x119, 0);
        } else {
            PlaySoundEffect(gSoundManager, 0x118, 0);
        }
        AdvancePlayerState(self);
        return 0;
    }
    return 3;
}
}
