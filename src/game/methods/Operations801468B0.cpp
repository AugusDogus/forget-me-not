#include "dolphin/mtx.h"
#include "game/ResidentGifts.h"
#include "game/ResidentLocations.h"
#include "game/ResidentMotion.h"
#include "game/ResidentSchedules.h"
#include "game/ResidentTargetActions.h"
#ifdef AWL_HOST
#include <new>
#endif

template <class T> struct ResidentRecordView {
#ifdef AWL_HOST
    explicit ResidentRecordView(const T* value = NULL) : record(value) {}
    virtual ~ResidentRecordView() {}
#else
    s32* vtable;
#endif
    const T* record;
};

typedef ResidentRecordView<ResidentSchedules::Schedule> ScheduleList;
typedef ResidentRecordView<ResidentSchedules::Day> ScheduleDay;
typedef ResidentRecordView<ResidentSchedules::Visit> ScheduleVisit;
typedef ResidentRecordView<ResidentLocationData::List> LocationList;
typedef ResidentRecordView<ResidentLocationData::Home> ResidentHome;
typedef ResidentRecordView<ResidentMotion::Schedule> MotionSchedule;
typedef ResidentRecordView<ResidentProfiles::Preferences> GiftPreferences;
typedef ResidentRecordView<ResidentTargetActions::Actions> TargetActions;

struct ResidentLocations {
#ifdef AWL_HOST
    virtual ~ResidentLocations() {}
#else
    s32* vtable;
#endif
    const ResidentLocationData::Home* home;
    const ResidentLocationData::List* locations;
};

struct MotionRule {
    s32* vtable;
    const ResidentMotion::Rule* rule;
    const ResidentMotion::Schedule* schedule;
};

struct MotionCommand {
    s32* vtable;
    const void* record;
    const ResidentMotion::Schedule* schedule;
    s32 type;
    u32 count;
    u32 readerStorage[2];
};

struct MotionTarget {
    enum Type { None, Position, Location };

    s32* vtable;
    Type type;
    bool reverse;
    union {
        Vec position;
        s32 location;
    };
};

struct MotionActionGroup {
    s32* vtable;
    const ResidentMotion::ActionGroup* group;
    const ResidentMotion::Schedule* schedule;
};

struct MotionWeights {
    s32* vtable;
    u32 count;
    const u8* weights;
    const ResidentMotion::Schedule* schedule;
};

