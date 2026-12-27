#include "game/Location.h"
#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/IdMap.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif
extern void* gMapWorldAlias;

// Keep the map ID pairs interleaved with their location lists. CodeWarrior
// addresses these tables through one shared base in read-only memory.
extern const s32 mapData_80254978[] = {
    3, 2, 7, 3, 1, 2, 2, 3, 3, 2, 2, 2, 3, 3, 2, 3, 3, 7, 7, 1, 0, 0, 0, 0, 0, 0
};
extern const s32 locations01[] = {
    134, 135, 136, 137, 138, 139, 140, 141, 146, 147, 163, 150,
    148, 149, 152, 166, 153, 157, 154, 156, 158, 159, 160, 161,
    165, 167, 168, 169, 171, 151, 164, 155, 131, 142, 143, 144,
    145, 83, 84, 85, 86, 122, 126, 120, 121, 81, 82, 129,
};
extern const IdPair mapIds01[] = {
    {0x10000, 0}, {0x10001, 4}, {0x10002, 2}, {0x10003, 1}, {0x10004, 7},
    {0x10005, 23}, {0x10006, 24}, {0x10007, 20}, {0x10008, 16}, {0x10009, 11},
    {0x1000a, 10}, {0x1000b, 9}, {0x1000c, 12}, {0x1000d, 13}, {0x1000e, 14},
    {0x1000f, 15}, {0x10010, 8}, {0x10011, 17}, {0x10012, 19}, {0x10013, 18},
    {0x10014, 21}, {0x10015, 25},
};
extern const s32 locations02[] = {130, 132, 133, 77};
extern const IdPair mapIds02[] = {{0x10000, 3}, {0x10001, 6}};
extern const s32 locations04[] = {62, 117, 88, 94, 95, 96, 118, 119};
extern const s32 locations05[] = {61, 93, 92, 87, 98};
extern const IdPair mapIds06[] = {{0x10000, 37}, {0x10001, 38}};
extern const IdPair mapIds07[] = {{0x10000, 46}, {0x10001, 45}, {0x10002, 47}, {0x10003, 48}};
extern const IdPair mapIds08[] = {{0x10000, 50}, {0x10001, 49}};
extern const s32 locations10[] = {59, 112, 113, 114, 115};
extern const IdPair mapIds10[] = {{0x10000, 40}, {0x10001, 41}};
extern const IdPair mapIds11[] = {{0x10000, 42}, {0x10001, 43}};
extern const s32 locations12[] = {57, 110, 111};
extern const IdPair mapIds12[] = {{0x10000, 51}, {0x10001, 52}};
extern const s32 locations14[] = {48, 124, 125};
extern const IdPair mapIds18[] = {{0x10000, 84}, {0x10001, 85}};
extern const IdPair mapIds20[] = {{0x10000, 93}, {0x10001, 94}, {0x10002, 95}, {0x10003, 96}};
extern const IdPair mapIds25[] = {{0x10000, 103}, {0x10001, 101}, {0x10002, 102}};
extern const IdPair mapIds31[] = {
    {0x10000, 69}, {0x10001, 74}, {0x10002, 73}, {0x10003, 70}, {0x10004, 72},
};
extern const IdPair mapIds32[] = {{0x10000, 77}, {0x10001, 76}};
extern const IdPair mapIds33[] = {{0x10000, 53}, {0x10001, 54}};
extern const IdPair mapIds35[] = {{0x10000, 56}, {0x10001, 57}};
extern const IdPair mapIds42[] = {{0x10000, 90}, {0x10001, 91}};
extern const s32 locations44[] = {87, 38, 89, 90, 91, 97, 93};
extern const IdPair mapIds44[] = {{0x10000, 28}, {0x10001, 29}};
extern const s32 locations45[] = {38, 89, 91, 90, 97};
extern const IdPair mapIds45[] = {{0x10000, 28}, {0x10001, 29}, {0x10002, 30}};
extern const s32 locations46[] = {38, 91, 90, 97};
extern const IdPair mapIds46[] = {{0x10000, 28}, {0x10001, 29}, {0x10002, 30}};
extern const s32 locations47[] = {62, 117, 88, 94, 95, 96, 118, 119};
extern const IdPair mapIds47[] = {{0x10000, 31}, {0x10001, 32}};
extern const s32 locations48[] = {61, 93, 92, 87, 98};
extern const IdPair mapIds48[] = {{0x10000, 35}, {0x10001, 36}};
extern const s16 roomMaps[] = {
    0, 1, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
    23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 50, 38, 39, 40, 41, 42, 43, 0
};
extern const s16 houseMaps[] = {3, 44, 45, 46, 46, 46};
extern const s16 chapterMaps[] = {39, 51, 52, 53, 54, 55};
extern const s32 locations03[] = {38};
extern const IdPair mapIds03[] = {{0x10000, 28}};
extern const IdPair mapIds04[] = {{0x10000, 31}};
extern const IdPair mapIds05[] = {{0x10000, 35}};
extern const s32 locations06[] = {60, 89};
extern const s32 locations07[] = {40};
extern const s32 locations08[] = {56};
extern const s32 locations09[] = {41};
extern const IdPair mapIds09[] = {{0x10000, 44}};
extern const s32 locations11[] = {58};
extern const s32 locations13[] = {39};
extern const IdPair mapIds13[] = {{0x10000, 39}};
extern const IdPair mapIds14[] = {{0x10000, 81}};
extern const s32 locations15[] = {49};
extern const IdPair mapIds15[] = {{0x10000, 82}};
extern const s32 locations16[] = {50};
extern const IdPair mapIds16[] = {{0x10000, 83}};
extern const s32 locations17[] = {51};
extern const IdPair mapIds17[] = {{0x10000, 61}};
extern const s32 locations18[] = {47, 75};
extern const s32 locations19[] = {74};
extern const IdPair mapIds19[] = {{0x10000, 86}};
extern const s32 locations20[] = {46};
extern const s32 locations21[] = {71};
extern const IdPair mapIds21[] = {{0x10000, 97}};
extern const s32 locations22[] = {70};
extern const IdPair mapIds22[] = {{0x10000, 98}};
extern const s32 locations23[] = {72};
extern const IdPair mapIds23[] = {{0x10000, 99}};
extern const s32 locations24[] = {73};
extern const IdPair mapIds24[] = {{0x10000, 100}};
extern const s32 locations25[] = {0};
extern const s32 locations26[] = {54};
extern const IdPair mapIds26[] = {{0x10000, 88}};
extern const s32 locations27[] = {65, 123};
extern const IdPair mapIds27[] = {{0x10000, 62}};
extern const s32 locations28[] = {66};
extern const IdPair mapIds28[] = {{0x10000, 64}};
extern const s32 locations29[] = {67};
extern const IdPair mapIds29[] = {{0x10000, 65}};
extern const s32 locations30[] = {68};
extern const IdPair mapIds30[] = {{0x10000, 66}};
extern const s32 locations31[] = {45, 116};
extern const s32 locations32[] = {69};
extern const s32 locations33[] = {42};
extern const s32 locations34[] = {63};
extern const IdPair mapIds34[] = {{0x10000, 55}};
extern const s32 locations35[] = {43};
extern const s32 locations36[] = {64};
extern const IdPair mapIds36[] = {{0x10000, 58}};
extern const s32 locations37[] = {44};
extern const IdPair mapIds37[] = {{0x10000, 59}};
extern const s32 locations38[] = {53};
extern const IdPair mapIds38[] = {{0x10000, 104}};
extern const s32 locations39[] = {162};
extern const IdPair mapIds39[] = {{0x10000, 106}};
extern const s32 locations40[] = {0};
extern const IdPair mapIds40[] = {{-1, -1}};
extern const s32 locations41[] = {55};
extern const IdPair mapIds41[] = {{0x10000, 89}};
extern const s32 locations42[] = {52};
extern const s32 locations43[] = {76};
extern const IdPair mapIds43[] = {{0x10000, 92}};
extern const s32 locations49[] = {39, 37};
extern const IdPair mapIds49[] = {{0x10000, 39}};
extern const s32 locations50[] = {44};
extern const IdPair mapIds50[] = {{0x10000, 59}};
extern const s32 locations51[] = {162};
extern const IdPair mapIds51[] = {{0x10000, 106}};
extern const s32 locations52[] = {162};
extern const IdPair mapIds52[] = {{0x10000, 106}};
extern const s32 locations53[] = {162};
extern const IdPair mapIds53[] = {{0x10000, 106}};
extern const s32 locations54[] = {162};
extern const IdPair mapIds54[] = {{0x10000, 106}};
extern const s32 locations55[] = {162};
extern const IdPair mapIds55[] = {{0x10000, 106}};

