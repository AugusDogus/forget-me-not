#include "game/Dialogue.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/Item.h"
#include "game/RoomActors.h"
#include "game/Rucksack.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/ToolRack.h"

struct GiftItem {
    explicit GiftItem(s32 id) : data(itemTable) {
        data = &itemTable[id];
    }

    s32 Group() const;

    const ItemInfo* data;
};

static inline u32 GiftPrice(const GiftItem& item) {
    return *reinterpret_cast<const u16*>(&item.data->price) * 10U;
}

struct GiftEvent {
    s32 sender;
    s32 type;
    u32 parameter;
    s32 item;
    s32 quantity;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    explicit GiftEvent(s32 id)
        : sender(0), type(29), parameter(1), item(id), quantity(1), target(-1), index(-1),
          object(0), position(origin), angle(0.0f) {}

    virtual ~GiftEvent() {}
};

struct DialogueBalance {
    s32 value;
    s32 maximum;
    s32 minimum;

    void Add(s32 amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else if (amount <= maximum - value) {
            value += amount;
        } else {
            value = maximum;
        }
    }
};

struct ActorAction;

extern "C" {
// These objects share a BSS pool. The menu and draw task each have a destructor registration.
static u8 dialogueState[0x14];
static DialogueTopic dialogueTopics[kDialogueTopicCount];
static s32 offerPrices[3];
static u32 itemMenuRegistration[3];
static u8 itemMenu[0x23C];
static u32 itemDrawRegistration[3];
static u32 itemDraw[sizeof(DrawTask) / sizeof(u32)];

extern const s32 residentGiftMenuItems[6];
extern void* gMapSoundListener;
extern void* gRuntimeState;
extern u8* gEventManager;
extern void* gDialogTask;
extern u8* gSaveGame;
extern void* gSoundManager;
extern void* gMessageBank;
extern SceneController* gSceneController;
extern u8 showDialogueMoneyPanel;
extern u16 actionStep;
extern s32 priceIndex;
extern f32 actionTimer;
extern s32 offerItem;
extern s32 heldItem;
extern s32 returnGift;

s64 OSGetTime();
s32 SendActorMessage(const GiftEvent& event);
void ApplyPurchasedItemMoodGain(void* data, s32 item);
s16 SetReceivedItem(ResidentSave* resident, s32 item);
s32 PlayEventActorAction(ActorAction* action, s32 type);
void PlayEventActorAnimation(ActorAction* action, s32 type);
void StartEventActorClip(ActorAction* action, s32 type);
void SetEventActorMotionCycles(ActorAction* action, s32 state);
bool ActionFinished(ActorAction* action);
void SetEventActorHeldItem(ActorAction* action, s32 item);
const u8* GetMessageText(void* data, u32 bank, u32 index);
s32 TryOpenDialogueWindow(void* message, s32 mode, s32 bank, s32 id, s32 actor, s32 flags, s32 value,
                void (*callback)(u32));
void* SetDialogueString(void* message, s32 slot, const u8* text);
void UpdatePagedItemMenu(void* menu);
s32 MenuChoice(void* menu);
bool IsPagedItemMenuIdle(void* menu);
void ResetEventScene(void* script);
void StorePurchaseMessageResult(u32 value);
s32 PlaySoundEffect(void* sound, s32 effect, s32 option);
void FadeMapSoundVolume(void* audio, f32 volume, f32 seconds);
}

#ifdef AWL_HOST
static const vu32* const busClock = &__OSBusClock;
#else
static const vu32* const busClock = reinterpret_cast<const vu32*>(0x800000F8);
#endif

static inline s64 Milliseconds() {
    return OSGetTime() / ((*busClock >> 2) / 1000);
}

struct FadeChannel {
    s64 started;
    u16 duration;
    u8 flags[6];

    bool Finished() const {
        return Milliseconds() - started > duration;
    }
};

struct AudioState {
    u8 unknown[0x3C8];
    FadeChannel fade[2];

    bool Fading() const {
        bool active = true;
        if (fade[0].Finished() && fade[1].Finished()) {
            active = false;
        }
        return active;
    }
};

static inline bool AudioFading(const void* sound) {
    const AudioState* state = Field<AudioState*>(sound, 0x4C);
    return state->Fading();
}

