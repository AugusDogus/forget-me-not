#include "game/Barn.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/LivestockRecord.h"
#include "game/SaveGame.h"
typedef Livestock CowRecord;
#else
struct CowRecord {
    struct Stat {
        s32 value;
        s32 maximum;
        s32 minimum;
    };

    u32 kind;
    s32 variant;
    s32 id;
    u8 field0C[0x64];
    Stat affection;
    Stat health;
    Stat stress;
    u8 field94[0x3C];
    Stat illness;
    Stat treatment;
    u8 fieldE8[0x34];
    GameTime pregnancy;
    u8 field124[0x4F];
    bool treated;
    u8 field174[3];
    bool naturalPregnancy;
    bool orderedPregnancy;
    u8 field179[0x26];
    bool notified;
    bool field1A0;
};
#endif

extern "C" {
#ifdef AWL_HOST
Barn* GetEventBarn(void*);
#else
extern u8* gSaveGame;
#endif
extern s32 lbl_8034775C;
extern s32 lbl_80347760;
extern s32 lbl_80347764;
extern s32 lbl_80347768;
extern s32 lbl_8034776C;
extern u32 lbl_80347770;
extern u32 lbl_80347774;
extern u32 lbl_80347778;
extern u32 lbl_8034777C;
extern const Vec barnEntrance = {181.2484f, 13.0f, 148.5807f};
extern const Vec barnTarget = {179.9f, 13.0f, 148.4f};
#ifdef AWL_HOST
u8 IsGameTimeUnset(const GameTime*);
u32 GetCowPregnancyDays(const CowRecord*);
s32 IsCalfKind(s32);
s32 IsYoungCattleKind(u32);
#else
bool IsGameTimeUnset(const GameTime*);
u32 GetCowPregnancyDays(CowRecord*);
bool IsCalfKind(s32);
bool IsYoungCattleKind(s32);
void SetAnimalPresetDestination(void*, s32, s32, const Vec*, s32);
#endif
}

static inline bool BirthEventEnabled() {
#ifdef AWL_HOST
    return gSaveGame->eventFlags.active.Test(304);
#else
    return Field<PackedArray>(gSaveGame, 0x1213C).Get(304) != 0;
#endif
}

#ifndef AWL_HOST
struct OrderDetails {
    u8 prefix[0x1B];
    s8 saleId;
};

struct OrderInput : virtual OrderDetails {
    virtual ~OrderInput();
};
#endif

