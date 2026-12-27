#include "game/Item.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "wlp0/MiniCostume.h"

struct EffectPair {
    s32 id;
    const MotionStep* first;
    const MotionStep* second;
};

struct MiniOpponent;
extern "C" {
extern const Vec lbl_1_rodata_288;
extern const Vec lbl_1_rodata_27C;
extern const EffectPair boardOpponentMotions[3];
extern const s32 lbl_1_rodata_450[4];
void ChangeMotionSequence(MiniMotion*, const MotionStep*);
void ResolveFieldMovement(MapWorld*, Vec*, const Vec*, const Vec*);
void InitializeCharacterFace(MiniFace*, s32);
s32 EnterBoardPlayerState(MiniOpponent*, s32);
s32 EnterDrinkPlayerState(DrinkPlayer*, s32);
void PlaceItemModel(GplInstance**, s32);
void SetItemDisplayModel(const ItemInfo**, GplInstance**);
}

MiniGuide::MiniGuide() : MiniActor(18, 1, 0), face(17), enabled(false) {
    costume.Load(17);
    costume.Scale(17);
    const MotionStep* clip = tombMotionSequences[3];
    StartModelMotionSequence(&motion, &costume.model, GetMotionSlots(), clip, NULL);
    ChangeMotionSequence(&motion, tombMotionSequences[3]);
    Vec point = lbl_1_rodata_288;
    ResolveFieldMovement(gMapWorld, &point, &point, &point);
    ActorLink<2>::SetPosition(point);
    SetHeading(lbl_1_rodata_27C.x - point.x, 0.0f, lbl_1_rodata_27C.z - point.z);
}

MiniGuide::~MiniGuide() {
    ReleaseCharacterModel(&costume);
}

struct MiniOpponent : MiniActor, Task {
    MiniOpponent(s32 index);
    virtual ~MiniOpponent();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

    s32 state;
    s32 savedAction, previous;
    s32 expression;
    s32 index;
    MiniCostume costume;
    MiniMotion motion;
    MiniFace face;
    bool enabled;
};

MiniOpponent::MiniOpponent(s32 slot)
    : MiniActor(1, 1, 0), state(0), expression(0), index(slot), face(boardOpponentMotions[slot].id),
      enabled(false) {
    costume.Load(boardOpponentMotions[index].id);
    costume.Scale(boardOpponentMotions[slot].id);
    StartModelMotionSequence(&motion, &costume.model, GetMotionSlots(),
                             boardOpponentMotions[index].first, NULL);
    EnterBoardPlayerState(this, state);
}

MiniOpponent::~MiniOpponent() {
    ReleaseCharacterModel(&costume);
}

DrinkPlayer::DrinkPlayer(s32 slot)
    : MiniActor(1, 1, 0), state(0), expression(0), index(slot), item(0) {
    PlaceItemModel(&item, 0);
    costume.Load(lbl_1_rodata_450[slot]);
    costume.Scale(lbl_1_rodata_450[slot]);
    motion.childStorage = new ("ObjectSyoDrink.cpp", 86) u8[sizeof(ResidentChildModelStorage)];
    const MotionStep* clip = drinkMotionSequences[0];
    StartModelMotionSequence(&motion, &costume.model, GetMotionSlots(), clip, NULL);
    InitializeCharacterFace(&face, lbl_1_rodata_450[slot]);
    stage = 0;
    frame = 0;
    EnterDrinkPlayerState(this, state);
    angle = 0.0f;
    step = 0.0f;
    ticks = 0;
    action = 0;
    pause = 0;
    const ItemInfo* entry = &itemTable[NoItem];
    entry = &itemTable[10];
    SetItemDisplayModel(&entry, &item);
}
