#ifndef GAME_FACILITY_STATE_H
#define GAME_FACILITY_STATE_H

#include "game/State.h"

// Both scene modules run the same handlers on the facilities built by
// RoomObject. The host needs the real actor bases and pointer-sized members.
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/RoomFacility.h"
struct ConversationWindow;
extern "C" bool IsEventMessageFinished(const ConversationWindow*);
extern "C" s32 GetEventMessageAnswer(const ConversationWindow*);

static inline bool FacilityDialogueBusy(const void* window) {
    return !IsEventMessageFinished(static_cast<const ConversationWindow*>(window));
}

static inline s32 FacilityAnswer(const void* window) {
    return GetEventMessageAnswer(static_cast<const ConversationWindow*>(window));
}

static inline s32 FacilityArgument(const StateEvent* event) {
    return static_cast<s32>(static_cast<const FieldStateEvent*>(event)->data);
}

static inline s32 FacilityItem(const StateEvent* event) {
    return static_cast<const FieldStateEvent*>(event)->item;
}

#define FACILITY_KIND(self) ((self)->kind)
#define FACILITY_MESSAGE(self) ((self)->message)
#define FACILITY_ITEM(self) ((self)->item)
#define FACILITY_SELECTION(self) ((self)->selection)
#define FACILITY_ACTOR(self) ((self)->actor)
#define FACILITY_DISPLAY(self) ((self)->display)
#define FACILITY_MENU(self) ((self)->menu)
#define FACILITY_QUANTITY(self) ((self)->quantity)
#else
#define FacilityDialogueBusy(window) (Field<s32>(window, 0x48) != 0)
#define FacilityAnswer(window) Field<s32>(window, 0x1C0)
#define FacilityArgument(event) Field<s32>(event, 8)
#define FacilityItem(event) Field<s32>(event, 0xC)
#define FACILITY_KIND(self) Field<s32>(self, 0xD0)
#define FACILITY_MESSAGE(self) Field<s32>(self, 0x104)
#define FACILITY_ITEM(self) Field<s32>(self, 0x108)
#define FACILITY_SELECTION(self) Field<u32>(self, 0x108)
#define FACILITY_ACTOR(self) Field<FacilityActor*>(self, 0xFC)
#define FACILITY_DISPLAY(self) Field<GplInstance*>(self, 0xD8)
#define FACILITY_MENU(self) Field<FacilityMenu*>(self, 0xD8)
#define FACILITY_QUANTITY(self) Field<QuantityMenu*>(self, 0xDC)
#endif

#endif
