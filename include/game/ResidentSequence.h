#ifndef GAME_RESIDENT_SEQUENCE_H
#define GAME_RESIDENT_SEQUENCE_H

#include "game/ResidentAction.h"
#include "game/ResidentMotion.h"
#include "game/RoomActors.h"

struct ActionArgs;
struct FieldStateEvent;
extern "C" ResidentSave* GetResidentSave(Resident*);
s32 HandleResidentTargetEvent(ResidentAction*, const FieldStateEvent&, bool scheduled);

// The sequence and step are saved separately. A step is local to its rule.
struct ResidentSequence {
    const ResidentMotion::Schedule& schedule;
    const ResidentMotion::Rule* rule;
    const ResidentMotion::Command* command;

    explicit ResidentSequence(Resident* actor)
        : schedule(residentMotion[RoomActors::Slot(actor->id)]), rule(NULL), command(NULL) {
        const ResidentSave* save = GetResidentSave(actor);
        if (save->actionSequence >= schedule.count) return;
        rule = &schedule.rules[save->actionSequence];
        if (save->actionStep < rule->commandCount)
            command = &schedule.commands[rule->firstCommand + save->actionStep];
    }

    const ResidentMotion::Move* Movement() const {
        if (!command || command->kind != ResidentMotion::MoveCommand) return NULL;
        return &schedule.moves[command->index];
    }

    s32 Action(bool alternate) const {
        const ResidentMotion::Move* move = Movement();
        if (!move) return -1;
        u8 value = alternate ? move->alternate : move->variant;
        return value == ResidentMotion::NoVariant ? -1 : value;
    }

    u32 Next(bool alternate) const;
    s32 GroupAction() const;
};

struct Class_802A981C : ResidentAction {
    Class_802A981C(Resident*, const ActionArgs&);
    virtual ~Class_802A981C();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Query(void* result);
    bool active;
    s32 state;
};

struct Class_802A97C0 : ResidentAction {
    explicit Class_802A97C0(Resident*);
    virtual ~Class_802A97C0();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Query(void* result);
    struct {
        u32 field00;
        Vec target, direction;
        f32 step;
    } turn;
};

struct Class_802A9788 : ResidentAction {
    explicit Class_802A9788(Resident*);
    virtual ~Class_802A9788();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Advance(bool option);
    s32 Event(void* event);
    void Query(void* result);
    u32 elapsed, duration, timer, interval, minimum;
};

struct Class_802A96F8 : ResidentAction {
    Class_802A96F8(Resident*, const ActionArgs&);
    virtual ~Class_802A96F8();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Query(void* result);
    bool leaving, alternate, finalStep, done;
    s32 state;
};

struct Class_802A9330 : ResidentAction {
    Class_802A9330(Resident*, const ActionArgs&);
    virtual ~Class_802A9330();
    bool Handle(u32 flags);
    bool Interrupt(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
    u8 alternate, finalStep;
    s32 target;
};

struct Class_802A92F8 : ResidentAction {
    Class_802A92F8(Resident*, const ActionArgs&);
    virtual ~Class_802A92F8();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
    bool alternateAction, alternateDialog;
    s32 index, state;
    GameTime next;
};

typedef Class_802A981C ResidentSequenceSelect;
typedef Class_802A97C0 ResidentSequenceTurn;
typedef Class_802A9788 ResidentSequenceMotion;
typedef Class_802A96F8 ResidentSequenceExit;
typedef Class_802A9330 ResidentPartnerSearch;
typedef Class_802A92F8 ResidentPartnerDialogue;
#endif