s32 MapForRoom(s32 room, const Vec* position) {
    GameClock* clock;
    s32 map = roomMaps[room];
    if (map == 1 && InMap2(gMapWorldAlias, room, position)) {
        return 2;
    }
    clock = gClock;
    if (map == 3) {
        return houseMaps[clock->Chapter()];
    }
    bool expanded = clock->Chapter() >= 3;
    if (map == 4 && expanded) {
        return 47;
    }
    if (map == 5 && expanded) {
        return 48;
    }
#ifdef AWL_HOST
    if (map == 13 && gSaveGame->flag299AE) {
#else
    if (map == 13 && Field<bool>(gSaveGame, 0x299AE)) {
#endif
        return 49;
    }
    if (map == 39) {
        return chapterMaps[clock->Chapter()];
    }
    return map;
}

template <int N>
static inline bool HasLocation(const s32 (&locations)[N], s32 id) {
    for (u32 i = 0; i < N; ++i) {
        if (locations[i] == id) {
            return true;
        }
    }
    return false;
}

u32 MapForLocation(s32 id) {
    if (LocationAvailable(id)) {
        s32 chapter = gClock->Chapter();
        if (HasLocation(locations01, id)) {
            return 1;
        }
        if (HasLocation(locations02, id)) {
            return 2;
        }
        switch (chapter) {
        case 0:
            if (HasLocation(locations03, id)) {
                return 3;
            }
            break;
        case 1:
            if (HasLocation(locations44, id)) {
                return 44;
            }
            break;
        case 2:
            if (HasLocation(locations45, id)) {
                return 45;
            }
            break;
        default:
            if (HasLocation(locations46, id)) {
                return 46;
            }
            break;
        }
        switch (chapter) {
        case 0:
        case 1:
        case 2:
            if (HasLocation(locations04, id)) {
                return 4;
            }
            break;
        default:
            // Retail returns 46 here. MapForRoom returns 47 for the expanded room.
            if (HasLocation(locations47, id)) {
                return 46;
            }
            break;
        }
        switch (chapter) {
        case 0:
        case 1:
        case 2:
            if (HasLocation(locations05, id)) {
                return 5;
            }
            break;
        default:
            if (HasLocation(locations48, id)) {
                return 48;
            }
            break;
        }
        if (HasLocation(locations06, id)) {
            return 6;
        }
        if (HasLocation(locations07, id)) {
            return 7;
        }
        if (HasLocation(locations08, id)) {
            return 8;
        }
        if (HasLocation(locations09, id)) {
            return 9;
        }
        if (HasLocation(locations10, id)) {
            return 10;
        }
        if (HasLocation(locations11, id)) {
            return 11;
        }
        if (HasLocation(locations12, id)) {
            return 12;
        }
#ifdef AWL_HOST
        if (gSaveGame->flag299AE) {
#else
        if (Field<bool>(gSaveGame, 0x299AE)) {
#endif
            if (HasLocation(locations13, id)) {
                return 13;
            }
        } else {
            if (HasLocation(locations49, id)) {
                return 49;
            }
        }
        if (HasLocation(locations14, id)) {
            return 14;
        }
        if (HasLocation(locations15, id)) {
            return 15;
        }
        if (HasLocation(locations16, id)) {
            return 16;
        }
        if (HasLocation(locations17, id)) {
            return 17;
        }
        if (HasLocation(locations18, id)) {
            return 18;
        }
        if (HasLocation(locations19, id)) {
            return 19;
        }
        if (HasLocation(locations20, id)) {
            return 20;
        }
        if (HasLocation(locations21, id)) {
            return 21;
        }
        if (HasLocation(locations22, id)) {
            return 22;
        }
        if (HasLocation(locations23, id)) {
            return 23;
        }
        if (HasLocation(locations24, id)) {
            return 24;
        }
        if (HasLocation(locations25, id)) {
            return 25;
        }
        if (HasLocation(locations26, id)) {
            return 26;
        }
        if (HasLocation(locations27, id)) {
            return 27;
        }
        if (HasLocation(locations28, id)) {
            return 28;
        }
        if (HasLocation(locations29, id)) {
            return 29;
        }
        if (HasLocation(locations30, id)) {
            return 30;
        }
        if (HasLocation(locations31, id)) {
            return 31;
        }
        if (HasLocation(locations32, id)) {
            return 32;
        }
        if (HasLocation(locations33, id)) {
            return 33;
        }
        if (HasLocation(locations34, id)) {
            return 34;
        }
        if (HasLocation(locations35, id)) {
            return 35;
        }
        if (HasLocation(locations36, id)) {
            return 36;
        }
        if (chapter != 0) {
            if (HasLocation(locations50, id)) {
                return 50;
            }
        } else {
            if (HasLocation(locations37, id)) {
                return 37;
            }
        }
        if (HasLocation(locations38, id)) {
            return 38;
        }
        switch (chapter) {
        case 1:
            if (HasLocation(locations51, id)) {
                return 51;
            }
            break;
        case 2:
            if (HasLocation(locations52, id)) {
                return 52;
            }
            break;
        case 3:
            if (HasLocation(locations53, id)) {
                return 53;
            }
            break;
        case 4:
            if (HasLocation(locations54, id)) {
                return 54;
            }
            break;
        case 5:
            if (HasLocation(locations55, id)) {
                return 55;
            }
            break;
        default:
            if (HasLocation(locations39, id)) {
                return 39;
            }
            break;
        }
        if (HasLocation(locations40, id)) {
            return 40;
        }
        if (HasLocation(locations41, id)) {
            return 41;
        }
        if (HasLocation(locations42, id)) {
            return 42;
        }
        if (HasLocation(locations43, id)) {
            return 43;
        }
    }
    return 0;
}