extern "C" s32 SelectNextCowStatusMessage(CowRecord* self, s32* stage) {
    s32 message = -1;
    u32 random = NextRandom();
    bool unwell;
    if (self->stress.value >= lbl_8034775C || self->illness.value != self->illness.minimum) {
        unwell = true;
    } else {
        unwell = false;
    }
    s32 id = self->id;
#ifdef AWL_HOST
    bool forSale = gSaveGame->orderSelection.data.sale.slot == id;
#else
    OrderDetails* order = &Field<OrderInput>(gSaveGame, 0x111DC);
    bool forSale = order->saleId == id;
#endif
    switch (*stage) {
    case 0:
        *stage = 1;
        if (self->illness.value != self->illness.minimum) {
            if (self->field1A0) {
                if (self->treated) {
                    message = 67;
                } else if (self->treatment.value != self->treatment.minimum) {
                    message = 68;
                } else {
                    message = 69;
                }
            } else {
                self->field1A0 = true;
                message = 71;
                *stage = -1;
            }
            break;
        }
        // fall through
    case 1:
        *stage = 2;
        if (self->stress.value >= lbl_80347760) {
            if (self->illness.value != self->illness.minimum) {
                message = 81 + random % 3;
            } else {
                message = 78 + random % 3;
            }
            break;
        }
        // fall through
    case 2:
        *stage = 3;
        if (forSale) {
            if (unwell) {
                message = 75 + random % 3;
            } else {
                message = 72 + random % 3;
            }
            break;
        }
        // fall through
    case 3:
        *stage = 4;
        if (!IsGameTimeUnset(&self->pregnancy)) {
            *stage = -1;
            u32 days = GetCowPregnancyDays(self);
            if (days >= 32) {
                if (unwell) {
                    message = 16;
                } else {
                    message = 15;
                }
            } else if (days >= 30) {
                if (unwell) {
                    message = 20 + random % 3;
                } else {
                    message = 17 + random % 3;
                }
            } else if (days >= 26) {
#ifdef AWL_HOST
                Barn& barn = *GetEventBarn(gSaveGame);
#else
                Barn& barn = Field<Barn>(gSaveGame, 0x123D0);
#endif
                if (barn.Enabled(barn.Find(self->id))) {
                    if (unwell) {
                        message = 26 + random % 3;
                    } else {
                        message = 23 + random % 3;
                    }
                } else {
#ifdef AWL_HOST
                    gSaveGame->eventFlags.story[self->id - 12].Set();
#else
                    Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 12].Set();
#endif
                    if (BirthEventEnabled() != 0) {
                        if (self->orderedPregnancy) {
                            if (self->notified) {
                                if (unwell) {
                                    message = 30;
                                } else {
                                    message = 29;
                                }
                            } else {
                                self->notified = true;
                                if (unwell) {
                                    message = 62;
                                } else {
                                    message = 61;
                                }
                            }
                        } else if (self->notified) {
                            if (unwell) {
                                message = 30;
                            } else {
                                message = 29;
                            }
                        } else {
                            self->notified = true;
                            if (unwell) {
                                message = 46;
                            } else {
                                message = 45;
                            }
                        }
                    } else if (self->notified) {
                        message = unwell ? 32 : 31;
                        *stage = -2;
                    } else {
                        self->notified = true;
                        if (self->orderedPregnancy) {
                            message = unwell ? 64 : 63;
                            *stage = -2;
                        } else {
                            message = unwell ? 66 : 65;
                            *stage = -2;
                        }
                    }
                }
            } else if (days >= 3) {
                if (self->notified) {
                    if (unwell) {
                        message = 38 + random % 5;
                    } else {
                        message = 33 + random % 5;
                    }
                } else {
                    self->notified = true;
                    if (self->orderedPregnancy) {
                        if (unwell) {
                            message = 44;
                        } else {
                            message = 43;
                        }
                    } else {
                        if (unwell) {
                            message = 48;
                        } else {
                            message = 47;
                        }
                    }
                }
            } else if (self->orderedPregnancy) {
                if (unwell) {
                    message = 52 + random % 3;
                } else {
                    message = 49 + random % 3;
                }
            } else if (unwell) {
                message = 58 + random % 3;
            } else {
                message = 55 + random % 3;
            }
            break;
        }
        // fall through
    case 4:
        if (self->orderedPregnancy) {
            if (self->stress.value >= lbl_80347764) {
                message = 52 + random % 3;
            } else {
                message = 49 + random % 3;
            }
        } else if (!unwell && !forSale) {
            if (self->health.value >= lbl_80347768 && self->affection.value >= lbl_8034776C) {
                message = 84 + random % 5;
            } else {
                message = 89 + random % 5;
            }
        }
        *stage = -1;
        break;
    default:
        *stage = -1;
        break;
    }
    return message;
}

extern "C" s32 SelectCowCalvingMessage(CowRecord* self) {
    if (!IsGameTimeUnset(&self->pregnancy) && GetCowPregnancyDays(self) >= 26) {
        if (BirthEventEnabled() != 0) {
#ifdef AWL_HOST
            Barn& barn = *GetEventBarn(gSaveGame);
#else
            Barn& barn = Field<Barn>(gSaveGame, 0x123D0);
#endif
            if (barn.Enabled(barn.Find(self->id))) {
                return 148;
            }
#ifdef AWL_HOST
            gSaveGame->eventFlags.story[self->id - 12].Set();
#else
            Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 12].Set();
#endif
            s32 message;
            if (self->notified) {
                message = 142;
            } else if (self->orderedPregnancy) {
                message = 143;
            } else {
                message = 144;
            }
            self->notified = true;
            return message;
        }
        s32 message;
        if (self->notified) {
            message = 147;
        } else if (self->orderedPregnancy) {
            message = 146;
        } else {
            message = 145;
        }
        self->notified = true;
        return message;
    }
    return -1;
}

