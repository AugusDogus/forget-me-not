#include "dolphin/types.h"

// Bank names and terminated song ID lists are shared with the sound archive loader.
namespace SoundBanks {

struct Group {
    u16 id;
    u16 reserved;
    const u16* songs;
};

struct Bank {
    const char* name;
    const Group* groups;
};

struct StreamBlocks {
    u8 firstLength;
    u8 firstOffset;
    u8 secondLength;
    u8 secondOffset;
};

struct VolumeGroup {
    const u16* effects;
    const u16* streams;
};

enum { End = 0xFFFF };

} // namespace SoundBanks

using namespace SoundBanks;

extern const char bokujyo01Name[], bokujyo02Name[], endingName[], event01Name[];
extern const char event02Name[], event03Name[], event04Name[], event05Name[];
extern const char event06Name[], event07Name[], event08Name[], gameAllName[];
extern const char jyouchuuName[], kankyou01Name[], kankyou02Name[], kankyou03Name[];
extern const char kankyou04Name[], kankyou05Name[], mini01Name[], mini02Name[];
extern const char nameEntryName[], record01Name[], record03Name[], record05Name[];
extern const char record06Name[], record07Name[], record08Name[], record09Name[];
extern const char record10Name[], record2Name[], record4Name[], subName[];
extern const char titleName[], turutanSpName[];

extern const u16 bokujyo01Songs[], bokujyo02Songs[], endingSongs[], event01Songs[];
extern const u16 event02Songs[], event03Songs[], event04Songs[], event05Songs[];
extern const u16 event06Songs[], event07Songs[], event08Songs[], kankyou01Songs[];
extern const u16 kankyou02Songs[], kankyou03Songs[], kankyou04Songs[], kankyou05Songs[];
extern const u16 mini01Songs[], mini02Songs[], nameEntrySongs[], record01Songs[];
extern const u16 record03Songs[], record05Songs[], record06Songs[], record07Songs[];
extern const u16 record08Songs[], record09Songs[], record10Songs[], record2Songs[];
extern const u16 record4Songs[], subSongs[], titleSongs[];
extern const u16 group2Streams[];

#define GROUP(name, id, songs) static const Group name##Groups[] = {{id, 0, songs}, {End, 0, NULL}}

GROUP(bokujyo01, 0, bokujyo01Songs);
GROUP(bokujyo02, 9, bokujyo02Songs);
GROUP(ending, 42, endingSongs);
GROUP(event01, 40, event01Songs);
GROUP(event02, 17, event02Songs);
GROUP(event03, 7, event03Songs);
GROUP(event04, 8, event04Songs);
GROUP(event05, 6, event05Songs);
GROUP(event06, 2, event06Songs);
GROUP(event07, 38, event07Songs);
GROUP(event08, 3, event08Songs);
GROUP(gameAll, 43, NULL);
GROUP(jyouchuu, 21, NULL);
GROUP(kankyou01, 31, kankyou01Songs);
GROUP(kankyou02, 32, kankyou02Songs);
GROUP(kankyou03, 33, kankyou03Songs);
GROUP(kankyou04, 34, kankyou04Songs);
GROUP(kankyou05, 30, kankyou05Songs);
GROUP(mini01, 18, mini01Songs);
GROUP(mini02, 19, mini02Songs);
GROUP(nameEntry, 37, nameEntrySongs);
GROUP(record01, 10, record01Songs);
GROUP(record03, 11, record03Songs);
GROUP(record05, 1, record05Songs);
GROUP(record06, 12, record06Songs);
GROUP(record07, 13, record07Songs);
GROUP(record08, 14, record08Songs);
GROUP(record09, 15, record09Songs);
GROUP(record10, 16, record10Songs);
GROUP(record2, 4, record2Songs);
GROUP(record4, 5, record4Songs);
GROUP(sub, 35, subSongs);
static const Group titleGroups[] = {{41, 0, titleSongs}, {36, 0, NULL}, {End, 0, NULL}};
GROUP(turutanSp, 44, NULL);

#undef GROUP

extern const Bank banks[] = {
    {bokujyo01Name, bokujyo01Groups},
    {bokujyo02Name, bokujyo02Groups},
    {endingName, endingGroups},
    {event01Name, event01Groups},
    {event02Name, event02Groups},
    {event03Name, event03Groups},
    {event04Name, event04Groups},
    {event05Name, event05Groups},
    {event06Name, event06Groups},
    {event07Name, event07Groups},
    {event08Name, event08Groups},
    {gameAllName, gameAllGroups},
    {jyouchuuName, jyouchuuGroups},
    {kankyou01Name, kankyou01Groups},
    {kankyou02Name, kankyou02Groups},
    {kankyou03Name, kankyou03Groups},
    {kankyou04Name, kankyou04Groups},
    {kankyou05Name, kankyou05Groups},
    {mini01Name, mini01Groups},
    {mini02Name, mini02Groups},
    {nameEntryName, nameEntryGroups},
    {record01Name, record01Groups},
    {record03Name, record03Groups},
    {record05Name, record05Groups},
    {record06Name, record06Groups},
    {record07Name, record07Groups},
    {record08Name, record08Groups},
    {record09Name, record09Groups},
    {record10Name, record10Groups},
    {record2Name, record2Groups},
    {record4Name, record4Groups},
    {subName, subGroups},
    {titleName, titleGroups},
    {turutanSpName, turutanSpGroups},
    {NULL, NULL},
};

// The two DVD stream requests use the same path. Lengths and offsets count 32 KiB blocks.
extern const StreamBlocks streamBlocks[24] = {
    {0, 0, 0, 0}, // ART.adp
    {0, 0, 0, 8}, // BAR01.adp
    {0, 0, 0, 6}, // BAR02.adp
    {0, 0, 0, 1}, // HAKA.adp
    {0, 0, 0, 0}, // HANABI.adp
    {0, 0, 0, 26}, // KORO.adp
    {0, 0, 0, 3}, // Minka1.adp
    {0, 0, 0, 41}, // Minka2.adp
    {0, 0, 0, 0}, // Minka2_2.adp
    {0, 0, 0, 0}, // Minka2_3.adp
    {0, 0, 0, 15}, // Minka3.adp
    {0, 0, 0, 13}, // NOUJYO.adp
    {0, 0, 0, 0}, // PIANO_1.adp
    {0, 0, 0, 0}, // PIANO_2.adp
    {0, 0, 0, 0}, // PIANO_3.adp
    {0, 0, 0, 0}, // PIANO_4.adp
    {0, 0, 0, 0}, // SCI.adp
    {0, 0, 0, 0}, // SIJIN_0.adp
    {0, 0, 0, 0}, // SIJIN_01.adp
    {0, 0, 0, 0}, // SIJIN_02.adp
    {0, 0, 0, 0}, // SIJIN_03.adp
    {0, 0, 0, 9}, // TENT.adp
    {0, 0, 0, 0}, // YADOYA.adp
    {0, 0, 0, 0}, // YASIKI.adp
};

static const u16 group3Streams[] = {28, 17, 7, 8, 6, 2, 27, 3, End};
static const u16 group4Effects[] = {238, 239, 240, 241, End};

// The index selects the volume group for each effect or stream ID.
extern const VolumeGroup volumeGroups[5] = {
    {NULL, NULL},
    {NULL, NULL},
    {NULL, group2Streams},
    {NULL, group3Streams},
    {group4Effects, NULL},
};
