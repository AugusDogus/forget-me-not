#include "game/PlayerFields.h"
#include "game/FieldActor.h"
#include "game/FrameEvents.h"
#include "game/Rucksack.h"
#include "game/Scene.h"
#include "game/State.h"
#ifdef AWL_HOST
#include "game/PlayerStateEvent.h"
#include "game/Shortcut.h"
#endif

struct SoundManager;

struct MilkYield {
    s32 item;
    u32 count;
};

extern "C" {
void ChangePlayerState(void*, s32);
s32 AdvancePlayerState(void*);
bool ChangeRucksackItem(Rucksack*, s32, s32, s32);
#ifdef AWL_HOST
void CloseShortcutMenu(Shortcut*);
#else
void CloseShortcutMenu(Task*);
#endif
s32 PlaySoundEffect(SoundManager*, s32, s32);
void RequestSceneChange(SceneController*, int, bool);
extern const ItemInfo itemTableBytes[];
extern u32 padCopyStatus[];
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern SoundManager* gSoundManager;
extern SceneController* gSceneController;
extern GameClock* gClockAlias;

static inline void ReleasePlayerShortcutMenu(void* self) {
#ifdef AWL_HOST
    Shortcut* menu = static_cast<Shortcut*>(Player(self).task);
    CloseShortcutMenu(menu);
    delete menu;
    Player(self).task = NULL;
#else
    CloseShortcutMenu(Field<Task*>(self, 0x1358));
    delete Field<Task*>(self, 0x1358);
    Field<Task*>(self, 0x1358) = NULL;
#endif
}

void HandlePlayerShortcutMenuInput(void* self) {
    if (padCopyStatus[2] & 0x1000) {
        ReleasePlayerShortcutMenu(self);
        RequestSceneChange(gSceneController, 0x11, false);
        return;
    }
    if (padCopyStatus[2] & 0x100) {
#ifdef AWL_HOST
        s32 item = static_cast<Shortcut*>(Player(self).task)->items[0].item;
#else
        s32 item = Field<s32>(Field<Task*>(self, 0x1358), 0x93C);
#endif
        if (item != NoItem) {
            PlaySoundEffect(gSoundManager, 3, 0);
            ReleasePlayerShortcutMenu(self);
#ifdef AWL_HOST
            Player(self).status->item = item;
            Player(self).rucksack->Change(item, -1);
#else
            Field<s32>(Field<void*>(self, 0x135C), 0x144) = item;
            ChangeRucksackItem(&Field<Rucksack>(gSaveGame, 0x50), item, -1, -1);
#endif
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
        PLAYER_FIELD(self, callPending, u8, 0x14C8) = 0;
    }
    return self;
}

#ifdef AWL_HOST
s32 HandlePlayerMilkYield(void* self, PlayerStateEvent* event) {
    if (PLAYER_EVENT_SENDER(event) == Player(self).id) {
#else
s32 HandlePlayerMilkYield(void* self, StateEvent* event) {
    if (Field<s32>(event, 0) == Field<ActorId*>(self, 0x14)->id) {
#endif
        return 3;
    }
    if (event->kind == 0x1C) {
#ifdef AWL_HOST
        const MilkYield* milk = reinterpret_cast<const MilkYield*>(event->data);
        s32 held = Player(self).status->item;
#else
        const MilkYield* milk = Field<const MilkYield*>(event, 8);
#endif
        PLAYER_FIELD(self, milkItem, s32, 0x14A4) = milk->item;
        PLAYER_FIELD(self, milkCount, u32, 0x14A8) = milk->count;
#ifndef AWL_HOST
        s32 held = Field<s32>(Field<void*>(self, 0x135C), 0x144);
#endif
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
