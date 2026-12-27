#include "game/DialogueTables.h"
#include "game/Field.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/SaveGame.h"
#else
struct EventManager;
struct EventInterpreter;
#endif

extern "C" {
#ifndef AWL_HOST
extern EventManager* gEventManager;
extern void* gSaveGame;
#endif

void ResetEventScene(EventInterpreter* script);
bool TryStartEventById(EventManager* manager, s32 id, s32 first, s32 second);
s32 SelectResidentTopicLine(s32 actor, s32 topic, s32* bank, s32* message);
bool MatchesDialogueChapterMask(u8 chapters);
bool MatchesDialogueTimeWindow(u8 startHour, u8 startMinute, u8 endHour, u8 endMinute);
bool MatchesResidentDialogueCondition(s32 actor, u8 condition);
}

static inline bool MatchesLocation(s32 actor, const s32* location) {
    s32 id = Field<s32>(location, 0);
    return id == 0 ? false : roomActors->AtLocation(actor, *location) != 0;
}

static inline bool MatchesRoom(s32 actor, const s32& room) {
    return room == 0 ? false : roomActors->InRoom(actor, room) != 0;
}

extern "C" s32 SelectResidentDialogueByRule(s32 actor, s32 spouse, s32* bank, s32* message) {
    const DialogueRule* rule;
    s32 i;
    s32 result = -1;

    // Both lookups run before the rule scan.
    SavedResident(gSaveGame, actor);
    SavedResident(gSaveGame, actor);
    for (i = 0; i < 138; ++i) {
        rule = &dialogueRules[i];
        s32 target = rule->actor;
        if (target == -1 && rule->spouse == -1) {
            break;
        }
        bool matches = target != -1 ? actor == target : actor == spouse && actor == rule->spouse;
        if (!matches) {
            continue;
        }

        const s32* locations = rule->locations;
        s32 firstLocation = Field<s32>(locations, 0);
        if (firstLocation || rule->locations[1] || rule->locations[2] || rule->locations[3] ||
            rule->rooms[0] || rule->rooms[1]) {
            if (!MatchesLocation(actor, locations) &&
                !MatchesLocation(actor, &rule->locations[1]) &&
                !MatchesLocation(actor, &rule->locations[2]) &&
                !MatchesLocation(actor, &rule->locations[3]) &&
                !MatchesRoom(actor, rule->rooms[0]) && !MatchesRoom(actor, rule->rooms[1])) {
                continue;
            }
        }

        if (MatchesDialogueChapterMask(rule->chapters) &&
            MatchesDialogueTimeWindow(rule->time.startHour, rule->time.startMinute,
                        rule->time.endHour, rule->time.endMinute)) {
            const s32& condition = rule->condition;
            if (!MatchesResidentDialogueCondition(actor, condition)) {
                continue;
            }
            if (condition == 28) {
#ifdef AWL_HOST
                ResetEventScene(&gEventManager->script);
#else
                ResetEventScene(&Field<EventInterpreter>(gEventManager, 0x60));
#endif
                TryStartEventById(gEventManager, 388, 0, 0);
                return -2;
            }
            result = SelectResidentTopicLine(actor, rule->topic, bank, message);
            if (result != -1) {
                return result;
            }
        }
    }
    return result;
}
