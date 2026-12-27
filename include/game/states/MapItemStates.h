#ifndef GAME_STATES_MAPITEMSTATES_H
#define GAME_STATES_MAPITEMSTATES_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/MapItemActor.h"
struct MapItemStates : MapItemActor, TaskLinks {
    explicit MapItemStates(s32 actor) : MapItemActor(actor), state(0) {}
#else
struct MapItemStates {
    struct ItemHandle {
        u32 field00;
        s32 id;
    };

    struct ItemData {
        s32 id;
    };

    u8 field00[0x14];
    ItemHandle* handle;
    u8 field18[0xB8];
    ItemData* data;
#endif
    s32 state;

    s32 fn_80008500();
    s32 fn_80008504(StateEvent*);
    s32 CheckMapItemExpiry(StateEvent*);
    s32 fn_80009274(StateEvent*);
    s32 HandleMapItemInteraction(StateEvent*);
    s32 fn_8000847C();
    s32 UpdateMapItemMotion(StateEvent*);
    s32 CheckMapItemLanding(StateEvent*);
    s32 fn_800083A4(StateEvent*);
    s32 BeginMapItemBlink();
    s32 UpdateMapItemBlink(StateEvent*);
    s32 fn_80008618(StateEvent*);
    s32 fn_8000861C();
    s32 fn_80008620(StateEvent*);
    s32 fn_80008628(StateEvent*);
    s32 FinishMapItemRemoval(StateEvent*);
    s32 fn_8000862C();
    s32 fn_80008630(StateEvent*);
    s32 fn_80008638(StateEvent*);
    s32 fn_8000863C(StateEvent*);
    s32 AwaitMapItemDialogueTrigger(StateEvent*);
    s32 OpenMapItemDialogue();
    s32 fn_800086A0(StateEvent*);
    s32 fn_800086A8(StateEvent*);
    s32 FinishMapItemDialogue(StateEvent*);
    s32 fn_80008F88();
    s32 fn_80008F8C(StateEvent*);
    s32 fn_80008F90(StateEvent*);
    s32 fn_80009278(StateEvent*);
    s32 HandleMapDropInteraction(StateEvent*);
    s32 fn_80008F94();
    s32 fn_80008F98(StateEvent*);
    s32 fn_80008F9C(StateEvent*);
    s32 FinishMapDropRemoval(StateEvent*);
    s32 fn_80008FA0();
    s32 fn_80008FA4(StateEvent*);
    s32 fn_80008FA8(StateEvent*);
    s32 fn_80008FAC(StateEvent*);
    s32 AwaitMapDropDialogueTrigger(StateEvent*);
    s32 OpenMapDropDialogue();
    s32 fn_80009010(StateEvent*);
    s32 fn_80009014(StateEvent*);
    s32 FinishMapDropDialogue(StateEvent*);
};

extern StateEntry<MapItemStates, 5> mapItemStatesTable0[];
extern StateEntry<MapItemStates, 5> mapItemStatesTable1[];

#endif