static inline bool FinishTransition(s32 actor, s32 scene) {
    if (!gScreenEffects->fade.IsFading() && !AudioFading(gSoundManager)) {
        Field<s32>(gRuntimeState, 0x540) = actor;
        gSceneController->Request(scene, false);
        ResetEventScene(gEventManager + 0x60);
        FadeMapSoundVolume(gMapSoundListener, 0.0f, 0.0f);
        return false;
    }
    return true;
}

static inline void Animate(ActorAction* actor, s32 motion) {
    PlayEventActorAnimation(actor, motion);
    SetEventActorMotionCycles(actor, 1);
}

static inline s32& CurrentItem() {
    return Field<s32>(gSaveGame, 0x11CC4);
}

static inline DialogueBalance& Balance() {
    return Field<DialogueBalance>(gSaveGame, 0x11A18);
}

static inline void ShowPurchaseMessage(void* message, s32 id, s32 actor) {
    TryOpenDialogueWindow(message, 0, 9, id, actor, 0x70, 0, StorePurchaseMessageResult);
}

extern "C" bool UpdateResidentDialogueAction(s32 actor, s32 action, ActorAction* player, ActorAction* recipient) {
    void* message = gDialogTask;
    void* strings = gMessageBank;

    switch (action) {
    case 0:
    case 1:
    case 70:
    case 71:
    case 72:
    case 73:
    case 74:
    case 75:
    case 76:
    case 77:
    case 78:
    case 79:
    case 80:
    case 81:
    case 82:
    case 83:
    case 84:
    case 85:
    case 86:
    case 87:
    case 88:
    case 89:
    case 90:
    case 91:
    case 92:
    case 93:
    case 94:
    case 95:
    case 96:
    case 97:
    case 98:
    case 99:
    case 100:
    case 101:
    case 102:
    case 103:
    case 104:
    case 105:
    case 106:
    case 107:
    case 108:
    case 109:
    case 110:
    case 111:
    case 112:
    case 113:
    case 114:
    case 115:
    case 116:
    case 117:
    case 118:
    case 119:
    case 120:
    case 121:
    case 122:
    case 123:
    case 124:
    case 125:
    case 126:
    case 127:
    case 128:
    case 129:
    case 130:
    case 131:
    case 132:
    case 133:
    case 134:
    case 135:
    case 136:
    case 137:
    case 138:
    case 139:
    case 140:
    case 141:
    default:
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        return false;
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
        switch (actionStep) {
        case 0:
            heldItem = CurrentItem();
            if (CurrentItem() != NoItem && offerItem != CurrentItem()) {
                Animate(player, 73);
            } else if (CurrentItem() != NoItem) {
                actionStep += 2;
            }
            ++actionStep;
            return true;
        case 1:
            if (!ActionFinished(player)) {
                return true;
            }
            Field<Rucksack>(gSaveGame, 0x50).Change(heldItem, 1);
            CurrentItem() = NoItem;
            ++actionStep;
            return true;
        case 2:
            SendActorMessage(GiftEvent(offerItem));
            Animate(player, 72);
            CurrentItem() = offerItem;
            ++actionStep;
            return true;
        case 3:
            if (!ActionFinished(player)) {
                return true;
            }
            Animate(player, 30);
            ++actionStep;
            return true;
        case 4:
            if (!ActionFinished(player)) {
                return true;
            }
            SetEventActorHeldItem(recipient, offerItem);
            Animate(recipient, 3);
            SetEventActorHeldItem(player, NoItem);
            SetEventActorMotionCycles(player, 1);
            CurrentItem() = NoItem;
            Field<ToolRack>(gSaveGame, 0x1550).ClearUpgrades();
            ++actionStep;
            return true;
        case 5:
            if (!ActionFinished(recipient)) {
                return true;
            }
            switch (GiftItem(offerItem).Group()) {
            case 1:
            case 3:
            case 4:
                SetReceivedItem(SavedResident(gSaveGame, actor), offerItem);
                break;
            }
            SetEventActorHeldItem(recipient, NoItem);
            Animate(recipient, 0);
            ++actionStep;
            return true;
        case 6:
            if (heldItem != offerItem) {
                Field<Rucksack>(gSaveGame, 0x50).Change(offerItem, -1);
            }
            heldItem = NoItem;
            offerItem = NoItem;
            Balance().Add(offerPrices[priceIndex - 1]);
            if ((u32)offerPrices[priceIndex - 1] != 0) {
                PlaySoundEffect(gSoundManager, 205, 0);
            }
            ++actionStep;
            actionTimer = 0.0f;
            return true;
        case 7:
            if (actionTimer++ >= 75.0) {
                actionStep = 0;
                return false;
            }
            return true;
        default:
            return false;
        }
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
        switch (actionStep) {
        case 0:
            if (!ActionFinished(player)) {
                return true;
            }
            SetEventActorHeldItem(recipient, CurrentItem());
            SetEventActorHeldItem(player, NoItem);
            CurrentItem() = NoItem;
            Field<ToolRack>(gSaveGame, 0x1550).ClearUpgrades();
            PlayEventActorAction(recipient, 3);
            SetEventActorMotionCycles(recipient, 1);
            ++actionStep;
            return true;
        case 1:
            if (!ActionFinished(recipient)) {
                return true;
            }
            Animate(player, 0);
            SetEventActorHeldItem(recipient, NoItem);
            return false;
        default:
            return false;
        }
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
        switch (actionStep) {
        case 0:
            if (!ActionFinished(recipient)) {
                return true;
            }
            Animate(player, 27);
            ++actionStep;
            return true;
        case 1:
            if (!ActionFinished(player)) {
                return true;
            }
            SetEventActorHeldItem(recipient, NoItem);
            CurrentItem() = returnGift;
            PlayEventActorAction(recipient, 0);
            SetEventActorMotionCycles(recipient, 1);
            return false;
        default:
            return false;
        }
    case 47:
        return FinishTransition(actor, 9);
    case 48:
        return FinishTransition(actor, 8);
    case 49:
        return FinishTransition(actor, 7);
    case 50:
        return false;
    case 69:
        switch (actionStep) {
        case 0:
            if (!IsPagedItemMenuIdle(itemMenu)) {
                UpdatePagedItemMenu(itemMenu);
                gTasks->DrawQueue::Register(reinterpret_cast<DrawTask*>(itemDraw), 0xC002);
            } else {
                ++actionStep;
            }
            return true;
        case 1: {
            s32 item = MenuChoice(itemMenu) == -1 ? NoItem : residentGiftMenuItems[MenuChoice(itemMenu)];
            GiftItem choice(item);
            if (item == NoItem) {
                ShowPurchaseMessage(message, 221, actor);
                ++actionStep;
            } else {
                SetDialogueString(message, 0, GetMessageText(strings, 68, item));
                if ((u32)Balance().value >= GiftPrice(choice)) {
                    ShowPurchaseMessage(message, 219, actor);
                    actionStep += 2;
                } else {
                    ShowPurchaseMessage(message, 220, actor);
                    ++actionStep;
                }
            }
            return true;
        }
        case 2:
            if (Field<s32>(message, 0x48) != 0) {
                return true;
            }
            showDialogueMoneyPanel = 1;
            return false;
        case 3: {
            if (Field<s32>(message, 0x48) != 0) {
                return true;
            }
            // The original menu sequence reads the selection again before looking up the item.
            MenuChoice(itemMenu);
            GiftItem choice(residentGiftMenuItems[MenuChoice(itemMenu)]);
            switch (MenuChoice(itemMenu)) {
            case 0:
            case 3:
                SetEventActorHeldItem(player, 0x4A6);
                break;
            case 1:
            case 5:
                SetEventActorHeldItem(player, 0x4A7);
                break;
            case 2:
            case 4:
                SetEventActorHeldItem(player, 0x4DB);
                break;
            }
            StartEventActorClip(player, 143);
            SetEventActorMotionCycles(player, 1);
            Field<u8>(player, 0xF0) = 1;
            void* inventory = gSaveGame + 0x11B80;
            ApplyPurchasedItemMoodGain(inventory, residentGiftMenuItems[MenuChoice(itemMenu)]);
            Balance().Add(-GiftPrice(choice));
            if (GiftPrice(choice) != 0) {
                PlaySoundEffect(gSoundManager, 205, 0);
            }
            ++actionStep;
            return true;
        }
        case 4:
            if (!ActionFinished(player)) {
                return true;
            }
            SetEventActorHeldItem(player, NoItem);
            showDialogueMoneyPanel = 1;
            return false;
        default:
            showDialogueMoneyPanel = 1;
            return false;
        }
    }
    return false;
}
