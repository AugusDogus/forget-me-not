#include "game/ConsoleItem.h"
#include "game/Screen.h"
#include "dolphin/gx/GXPixel.h"

struct SetClearColor {
    virtual ~SetClearColor();
    GXColor color;
};

template <class T> struct MenuDraw : DrawTask {
    T* target;
};

struct ShadowManager;
struct SoundStudio;
struct SoundArchives;
struct SoundControl;

struct SoundManager : Task {
    SoundStudio* studio;
    SoundArchives* archives;
    SoundControl* voices;
};

struct SequenceVoice : ListNode<SequenceVoice> {
    u16 group;
    u16 sequence;
    u32 id;
};

extern "C" {
void ApplyConsoleItemPosition(ConsoleItem*, const Point*);
s32 PlaySoundSequence(SoundManager*, u16, u8, u32*);
void InitializeShadowManager(ShadowManager*, bool);
void BeginAgcDrawPass();
void EndAgcDrawPass();
void SetMusicAndEffectsVolume(SoundStudio*, s32, s32);
s32 PushSoundArchiveGroup(SoundArchives*, u16, void*);
SequenceVoice* FindNextSongSequence(SoundControl*, u16, SequenceVoice*);
extern Screen* gScreenAlias;
extern ShadowManager* gShadowManager;
extern SoundManager* gSoundManager;
extern s32 menuSoundGroupCount;
void sndSeqVolume(u8, u16, u32, u8);

ConsoleIcon* GetConsoleIconPosition(ConsoleIcon* icon, Point* position) {
    position->x = icon->group.position.x;
    position->y = icon->group.position.y;
    return icon;
}

s32 ApplyMenuClearColor(MenuDraw<SetClearColor>* task) {
    const GXColor& color = task->target->color;
    gScreenAlias->SetClearColor(color.r, color.g, color.b, color.a);
    return 0;
}

s32 EnableMenuAlphaBlending() {
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    return 0;
}

s32 SetMenuDepthAlways() {
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
    return 0;
}

s32 SetMenuDepthLessEqual() {
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    return 0;
}

s32 BeginMenuAgcPass() {
    BeginAgcDrawPass();
    return 0;
}

s32 EndMenuAgcPass() {
    EndAgcDrawPass();
    return 0;
}

void InitializeMenuShadows() {
    InitializeShadowManager(gShadowManager, false);
}

void ResetMenuAudio() {
    menuSoundGroupCount = 0;
    SetMusicAndEffectsVolume(gSoundManager->studio, 127, 0);
}

s32 PushMenuSoundGroup(u16 group) {
    ++menuSoundGroupCount;
    return PushSoundArchiveGroup(gSoundManager->archives, group, NULL);
}

void PlayMenuSequence(SoundManager* sound, u16 sequence) {
    PlaySoundSequence(sound, sequence, 127, 0);
    SequenceVoice* voice = FindNextSongSequence(sound->voices, sequence, NULL);
#ifdef AWL_HOST
    if (!voice) return;
#endif
    sndSeqVolume(127, 0, voice->id, 0);
}

void FadeOutMenuSequence(SoundManager* sound, u16 sequence, u16 duration) {
    SequenceVoice* voice = FindNextSongSequence(sound->voices, sequence, NULL);
#ifdef AWL_HOST
    // Unavailable voices are already reclaimed on the next sound task update.
    if (!voice) return;
#endif
    sndSeqVolume(0, duration, voice->id, 1);
}

void SetConsoleItemTarget(ConsoleItem* item, Point* point) {
    ApplyConsoleItemPosition(item, point);
    item->target.x = point->x;
    item->target.y = point->y;
}

void SetConsoleItemPosition(ConsoleItem* item, Point* point) {
    if (item->flags & 1) {
        item->target.x = point->x;
        item->target.y = point->y;
        item->remaining.x = item->target.x - item->position.x;
        item->remaining.y = item->target.y - item->position.y;
        return;
    }
    ApplyConsoleItemPosition(item, point);
}

ConsoleItem* GetConsoleItemTarget(ConsoleItem* item, Point* point) {
    if (item->flags & 1) {
        point->x = item->target.x;
        point->y = item->target.y;
        return item;
    }
    point->x = item->position.x;
    point->y = item->position.y;
    return item;
}

ConsoleItem* SetConsoleItemRotation(ConsoleItem* item, Vec* rotation) {
    item->rotation.x = rotation->x;
    item->rotation.y = rotation->y;
    item->rotation.z = rotation->z;
    return item;
}
}
