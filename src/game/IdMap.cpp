#include "game/IdMap.h"
#include "game/IdMapController.h"

bool ByValue::Matches(const IdPair* pair) const {
    return id == pair->value;
}

s32 ByValue::Read(const IdPair* pair) const {
    return pair->key;
}

bool ByKey::Matches(const IdPair* pair) const {
    return id == pair->key;
}

s32 ByKey::Read(const IdPair* pair) const {
    return pair->value;
}

// Each pair of conversion methods shares an immutable table.
#define ARRAY_SIZE(array) (sizeof(array) / sizeof((array)[0]))
#define ID_MAP(table, index)                                             \
    s32 IdMapController::ValueForKey##index(s32 key) const {              \
        ByKey query(key);                                                \
        return FindId<KeyColumn>(ARRAY_SIZE(table), table, &query);      \
    }                                                                    \
    s32 IdMapController::KeyForValue##index(s32 value) const {            \
        ByValue query(value);                                            \
        return FindId<ValueColumn>(ARRAY_SIZE(table), table, &query);    \
    }

extern const IdPair mapIds01[22];
ID_MAP(mapIds01, 1)

extern const IdPair mapIds02[2];
ID_MAP(mapIds02, 2)

extern const IdPair mapIds03[1];
ID_MAP(mapIds03, 3)

extern const IdPair mapIds04[1];
ID_MAP(mapIds04, 4)

extern const IdPair mapIds05[1];
ID_MAP(mapIds05, 5)

extern const IdPair mapIds06[2];
ID_MAP(mapIds06, 6)

extern const IdPair mapIds07[4];
ID_MAP(mapIds07, 7)

extern const IdPair mapIds08[2];
ID_MAP(mapIds08, 8)

extern const IdPair mapIds09[1];
ID_MAP(mapIds09, 9)

extern const IdPair mapIds10[2];
ID_MAP(mapIds10, 10)

extern const IdPair mapIds11[2];
ID_MAP(mapIds11, 11)

extern const IdPair mapIds12[2];
ID_MAP(mapIds12, 12)

extern const IdPair mapIds13[1];
ID_MAP(mapIds13, 13)

extern const IdPair mapIds14[1];
ID_MAP(mapIds14, 14)

extern const IdPair mapIds15[1];
ID_MAP(mapIds15, 15)

extern const IdPair mapIds16[1];
ID_MAP(mapIds16, 16)

extern const IdPair mapIds17[1];
ID_MAP(mapIds17, 17)

extern const IdPair mapIds18[2];
ID_MAP(mapIds18, 18)

extern const IdPair mapIds19[1];
ID_MAP(mapIds19, 19)

extern const IdPair mapIds20[4];
ID_MAP(mapIds20, 20)

extern const IdPair mapIds21[1];
ID_MAP(mapIds21, 21)

extern const IdPair mapIds22[1];
ID_MAP(mapIds22, 22)

extern const IdPair mapIds23[1];
ID_MAP(mapIds23, 23)

extern const IdPair mapIds24[1];
ID_MAP(mapIds24, 24)

extern const IdPair mapIds25[3];
ID_MAP(mapIds25, 25)

extern const IdPair mapIds26[1];
ID_MAP(mapIds26, 26)

extern const IdPair mapIds27[1];
ID_MAP(mapIds27, 27)

extern const IdPair mapIds28[1];
ID_MAP(mapIds28, 28)

extern const IdPair mapIds29[1];
ID_MAP(mapIds29, 29)

extern const IdPair mapIds30[1];
ID_MAP(mapIds30, 30)

extern const IdPair mapIds31[5];
ID_MAP(mapIds31, 31)

extern const IdPair mapIds32[2];
ID_MAP(mapIds32, 32)

extern const IdPair mapIds33[2];
ID_MAP(mapIds33, 33)

extern const IdPair mapIds34[1];
ID_MAP(mapIds34, 34)

extern const IdPair mapIds35[2];
ID_MAP(mapIds35, 35)

extern const IdPair mapIds36[1];
ID_MAP(mapIds36, 36)

extern const IdPair mapIds37[1];
ID_MAP(mapIds37, 37)

extern const IdPair mapIds38[1];
ID_MAP(mapIds38, 38)

extern const IdPair mapIds39[1];
ID_MAP(mapIds39, 39)

extern const IdPair mapIds40[1];
ID_MAP(mapIds40, 40)

extern const IdPair mapIds41[1];
ID_MAP(mapIds41, 41)

extern const IdPair mapIds42[2];
ID_MAP(mapIds42, 42)

extern const IdPair mapIds43[1];
ID_MAP(mapIds43, 43)

extern const IdPair mapIds44[2];
ID_MAP(mapIds44, 44)

extern const IdPair mapIds45[3];
ID_MAP(mapIds45, 45)

extern const IdPair mapIds46[3];
ID_MAP(mapIds46, 46)

extern const IdPair mapIds47[2];
ID_MAP(mapIds47, 47)

extern const IdPair mapIds48[2];
ID_MAP(mapIds48, 48)

extern const IdPair mapIds49[1];
ID_MAP(mapIds49, 49)

extern const IdPair mapIds50[1];
ID_MAP(mapIds50, 50)

extern const IdPair mapIds51[1];
ID_MAP(mapIds51, 51)

extern const IdPair mapIds52[1];
ID_MAP(mapIds52, 52)

extern const IdPair mapIds53[1];
ID_MAP(mapIds53, 53)

extern const IdPair mapIds54[1];
ID_MAP(mapIds54, 54)

extern const IdPair mapIds55[1];
ID_MAP(mapIds55, 55)
