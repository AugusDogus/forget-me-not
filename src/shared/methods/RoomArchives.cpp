#include <dolphin/types.h>

struct RoomArchive {
    const char* path;
    s32 firstPiece;
    s32 endPiece;
};

extern "C" {
extern const s32 roomActorIds[22] = {
    43, 43, 38, 38, 49, 49, 9, 12, 28, 29, 34, 41, 50,
    4, 4, 4, 5, 5, 5, 6, 6, 6,
};

#pragma push
#pragma section const_type ".data"
// Multiple variants of a room can share the same range of piece IDs.
extern const RoomArchive roomArchives[] = {
    {NULL, -1, -1},
    {NULL, -1, -1},
    {NULL, -1, -1},

    {"jitaku-living.arc", 0, 7},
    {"jitaku-kitchen_poor.arc", 8, 14},
    {"jitaku-childsroom_poor.arc", 15, 37},
    {"jitaku-shinshitsu_poor.arc", 38, 44},
    {"doubutsugoya.arc", 45, 119},
    {"sakunyushitsu.arc", 120, 127},
    {"torigoya.arc", 128, 134},
    {"syokumotsuko.arc", 135, 151},
    {"kakoushitsu.arc", 152, 156},
    {"dougugoya.arc", 157, 193},
    {"takakura.arc", 194, 195},
    {"hanabi.arc", 196, 198},
    {"geizyutsuka.arc", 199, 200},
    {"kagakusya.arc", 201, 204},
    {"shizin.arc", 205, 207},
    {"sakaba-mise.arc", 208, 214},
    {"sakaba-living.arc", 215, 217},
    {"yadoya-entrance.arc", 218, 221},
    {"yadoya-huuhu.arc", 222, 223},
    {"yadoya-kitchen.arc", 224, 227},
    {"yadoya-room1.arc", 228, 238},
    {"yadoya-room2.arc", 239, 245},
    {"yadoya-corridor.arc", 246, 249},
    {"hakamori.arc", 250, 251},
    {"yashiki-room1.arc", 252, 256},
    {"yashiki-room2.arc", 257, 258},
    {"yashiki-room3.arc", 259, 260},
    {"yashiki-room4.arc", 261, 262},
    {"yashiki-entrance.arc", 263, 268},
    {"yashiki-corridor.arc", 269, 271},
    {"minka1-1.arc", 272, 273},
    {"minka1-2.arc", 274, 275},
    {"minka2-1.arc", 276, 277},
    {"minka2-2.arc", 278, 279},
    {"minka3-1.arc", 280, 281},
    {"minka3-2.arc", 282, 283},
    {"tent.arc", 284, 291},
    {"hakkutsu1.arc", 292, 293},
    {"koro.arc", 304, 305},
    {"nouka1a.arc", 306, 307},
    {"nouka1b-1.arc", 308, 309},
    {"nouka1b-2.arc", 310, 311},

    {"jitaku-living1_poor.arc", 0, 7},
    {"jitaku-living2_poor.arc", 0, 7},
    {"jitaku-living3_poor.arc", 0, 7},
    {"jitaku-kitchen1_poor.arc", 8, 14},
    {"jitaku-childsroom1_poor.arc", 15, 37},
    {"doubutsugoya1.arc", 45, 119},
    {"syokumotsuko1.arc", 135, 151},
    {"takakura1.arc", 194, 195},

    {"jitaku-living1_mumu.arc", 0, 7},
    {"jitaku-living1_nami.arc", 0, 7},
    {"jitaku-living1_sepiria.arc", 0, 7},
    {"jitaku-living2_mumu.arc", 0, 7},
    {"jitaku-living2_nami.arc", 0, 7},
    {"jitaku-living2_sepiria.arc", 0, 7},
    {"jitaku-living3_mumu.arc", 0, 7},
    {"jitaku-living3_nami.arc", 0, 7},
    {"jitaku-living3_sepiria.arc", 0, 7},
    {"jitaku-kitchen_mumu.arc", 8, 14},
    {"jitaku-kitchen_nami.arc", 8, 14},
    {"jitaku-kitchen_sepiria.arc", 8, 14},
    {"jitaku-kitchen1_mumu.arc", 8, 14},
    {"jitaku-kitchen1_nami.arc", 8, 14},
    {"jitaku-kitchen1_sepiria.arc", 8, 14},
    {"jitaku-childsroom_mumu.arc", 15, 37},
    {"jitaku-childsroom_nami.arc", 15, 37},
    {"jitaku-childsroom_sepiria.arc", 15, 37},
    {"jitaku-childsroom1_mumu.arc", 15, 37},
    {"jitaku-childsroom1_nami.arc", 15, 37},
    {"jitaku-childsroom1_sepiria.arc", 15, 37},
    {"jitaku-shinshitsu_mumu.arc", 38, 44},
    {"jitaku-shinshitsu_nami.arc", 38, 44},
    {"jitaku-shinshitsu_sepiria.arc", 38, 44},

    {"hakkutsu2.arc", 294, 295},
    {"hakkutsu3.arc", 296, 297},
    {"hakkutsu4.arc", 298, 299},
    {"hakkutsu5.arc", 300, 301},
    {"hakkutsu6.arc", 302, 303},
};
#pragma pop
}