static inline void SetDueDate(CowRecord* self) {
    u32 minute;
    GameClock* clock = gClock;
    minute = lbl_80347770;
    minute += NextRandom() % (lbl_80347774 - minute + 1);
    self->pregnancy.Set(clock->Chapter(), clock->YearInChapter(), clock->Season(), clock->Day() + 32, 0,
                  minute, 0);
}

extern "C" void StartNaturalCowPregnancy(CowRecord* self) {
    SetDueDate(self);
    self->naturalPregnancy = true;
    self->orderedPregnancy = false;
}

extern "C" void StartOrderedCowPregnancy(CowRecord* self) {
    SetDueDate(self);
    self->naturalPregnancy = false;
    self->orderedPregnancy = true;
}

extern "C" bool IsCowInEarlyPregnancy(CowRecord* self) {
    if (IsGameTimeUnset(&self->pregnancy)) {
        return false;
    }
    if (self->pregnancy < *gClock) {
        return false;
    }
    GameTime remaining;
    remaining = self->pregnancy - *gClock;
    if (remaining.TotalDays() > 20) {
        return true;
    }
    return false;
}

static inline u32 Breed(u32 kind) {
    switch (kind) {
    case 0:
    case 1:
    default:
        return 0;
    case 6:
    case 7:
        return 1;
    case 12:
    case 13:
        return 2;
    case 18:
    case 19:
        return 3;
    }
}

static inline u32 RandomPercent() {
    u32 minimum = lbl_80347778;
    return minimum + NextRandom() % (lbl_8034777C - minimum + 1);
}

extern "C" bool RollCowBreedingSuccess(const CowRecord* self, u32 kind, u32 score) {
    if (IsCalfKind(kind) || IsYoungCattleKind(kind)) {
        return false;
    }
    if (IsCalfKind(self->kind) || IsYoungCattleKind(self->kind)) {
        return false;
    }
    u32 first = Breed(self->kind);
    u32 second = Breed(kind);
    u32 weight;
    u32 factor;
    if (first == second) {
        weight = 15;
        factor = 7;
    } else {
        weight = 10;
        factor = 6;
    }
    score = weight * (factor * (self->health.value + score) / 40000U + 6) / 10;
    if (RandomPercent() < score) {
        return true;
    }
    return false;
}

#ifdef AWL_HOST
extern "C" void CheckCalfBarnApproach(Livestock* self, s32 room, const Vec* position) {
    f32 playerDistance = PSVECDistance(&gSaveGame->positions[0], &barnEntrance);
    f32 animalDistance = PSVECDistance(position, &barnTarget);
    if (gSaveGame->rooms[0] == 1 && playerDistance <= 1.0f && animalDistance > 0.5f) {
        SetAnimalPresetDestination(&self->movement, 7, room, position, -1);
    }
}
#else
extern "C" void CheckCalfBarnApproach(u8* self, s32 room, const Vec* position) {
    Vec entrance = barnEntrance;
    Vec target = barnTarget;
    f32 playerDistance = PSVECDistance(&Field<Vec>(gSaveGame, 0x29C78), &entrance);
    f32 animalDistance = PSVECDistance(position, &target);
    if (Field<s32>(gSaveGame, 0x2A290) == 1 && playerDistance <= 1.0f && animalDistance > 0.5f) {
        SetAnimalPresetDestination(self + 0x24, 7, room, position, -1);
    }
}
#endif
