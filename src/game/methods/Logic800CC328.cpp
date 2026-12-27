#include "game/Barn.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Task.h"

struct CowRecord {
    u32 kind;
    s32 variant;
    s32 id;
    u8 field0C[0x64];
    s32 affection;
    u8 field74[8];
    s32 health;
    u8 field80[8];
    s32 stress;
    u8 field8C[0x44];
    s32 fieldD0;
    s32 fieldD4;
    s32 fieldD8;
    s32 fieldDC;
    s32 fieldE0;
    s32 fieldE4;
    u8 fieldE8[0x34];
    GameTime due;
    u8 field124[0x4F];
    bool field173;
    u8 field174[3];
    bool field177;
    bool field178;
    u8 field179[0x26];
    bool notified;
    bool warned;
};

extern "C" {
extern u8* gSaveGame;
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
bool IsGameTimeUnset(const GameTime*);
u32 GetCowPregnancyDays(CowRecord*);
bool IsCalfKind(s32);
bool IsYoungCattleKind(s32);
void SetAnimalPresetDestination(void*, s32, s32, const Vec*, s32);
}

static inline bool BirthEventEnabled() {
    return Field<PackedArray>(gSaveGame, 0x1213C).Get(304) != 0;
}

struct OrderDetails {
    u8 prefix[0x1B];
    s8 saleId;
};

struct OrderInput : virtual OrderDetails {
    virtual ~OrderInput();
};

extern "C" s32 SelectNextCowStatusMessage(CowRecord* self, s32* stage) {
    s32 message = -1;
    u32 random = NextRandom();
    bool unwell;
    if (self->stress >= lbl_8034775C || self->fieldD0 != self->fieldD8) {
        unwell = true;
    } else {
        unwell = false;
    }
    s32 id = self->id;
    OrderDetails* order = &Field<OrderInput>(gSaveGame, 0x111DC);
    bool forSale = order->saleId == id;
    switch (*stage) {
    case 0:
        *stage = 1;
        if (self->fieldD0 != self->fieldD8) {
            if (self->warned) {
                if (self->field173) {
                    message = 67;
                } else if (self->fieldDC != self->fieldE4) {
                    message = 68;
                } else {
                    message = 69;
                }
            } else {
                self->warned = true;
                message = 71;
                *stage = -1;
            }
            break;
        }
        // fall through
    case 1:
        *stage = 2;
        if (self->stress >= lbl_80347760) {
            if (self->fieldD0 != self->fieldD8) {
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
        if (!IsGameTimeUnset(&self->due)) {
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
                Barn& barn = Field<Barn>(gSaveGame, 0x123D0);
                if (barn.Enabled(barn.Find(self->id))) {
                    if (unwell) {
                        message = 26 + random % 3;
                    } else {
                        message = 23 + random % 3;
                    }
                } else {
                    Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 12].Set();
                    if (BirthEventEnabled() != 0) {
                        if (self->field178) {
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
                        if (self->field178) {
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
                    if (self->field178) {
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
            } else if (self->field178) {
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
        if (self->field178) {
            if (self->stress >= lbl_80347764) {
                message = 52 + random % 3;
            } else {
                message = 49 + random % 3;
            }
        } else if (!unwell && !forSale) {
            if (self->health >= lbl_80347768 && self->affection >= lbl_8034776C) {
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
    if (!IsGameTimeUnset(&self->due) && GetCowPregnancyDays(self) >= 26) {
        if (BirthEventEnabled() != 0) {
            Barn& barn = Field<Barn>(gSaveGame, 0x123D0);
            if (barn.Enabled(barn.Find(self->id))) {
                return 148;
            }
            Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 12].Set();
            s32 message;
            if (self->notified) {
                message = 142;
            } else if (self->field178) {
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
        } else if (self->field178) {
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
    self->due.Set(clock->Chapter(), clock->YearInChapter(), clock->Season(), clock->Day() + 32, 0,
                  minute, 0);
}

extern "C" void StartNaturalCowPregnancy(CowRecord* self) {
    SetDueDate(self);
    self->field177 = true;
    self->field178 = false;
}

extern "C" void StartOrderedCowPregnancy(CowRecord* self) {
    SetDueDate(self);
    self->field177 = false;
    self->field178 = true;
}

extern "C" bool IsCowInEarlyPregnancy(CowRecord* self) {
    if (IsGameTimeUnset(&self->due)) {
        return false;
    }
    if (self->due < *gClock) {
        return false;
    }
    GameTime remaining;
    remaining = self->due - *gClock;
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
    score = weight * (factor * (self->health + score) / 40000U + 6) / 10;
    if (RandomPercent() < score) {
        return true;
    }
    return false;
}

extern "C" void CheckCalfBarnApproach(u8* self, s32 room, const Vec* position) {
    Vec entrance = barnEntrance;
    Vec target = barnTarget;
    f32 playerDistance = PSVECDistance(&Field<Vec>(gSaveGame, 0x29C78), &entrance);
    f32 animalDistance = PSVECDistance(position, &target);
    if (Field<s32>(gSaveGame, 0x2A290) == 1 && playerDistance <= 1.0f && animalDistance > 0.5f) {
        SetAnimalPresetDestination(self + 0x24, 7, room, position, -1);
    }
}
