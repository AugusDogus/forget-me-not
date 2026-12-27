#include "game/ChildStats.h"
#include "game/Field.h"
#include "game/PathBlocks.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/Task.h"

struct GplInstance;
struct RingBuffer;
struct MotionSequence;
struct ResidentLink;

struct ResidentActionTimer {
    u32 elapsed, limit;
};

struct HeldItem {
    s32* vtable;
    s32 actor;
    s32 item;
    GplInstance* instance;
};

#ifndef AWL_HOST
struct ResidentTrack {
    void* sequence;
    u32 field04;
    f32 time;
    f32 rate;
};

struct ResidentFeatures {
    u32 field00[2];
    s32 index;
    void* animation;
    s32 variant;
    ResidentTrack eyes, mouth;
    bool enabled;
};

struct ResidentRenderFlags {
    bool locked, submit, testOcclusion, alternateDraw;
};

struct CharacterModelSlot {
    s32* vtable;
    s32 id, variant;
    bool active;
    u8 resources[0x28];
    DrawTask draw;
};
#endif

extern "C" {
s32 GetItemModelSize();
void ConstructTaskQueueItem(ResidentLink*);
void FreeArrayBlock(void*);
void* PlacementNew(u32 size, void* storage);
void InitializeRingBuffer(RingBuffer*, u8** slots, u32 capacity, u32 stride, u8* storage);
void ReleaseRingBufferStorage(RingBuffer*);
void ConstructMotionSequence(MotionSequence*);
extern s32 lbl_802979A4[];
extern s32 lbl_802979B8[];
extern s32 lbl_802A92C0[];
extern s32 lbl_802A9AC4[];
extern s32 lbl_802A9B70[];
extern s32 lbl_802AABA0[];
extern s32 lbl_802AAC88[];
extern s32 lbl_802C6278[];
extern RingBuffer lbl_802F320C;
extern RingBuffer lbl_802F323C;

#ifndef AWL_HOST
ResidentAction* ConstructEmptyResidentAction(void* storage, Resident* resident) {
    ResidentAction* action = static_cast<ResidentAction*>(PlacementNew(sizeof(ResidentAction), storage));
    if (action != NULL) {
        s32*& vtable = Field<s32*>(action, 4);
        vtable = lbl_802A9AC4;
        action->type = 0;
        action->resident = resident;
        vtable = lbl_802A92C0;
    }
    return action;
}
#endif

ArrayBlock* DestroyArrayBlock(ArrayBlock* block, s16 release) {
    if (block != NULL) {
        Field<s32*>(block, 0) = lbl_802A9B70;
        if (release > 0) {
            FreeArrayBlock(block);
        }
    }
    return block;
}

ResidentSave* TickResidentActionTimer(ResidentSave* save) {
#ifdef AWL_HOST
    save->elapsed = save->elapsed < save->duration ? save->elapsed + 1 : save->duration;
#else
    ResidentActionTimer& timer = Field<ResidentActionTimer>(save, 0x18);
    ++timer.elapsed;
    if (timer.elapsed > timer.limit) {
        timer.elapsed = timer.limit;
    }
#endif
    return save;
}

u32 GetChildSkillInterestLimit(const ChildStats*, s32 skill) {
    return childSkillLimits[GetChildSkillLimitTier()][skill].interest;
}

HeldItem* ConstructResidentHeldItemSlot(HeldItem* slot) {
    slot->vtable = lbl_802AABA0;
    slot->actor = -1;
    slot->item = 0;
    slot->instance = NULL;
    return slot;
}

#ifndef AWL_HOST
CharacterModelSlot* ConstructCharacterModelSlot(CharacterModelSlot* slot) {
    slot->vtable = lbl_802AAC88;
    DrawTask& draw = slot->draw;
    slot->id = -1;
    slot->variant = -1;
    slot->active = false;
    Field<s32*>(&draw, 0x10) = lbl_802979B8;
    draw.prev = NULL;
    draw.next = NULL;
    draw.owner = NULL;
    draw.value = &draw;
    Field<s32*>(&draw, 0x10) = lbl_802979A4;
    draw.priority = 0;
    Field<s32*>(&draw, 0x10) = lbl_802C6278;
    ConstructMotionSequence(&Field<MotionSequence>(slot, 0x54));
    ResidentFeatures& face = Field<ResidentFeatures>(slot, 0x124);
    face.index = -1;
    face.animation = NULL;
    face.variant = -1;
    face.eyes.sequence = NULL;
    face.eyes.time = 0.0f;
    face.eyes.rate = 1.0f;
    face.mouth.sequence = NULL;
    face.mouth.time = 0.0f;
    face.mouth.rate = 1.0f;
    face.enabled = false;
    ResidentRenderFlags& flags = Field<ResidentRenderFlags>(slot, 0x15C);
    flags.locked = false;
    flags.submit = true;
    flags.testOcclusion = true;
    flags.alternateDraw = true;
    ConstructTaskQueueItem(&Field<ResidentLink>(slot, 0x160));
    return slot;
}
#endif

void InitializeEventCharacterPools(u32 capacity) {
#ifdef AWL_HOST
    extern const u32 AwlEventActorSize;
    InitializeRingBuffer(&lbl_802F320C, NULL, capacity, AwlEventActorSize, NULL);
#else
    InitializeRingBuffer(&lbl_802F320C, NULL, capacity, 0x238, NULL);
#endif
    InitializeRingBuffer(&lbl_802F323C, NULL, capacity, GetItemModelSize(), NULL);
}

void ReleaseEventCharacterPools() {
    ReleaseRingBufferStorage(&lbl_802F320C);
    ReleaseRingBufferStorage(&lbl_802F323C);
}
}