extern "C" {
void SelectResidentSchedule(ScheduleList*, s32);
void SelectResidentLocations(ResidentLocations*, s32);
void SelectResidentMotionSchedule(MotionSchedule*, s32);
MotionTarget* CopyMotionTarget(MotionTarget*, const MotionTarget*);
void ConstructMotionCommandReader(MotionCommand*);
void SelectResidentGiftPreferences(GiftPreferences*, s32);
void SelectResidentTargetActions(TargetActions*, s32);
extern const ResidentTargetActions::Actions lbl_80295890[];
extern s32 lbl_802A8E54[];
extern s32 lbl_802A8E60[];
extern s32 lbl_802A8E6C[];
extern s32 lbl_802A8E78[];
extern s32 lbl_802A8E84[];
extern s32 lbl_802A8E90[];
extern s32 lbl_802A977C[];
extern s32 lbl_802A9810[];
extern s32 lbl_802A9854[];
extern s32 lbl_802A98F4[];
extern s32 lbl_802A9B18[];
extern s32 lbl_802A9B30[];
extern s32 lbl_802C0D4C[];
extern s32 lbl_802C4620[];

ScheduleList* ConstructResidentScheduleList(ScheduleList* self, s32 actor) {
#ifdef AWL_HOST
    new (self) ScheduleList();
#else
    self->vtable = lbl_802A8E84;
    self->record = NULL;
#endif
    SelectResidentSchedule(self, actor);
    return self;
}

ScheduleDay* CopyResidentScheduleDay(ScheduleDay* self, const ScheduleDay* other) {
#ifdef AWL_HOST
    new (self) ScheduleDay(other->record);
#else
    self->vtable = lbl_802A8E90;
    self->record = other->record;
#endif
    return self;
}

ScheduleDay* InitResidentScheduleDay(ScheduleDay* self, const ResidentSchedules::Day* day) {
#ifdef AWL_HOST
    new (self) ScheduleDay(day);
#else
    self->vtable = lbl_802A8E90;
    self->record = day;
#endif
    return self;
}

ScheduleVisit* CopyResidentScheduleVisit(ScheduleVisit* self, const ScheduleVisit* other) {
#ifdef AWL_HOST
    new (self) ScheduleVisit(other->record);
#else
    self->vtable = lbl_802A8E78;
    self->record = other->record;
#endif
    return self;
}

ScheduleVisit* InitResidentScheduleVisit(ScheduleVisit* self, const ResidentSchedules::Visit* visit) {
#ifdef AWL_HOST
    new (self) ScheduleVisit(visit);
#else
    self->vtable = lbl_802A8E78;
    self->record = visit;
#endif
    return self;
}

ResidentLocations* ConstructResidentLocations(ResidentLocations* self, s32 actor) {
#ifdef AWL_HOST
    new (self) ResidentLocations();
#else
    self->vtable = lbl_802A8E60;
    self->home = NULL;
    self->locations = NULL;
#endif
    SelectResidentLocations(self, actor);
    return self;
}

LocationList* CopyResidentLocationList(LocationList* self, const LocationList* other) {
#ifdef AWL_HOST
    new (self) LocationList(other->record);
#else
    self->vtable = lbl_802A8E54;
    self->record = other->record;
#endif
    return self;
}

LocationList* InitResidentLocationList(LocationList* self, const ResidentLocationData::List* list) {
#ifdef AWL_HOST
    new (self) LocationList(list);
#else
    self->vtable = lbl_802A8E54;
    self->record = list;
#endif
    return self;
}

ResidentHome* InitResidentHome(ResidentHome* self, const ResidentLocationData::Home* home) {
#ifdef AWL_HOST
    new (self) ResidentHome(home);
#else
    self->vtable = lbl_802A8E6C;
    self->record = home;
#endif
    return self;
}

ResidentHome* CopyResidentHome(ResidentHome* self, const ResidentHome* other) {
#ifdef AWL_HOST
    new (self) ResidentHome(other->record);
#else
    self->vtable = lbl_802A8E6C;
    self->record = other->record;
#endif
    return self;
}

MotionSchedule* ConstructResidentMotionSchedule(MotionSchedule* self, s32 actor) {
#ifdef AWL_HOST
    new (self) MotionSchedule();
#else
    self->vtable = lbl_802A9B18;
    self->record = NULL;
#endif
    SelectResidentMotionSchedule(self, actor);
    return self;
}

MotionRule* CopyResidentMotionRule(MotionRule* self, const MotionRule* other) {
    self->vtable = lbl_802A9B30;
    self->rule = other->rule;
    self->schedule = other->schedule;
    return self;
}

MotionCommand* InitEmptyMotionCommand(MotionCommand* self) {
    self->vtable = lbl_802C4620;
    self->record = NULL;
    self->schedule = NULL;
    self->type = 0;
    self->count = 0;
    ConstructMotionCommandReader(self);
    return self;
}

MotionCommand* CopyMotionCommand(MotionCommand* self, const MotionCommand* other) {
    self->vtable = lbl_802C4620;
    self->record = other->record;
    self->schedule = other->schedule;
    self->type = other->type;
    self->count = other->count;
    ConstructMotionCommandReader(self);
    return self;
}

MotionTarget* InitEmptyMotionTarget(MotionTarget* self) {
    self->vtable = lbl_802A9810;
    self->type = MotionTarget::None;
    self->reverse = false;
    return self;
}

MotionTarget* InitMotionLocationTarget(MotionTarget* self, s32 location, bool reverse) {
    self->vtable = lbl_802A9810;
    self->type = MotionTarget::Location;
    self->reverse = reverse;
    self->location = location;
    return self;
}

MotionTarget* InitMotionPositionTarget(MotionTarget* self, Vec position, bool reverse) {
    self->vtable = lbl_802A9810;
    self->type = MotionTarget::Position;
    self->reverse = reverse;
    self->position.x = position.x;
    self->position.y = position.y;
    self->position.z = position.z;
    return self;
}

MotionTarget* ConstructMotionTargetCopy(MotionTarget* self, const MotionTarget* other) {
    self->vtable = lbl_802A9810;
    self->type = MotionTarget::None;
    self->reverse = false;
    CopyMotionTarget(self, other);
    return self;
}

MotionActionGroup* InitEmptyMotionActionGroup(MotionActionGroup* self) {
    self->vtable = lbl_802A977C;
    self->group = NULL;
    self->schedule = NULL;
    return self;
}

MotionActionGroup* CopyMotionActionGroup(MotionActionGroup* self, const MotionActionGroup* other) {
    self->vtable = lbl_802A977C;
    self->group = other->group;
    self->schedule = other->schedule;
    return self;
}

MotionWeights* InitEmptyMotionWeights(MotionWeights* self) {
    self->vtable = lbl_802A9854;
    self->count = 0;
    self->weights = NULL;
    self->schedule = NULL;
    return self;
}

MotionWeights* CopyMotionWeights(MotionWeights* self, const MotionWeights* other) {
    self->vtable = lbl_802A9854;
    self->count = other->count;
    self->weights = other->weights;
    self->schedule = other->schedule;
    return self;
}

GiftPreferences* ConstructResidentGiftPreferences(GiftPreferences* self, s32 actor) {
#ifdef AWL_HOST
    new (self) GiftPreferences();
#else
    self->vtable = lbl_802C0D4C;
    self->record = NULL;
#endif
    SelectResidentGiftPreferences(self, actor);
    return self;
}

TargetActions* ConstructResidentTargetActions(TargetActions* self, s32 actor) {
#ifdef AWL_HOST
    new (self) TargetActions(lbl_80295890);
#else
    self->vtable = lbl_802A98F4;
    self->record = lbl_80295890;
#endif
    SelectResidentTargetActions(self, actor);
    return self;
}
}
