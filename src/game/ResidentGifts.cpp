#include "game/ResidentGifts.h"
#include "game/Item.h"

using namespace ResidentProfiles;

// Chapter by spouse. The columns correspond to actors 2, 3 and all other spouses.
const s32 childGiftRows[6][3] = {
    {0, 1, 2},
    {0, 1, 2},
    {3, 4, 5},
    {6, 7, 8},
    {9, 10, 11},
    {9, 10, 11},
};

enum { Trait0 = 1 << 0, Trait1 = 1 << 1, Trait2 = 1 << 2 };

// Bare numbers are one-based item flag indices. A set high bit selects an
// exact item ID. Empty and flag zero are distinct encodings that never match.
#define ITEM(id) (ExactItem | (id))
enum { Empty = ITEM(NoItem) };

static Preferences gifts31[] = {
    {Trait1, {
        {ITEM(257), ITEM(187), ITEM(188), ITEM(189), ITEM(1173),
         ITEM(1228), ITEM(1172), ITEM(1157), 7, ITEM(1170)},
        {ITEM(1151), ITEM(1152), 5, ITEM(1160), ITEM(1163),
         ITEM(1164), ITEM(1176), ITEM(1178), ITEM(1181), ITEM(1161)},
        {20, ITEM(1090), ITEM(1091), ITEM(1092), ITEM(1083),
         ITEM(1087), ITEM(1088), ITEM(1089), 19, Empty},
        {ITEM(1283), 22, 14, ITEM(1086), ITEM(1280), ITEM(1281), 10, ITEM(1282), 12, Empty},
    }},
};

static Preferences gifts33[] = {
    {Trait0, {
        {23, ITEM(1160), ITEM(1163), ITEM(1164), ITEM(1176),
         ITEM(1167), ITEM(1175), ITEM(1177), ITEM(1225), ITEM(1182)},
        {ITEM(1178), ITEM(1179), ITEM(1181), ITEM(1185), ITEM(1195),
         ITEM(1209), ITEM(1215), ITEM(1221), ITEM(1232), 5},
        {ITEM(1090), ITEM(1091), ITEM(1092), 20, ITEM(27), ITEM(1085), Empty, Empty, Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(3), ITEM(4)},
    }},
};

static Preferences gifts06[] = {
    {Trait1, {
        {4, ITEM(34), ITEM(40), ITEM(148), ITEM(166),
         ITEM(268), ITEM(1155), ITEM(1170), ITEM(1215), ITEM(1190)},
        {ITEM(1151), ITEM(1152), ITEM(37), ITEM(38), ITEM(39),
         ITEM(1080), ITEM(1149), ITEM(1169), ITEM(1175), ITEM(1161)},
        {ITEM(25), ITEM(26), ITEM(27), 19, 10},
        {ITEM(1283), ITEM(1), ITEM(3), ITEM(4), 12, 22},
    }},
};

static Preferences gifts19[] = {
    {Trait0, {
        {ITEM(29), ITEM(266), 7, ITEM(257), ITEM(1160),
         ITEM(1175), ITEM(1176), ITEM(1163), ITEM(1177), ITEM(1167)},
        {ITEM(1151), ITEM(1152), 3, ITEM(178), ITEM(179),
         ITEM(180), ITEM(1243), ITEM(1196), ITEM(1244), ITEM(1245)},
        {ITEM(1283), ITEM(1090), ITEM(1091), ITEM(1092), ITEM(1093),
         ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097), ITEM(1107)},
        {ITEM(2), 22, 10, 11, ITEM(1282)},
    }},
};

static Preferences gifts28[] = {
    {Trait2, {
        {2, 4, 5, 3, 7, ITEM(1160), ITEM(1161), ITEM(1219), ITEM(1225), ITEM(1244)},
        {ITEM(1151), ITEM(1152)},
        {ITEM(25), ITEM(26), ITEM(27), ITEM(1304), ITEM(1306)},
        {ITEM(1283)},
    }},
};

static Preferences gifts27[] = {
    {Trait2, {
        {ITEM(29), ITEM(40), ITEM(145), ITEM(172), ITEM(207),
         ITEM(282), 7, ITEM(1161), ITEM(1170), ITEM(1215)},
        {ITEM(1151), ITEM(1152), 5, ITEM(160), ITEM(1156),
         ITEM(1195), ITEM(1216), ITEM(1217), ITEM(1218), ITEM(1242)},
        {ITEM(1296), ITEM(1298), ITEM(1304), ITEM(1309), ITEM(1083),
         ITEM(1084), ITEM(1090), ITEM(1091), ITEM(1092), 21},
        {ITEM(1283), ITEM(25), ITEM(1308), 14, ITEM(1093),
         ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097), 22},
    }},
};

static Preferences gifts17[] = {
    {Trait0, {
        {2, 7, 8, ITEM(145), ITEM(1159),
         ITEM(1171), ITEM(1172), ITEM(1165), ITEM(1166), ITEM(1226)},
        {ITEM(1151), ITEM(1152), ITEM(1161), ITEM(1178), ITEM(1179),
         ITEM(1181), ITEM(1209), ITEM(1221), ITEM(1175)},
        {ITEM(1091), ITEM(1092), ITEM(1103), ITEM(1104), ITEM(1105),
         ITEM(1106), ITEM(1107), Empty, Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097)},
    }},
};

static Preferences gifts21[] = {
    {Trait1, {
        {3, ITEM(1155), ITEM(1165), ITEM(1167), ITEM(1168),
         ITEM(1174), ITEM(1212), ITEM(1186), ITEM(1190)},
        {ITEM(1151), ITEM(1152), 7, ITEM(1160), ITEM(1219),
         ITEM(1161), ITEM(1166), ITEM(1170), ITEM(1171), ITEM(1172)},
        {22, 14, 16, 20, ITEM(25), ITEM(26), ITEM(27), 19, Empty, Empty},
        {10, 11, ITEM(1282)},
    }},
};

static Preferences gifts14[] = {
    {Trait0, {
        {ITEM(262), ITEM(1157), ITEM(1158), ITEM(1165), ITEM(1171),
         ITEM(1183), ITEM(1184), ITEM(1213), ITEM(1215), ITEM(1288)},
        {ITEM(1151), ITEM(1152), ITEM(1178), ITEM(1181), ITEM(1188),
         ITEM(1189), ITEM(1190), ITEM(1209), ITEM(1221), ITEM(1232)},
        {19, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(2), ITEM(3), 20},
    }},
};

static Preferences gifts20[] = {
    {Trait0, {
        {3, ITEM(212), ITEM(269), ITEM(1160), ITEM(1219),
         ITEM(1163), ITEM(1182), ITEM(1183), ITEM(1184), ITEM(1209)},
        {ITEM(1151), ITEM(1152), ITEM(31), ITEM(32), ITEM(33),
         8, ITEM(1159), 7, ITEM(1171), ITEM(1215)},
        {19, 16, 21, ITEM(1103), ITEM(1104), ITEM(1105), ITEM(1106), ITEM(1107), Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(1268), ITEM(1269),
         ITEM(1266), ITEM(1267), ITEM(1093), ITEM(1094), ITEM(1095)},
    }},
};

static Preferences gifts13[] = {
    // Chapter 0
    {Trait0, {
        {3, ITEM(220), ITEM(1160), ITEM(1163), ITEM(1182),
         ITEM(1184), ITEM(1187), ITEM(1192), ITEM(1194), ITEM(1217)},
        {ITEM(1151), ITEM(1152), ITEM(49), ITEM(1167), ITEM(1161),
         ITEM(1190), ITEM(1196), ITEM(1209), ITEM(1215), 4},
        {ITEM(25), ITEM(26), ITEM(1269), ITEM(1266), ITEM(1090),
         ITEM(1091), ITEM(1092), ITEM(1108), 22, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(2), ITEM(3),
         10, 11, ITEM(1282), ITEM(1093), ITEM(1094)},
    }},
    // Chapter 1
    {Trait0, {
        {ITEM(220), ITEM(259), ITEM(1160), ITEM(1163), ITEM(1180),
         ITEM(1182), ITEM(1184), ITEM(1187), ITEM(1192), ITEM(1194)},
        {ITEM(1151), ITEM(1152), ITEM(49), ITEM(1157), ITEM(1161),
         ITEM(1190), ITEM(1196), ITEM(1209), ITEM(1173), 4},
        {ITEM(25), ITEM(26), ITEM(1269), ITEM(1266), ITEM(1090),
         ITEM(1091), ITEM(1092), ITEM(1108), 22, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(2), ITEM(3),
         10, 11, ITEM(1282), ITEM(1093), ITEM(1094)},
    }},
    // Chapter 2
    {Trait0, {
        {ITEM(221), ITEM(260), ITEM(1160), ITEM(1163), ITEM(1165),
         ITEM(1182), ITEM(1184), ITEM(1187), ITEM(1192), ITEM(1219)},
        {ITEM(1151), ITEM(1152), ITEM(1157), ITEM(1161), ITEM(1190),
         ITEM(1196), ITEM(1209), ITEM(1186), ITEM(1291), ITEM(1225)},
        {ITEM(26), ITEM(1269), ITEM(1266), ITEM(1090), ITEM(1091),
         ITEM(1092), ITEM(1108), ITEM(1109), Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(2), ITEM(3),
         ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097)},
    }},
    // Chapters 3 to 5
    {Trait0, {
        {ITEM(222), ITEM(278), ITEM(1137), ITEM(1160), ITEM(1163),
         ITEM(1182), ITEM(1184), ITEM(1171), ITEM(1183), ITEM(1219)},
        {ITEM(1151), ITEM(1152), ITEM(1157), ITEM(1178), ITEM(1179),
         ITEM(1190), ITEM(1209), ITEM(1186), ITEM(1234), ITEM(1225)},
        {ITEM(26), ITEM(1269), ITEM(1266), ITEM(1090), ITEM(1091),
         ITEM(1092), ITEM(1108), ITEM(1109), Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(2), ITEM(3)},
    }},
};

static Preferences gifts16[] = {
    // Chapters 0 to 2
    {Trait2, {
        {ITEM(38), ITEM(40), 7, ITEM(1160), ITEM(1165), ITEM(1171), 4, ITEM(1219), Empty, Empty},
        {ITEM(1151), ITEM(1152), 23, ITEM(1182), ITEM(1154),
         ITEM(1180), ITEM(1184), ITEM(1186), ITEM(1188), ITEM(1187)},
        {16, ITEM(1090), ITEM(1091), ITEM(1092), ITEM(1103), ITEM(1104), 21, Empty, Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), 22},
    }},
    // Chapters 3 to 5
    {Trait2, {
        {23, ITEM(41), ITEM(1161), ITEM(1219), ITEM(1180),
         ITEM(1154), ITEM(1182), ITEM(1184), ITEM(1187), ITEM(1229)},
        {ITEM(1151), ITEM(1152), ITEM(1156), ITEM(1157), ITEM(1174),
         ITEM(1210), ITEM(1220), 3, ITEM(1195), ITEM(1242)},
        {19, 16, ITEM(1090), ITEM(1091), ITEM(1092), 20, Empty, Empty, Empty, Empty},
        {ITEM(1283), 22},
    }},
};

static Preferences gifts22[] = {
    {Trait2, {
        {ITEM(282), ITEM(178), ITEM(179), ITEM(180), ITEM(205),
         ITEM(1160), ITEM(1219), ITEM(1161), ITEM(1184), ITEM(1245)},
        {ITEM(1151), ITEM(1152), ITEM(259), ITEM(260), ITEM(261),
         ITEM(1156), ITEM(1167), ITEM(1168), ITEM(1174), ITEM(1181)},
        {19, 16, ITEM(1274), ITEM(1090), ITEM(1092), 21, ITEM(1103), ITEM(1105), Empty, Empty},
        {ITEM(1283), ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097)},
    }},
};

static Preferences gifts12[] = {
    {Trait1, {
        {ITEM(223), ITEM(256), ITEM(1178), ITEM(1191), ITEM(1192),
         ITEM(1193), ITEM(1194), ITEM(1228), ITEM(1229), ITEM(1241)},
        {ITEM(1151), ITEM(1152), ITEM(280), 7, ITEM(178),
         ITEM(1186), ITEM(1190), ITEM(1204), ITEM(1161)},
        {16, 21, ITEM(1103), ITEM(1107), ITEM(1098),
         ITEM(1099), ITEM(1100), ITEM(1101), ITEM(1102), Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(2), ITEM(3),
         ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097)},
    }},
};

static Preferences gifts09[] = {
    // Chapters 0 and 1
    {Trait0, {
        {ITEM(1169), ITEM(1228), ITEM(54), ITEM(42), ITEM(184),
         ITEM(1080), ITEM(1178), ITEM(1179), ITEM(1181), ITEM(1221)},
        {ITEM(1151), ITEM(1152), ITEM(148), ITEM(149), ITEM(150),
         ITEM(1243), ITEM(1244), ITEM(1220), ITEM(1175)},
        {ITEM(26), ITEM(27), 19, 16, 21, ITEM(1104), ITEM(1105), Empty, Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(3), ITEM(1093),
         ITEM(1094), ITEM(1095), ITEM(1097), 11, ITEM(1282)},
    }},
    // Chapters 2 to 5
    {Trait1, {
        {ITEM(1169), ITEM(273), ITEM(279), ITEM(1187), ITEM(1180),
         ITEM(1178), ITEM(1179), ITEM(1193), ITEM(1232), ITEM(1196)},
        {ITEM(1151), ITEM(1152), ITEM(148), ITEM(149), ITEM(150), ITEM(1161), 3, ITEM(1225)},
        {ITEM(26), ITEM(27), 19, 16, 21, ITEM(1104), ITEM(1105), Empty, Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(3), ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1097)},
    }},
};

static Preferences gifts30[] = {
    {Trait2, {
        {ITEM(1312), ITEM(1313), ITEM(1314), ITEM(1225), ITEM(1160),
         ITEM(1219), ITEM(1161), ITEM(1196), ITEM(1243), ITEM(1244)},
        {ITEM(1151), ITEM(1152), ITEM(1168), ITEM(1175), ITEM(1198), ITEM(1213), ITEM(1214), 5},
        {ITEM(1263), ITEM(1248), ITEM(1255), ITEM(1299), ITEM(1304),
         Empty, Empty, Empty, Empty, Empty},
        {ITEM(1283), ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097), 22},
    }},
};

static Preferences gifts05[] = {
    {Trait2, {
        {ITEM(1151), ITEM(1152), 2, ITEM(1161), 7, ITEM(1153), ITEM(1215), 4, 3, ITEM(28)},
        {ITEM(1166), ITEM(1171), ITEM(1172), ITEM(1184), ITEM(1183),
         ITEM(1167), ITEM(1168), ITEM(1174), ITEM(1176), ITEM(1199)},
        {ITEM(25), ITEM(26), ITEM(3), ITEM(2), ITEM(4),
         ITEM(5), ITEM(27), 11, ITEM(1096), ITEM(1094)},
        {19, 22, 14, 16, 21, ITEM(1103), ITEM(1104), ITEM(1105), ITEM(1106), ITEM(1107)},
    }},
};

static Preferences gifts32[] = {
    {Trait1, {
        {2, 3, 4, 7, ITEM(1170), ITEM(1215), ITEM(1153), 23, ITEM(1216), ITEM(1227)},
        {ITEM(1151), ITEM(1152), ITEM(1160), ITEM(1161), ITEM(1219),
         5, ITEM(1163), ITEM(1178), ITEM(1181), ITEM(1183)},
        {ITEM(3), ITEM(25), ITEM(26), ITEM(27), 22, 16, ITEM(1280), Empty, Empty, Empty},
        {19, 14, 10, ITEM(1282), 11, ITEM(1279), ITEM(1090), ITEM(1091), ITEM(1092)},
    }},
};

static Preferences gifts03[] = {
    {Trait0, {
        {5, 4, ITEM(42), ITEM(276), ITEM(279),
         ITEM(1137), ITEM(1160), ITEM(1183), ITEM(1184), ITEM(1232)},
        {ITEM(1151), ITEM(1152), ITEM(1147), ITEM(1149), ITEM(1150),
         ITEM(1166), ITEM(1190), ITEM(1225), ITEM(1220), ITEM(1174)},
        {ITEM(27), ITEM(1085), ITEM(1090), ITEM(1091), ITEM(1092),
         ITEM(1108), ITEM(1111), ITEM(1112), ITEM(1302), ITEM(1306)},
        {ITEM(1283), ITEM(1), ITEM(3), ITEM(4), 9,
         ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097)},
    }},
};

static Preferences gifts04[] = {
    {Trait0, {
        {ITEM(145), ITEM(178), ITEM(184), ITEM(217), ITEM(1160),
         ITEM(1163), ITEM(1178), ITEM(1181), ITEM(1218), Empty},
        {ITEM(1151), ITEM(1152), ITEM(187), ITEM(188), ITEM(189),
         ITEM(259), ITEM(260), ITEM(1195), ITEM(1190), ITEM(1186)},
        {19, 0, ITEM(1084), ITEM(1088), ITEM(1093),
         ITEM(1091), ITEM(1103), ITEM(1104), ITEM(1109), ITEM(1110)},
        {ITEM(1283), ITEM(1), ITEM(25), ITEM(26), ITEM(27),
         10, ITEM(1282), ITEM(1092), ITEM(1086), ITEM(1111)},
    }},
};

static Preferences gifts18[] = {
    {Trait1, {
        {2, 3, 7, 8, ITEM(1156), ITEM(1157), ITEM(1173), ITEM(1220), ITEM(1174), ITEM(1215)},
        {ITEM(1151), ITEM(1152), ITEM(1161), ITEM(1178), ITEM(1179),
         ITEM(1181), ITEM(1221), ITEM(1229), ITEM(1294)},
        {19, 16, 21, ITEM(25), ITEM(26), ITEM(27), ITEM(1279), ITEM(1103), ITEM(1104), Empty},
        {ITEM(1283), ITEM(1282)},
    }},
};

static Preferences gifts23[] = {
    {Trait0, {
        {4, ITEM(28), ITEM(29), 7, ITEM(147),
         ITEM(225), ITEM(1219), ITEM(1163), ITEM(1166), ITEM(1244)},
        {ITEM(1151), ITEM(1152), ITEM(34), ITEM(35), ITEM(36),
         ITEM(178), ITEM(179), ITEM(180), ITEM(205), ITEM(1161)},
        {19, 16, ITEM(1091), 21, ITEM(1104), ITEM(1106), 22, Empty, Empty, Empty},
        {ITEM(1283), ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097)},
    }},
};

static Preferences gifts26[] = {
    {Trait1, {
        {ITEM(1200), ITEM(1209), ITEM(1217), ITEM(1219), ITEM(1220),
         ITEM(1221), ITEM(1182), ITEM(1243), ITEM(1286), ITEM(1292)},
        {ITEM(1151), ITEM(1152), ITEM(1168), ITEM(1175), ITEM(1225),
         ITEM(1288), ITEM(1289), ITEM(1312), ITEM(1313), ITEM(1314)},
        {ITEM(3), ITEM(27), ITEM(1308), ITEM(1082), ITEM(1083),
         ITEM(1089), ITEM(1090), ITEM(1092), ITEM(1103), ITEM(1111)},
        {ITEM(1283), ITEM(25), ITEM(1298), ITEM(1091), ITEM(1093),
         ITEM(1095), ITEM(1096), ITEM(1104), ITEM(1108), 22},
    }},
};

static Preferences gifts08[] = {
    {Trait1, {
        {ITEM(264), ITEM(216), ITEM(1159), ITEM(42), ITEM(1155),
         3, ITEM(219), ITEM(1189), ITEM(1241), ITEM(276)},
        {ITEM(1151), ITEM(1152), ITEM(162), ITEM(1161), ITEM(1183), ITEM(1209), 4, 7},
        {ITEM(5), 19, 21, 16, ITEM(1092),
         ITEM(1103), ITEM(1104), ITEM(1105), ITEM(1106), ITEM(1107)},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(1282), ITEM(1097), ITEM(25), ITEM(2), 10},
    }},
};

static Preferences gifts25[] = {
    {Trait0, {
        {5, 3, 2, ITEM(1160), ITEM(1163),
         ITEM(1172), ITEM(1181), ITEM(1200), ITEM(1211), ITEM(1169)},
        {ITEM(1151), ITEM(1152), ITEM(1175), ITEM(1178), ITEM(1183),
         ITEM(1156), ITEM(1158), ITEM(1168), ITEM(1174), ITEM(1213)},
        {ITEM(1), ITEM(1279), 11, 16, 12, 21, ITEM(25), ITEM(26), ITEM(27), Empty},
        {ITEM(1283), ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097), ITEM(2), ITEM(3)},
    }},
};

static Preferences gifts15[] = {
    {Trait1, {
        {ITEM(34), ITEM(40), ITEM(271), ITEM(281), ITEM(1155),
         ITEM(1158), ITEM(1159), ITEM(1215), ITEM(1170), ITEM(1226)},
        {ITEM(1151), ITEM(1152), ITEM(1164), ITEM(1147), ITEM(1161),
         ITEM(1185), ITEM(1209), ITEM(1216), ITEM(1284), ITEM(1290)},
        {ITEM(26), ITEM(27), 16, 21, Empty, Empty, Empty, Empty, Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(2), ITEM(3),
         ITEM(1103), ITEM(1104), ITEM(1105), ITEM(1106), ITEM(1107)},
    }},
};

static Preferences gifts10[] = {
    {Trait2, {
        {ITEM(178), ITEM(205), ITEM(209), ITEM(282), ITEM(1160),
         ITEM(1161), ITEM(1219), ITEM(1225), ITEM(1313), ITEM(1314)},
        {ITEM(1151), ITEM(1152), ITEM(266), ITEM(1169), ITEM(1185),
         ITEM(1189), ITEM(1195), ITEM(1228), ITEM(1232), ITEM(1242)},
        {19, ITEM(1091), ITEM(1096), 16, 21, Empty, Empty, Empty, Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(2), ITEM(4), ITEM(1268), ITEM(1269), ITEM(1266), ITEM(1267)},
    }},
};

static Preferences gifts02[] = {
    {Trait0, {
        {ITEM(274), ITEM(275), ITEM(276), ITEM(18), ITEM(1171),
         ITEM(1172), ITEM(1170), ITEM(1219), ITEM(1221), ITEM(1187)},
        {ITEM(1151), ITEM(1152), ITEM(148), ITEM(149), ITEM(150),
         ITEM(188), ITEM(187), ITEM(189), ITEM(1166), ITEM(1209)},
        {ITEM(1255), ITEM(1263), 16, 19, ITEM(1103), ITEM(1104), ITEM(1108)},
        {ITEM(1283), ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097), ITEM(1282)},
    }},
};

static Preferences gifts11[] = {
    {Trait1, {
        {3, 5, 4, ITEM(28), ITEM(35), ITEM(1215), ITEM(178), ITEM(1155), ITEM(1190), ITEM(1182)},
        {ITEM(1151), ITEM(1152), ITEM(187), ITEM(188), ITEM(189),
         ITEM(1148), ITEM(1243), ITEM(1196), ITEM(1244), ITEM(1245)},
        {ITEM(1090), ITEM(1092), ITEM(1274), ITEM(1268), ITEM(1269),
         ITEM(1266), ITEM(1267), Empty, Empty, Empty},
        {ITEM(1283), ITEM(1), ITEM(4), ITEM(1091), ITEM(1103), ITEM(1104), ITEM(1105), ITEM(1106)},
    }},
};

static Preferences gifts07[] = {
    {Trait0, {
        {ITEM(147), ITEM(1166), ITEM(1215), ITEM(1184), ITEM(1172),
         ITEM(1171), ITEM(270), ITEM(1137), ITEM(1139), ITEM(222)},
        {ITEM(49), ITEM(50), ITEM(51), ITEM(1190), ITEM(1151),
         ITEM(1152), ITEM(1149), ITEM(1312), ITEM(1313), ITEM(1314)},
        {ITEM(1268), ITEM(1269), ITEM(1266), ITEM(1267), ITEM(1276),
         ITEM(1277), ITEM(1091), ITEM(1257), ITEM(1250), Empty},
        {ITEM(1283), ITEM(1275), ITEM(1280), ITEM(1281), ITEM(1088),
         ITEM(1093), ITEM(1095), ITEM(1096), ITEM(1107)},
    }},
};

static Preferences gifts24[] = {
    {Trait1, {
        {3, 4, ITEM(266), ITEM(267), 7, ITEM(1172), ITEM(1191), ITEM(1193), ITEM(1194), ITEM(1215)},
        {ITEM(1151), ITEM(1152), ITEM(1160), ITEM(1163), ITEM(1164),
         ITEM(1165), ITEM(1166), ITEM(1174), ITEM(1181), ITEM(1221)},
        {ITEM(1), ITEM(25), ITEM(26), ITEM(27), 19, 16, 10, 11, ITEM(1279), 20},
        {ITEM(1283)},
    }},
};

static Preferences gifts29[] = {
    {Trait0, {
        {3, ITEM(1160), ITEM(1163), ITEM(1164), ITEM(1177),
         ITEM(1219), ITEM(1181), ITEM(1221), ITEM(1182)},
        {ITEM(1151), ITEM(1152), ITEM(1159), ITEM(1165), ITEM(1196),
         ITEM(1243), ITEM(1244), ITEM(1245)},
        {16, 20, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
        {ITEM(1283), ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097)},
    }},
};

static Preferences childGifts[] = {
    // Chapters 0 and 1, spouse 2
    {Trait0, {
        {3, 23, ITEM(223), ITEM(224), ITEM(225),
         ITEM(1160), ITEM(1180), ITEM(1194), ITEM(1187), ITEM(1234)},
        {Empty, 8, ITEM(1179), ITEM(1211), ITEM(43), ITEM(44), ITEM(45), Empty, Empty, Empty},
        {Empty, 16, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
        {ITEM(1093), ITEM(1094), ITEM(1095), ITEM(1096), ITEM(1097), 11, 10, Empty, Empty, Empty},
    }},
    // Chapters 0 and 1, spouse 3
    {Trait0, {
        {3, 23, 5, ITEM(220), ITEM(221), ITEM(222), ITEM(1160), ITEM(1180), ITEM(1194), ITEM(1228)},
        {Empty, 7, 8, ITEM(31), ITEM(32), ITEM(33), ITEM(1215), ITEM(1170), ITEM(1159), ITEM(1209)},
        {Empty, 16, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
        {Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
    }},
    // Chapters 0 and 1, other spouse
    {Trait0, {
        {3, 23, 5, ITEM(31), ITEM(32), ITEM(33), ITEM(1163), ITEM(1180), ITEM(1194), ITEM(1207)},
        {Empty, 4, ITEM(1174), ITEM(1176), ITEM(1243),
         ITEM(220), ITEM(221), ITEM(222), Empty, Empty},
        {Empty, 16, 21, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
        {11, ITEM(1274), ITEM(1276), ITEM(1277), Empty, Empty, Empty, Empty, Empty, Empty},
    }},
    // Chapter 2, spouse 2
    {Trait0, {
        {3, 23, ITEM(223), ITEM(224), ITEM(225),
         ITEM(1160), ITEM(1180), ITEM(1194), ITEM(1187), ITEM(1234)},
        {Empty, 8, ITEM(1179), ITEM(1211), ITEM(43), ITEM(44), ITEM(45), Empty, Empty, Empty},
        {Empty, Empty, Empty, ITEM(1131), ITEM(1130),
         ITEM(1090), ITEM(1091), ITEM(1092), ITEM(1104), ITEM(1106)},
        {ITEM(1093), ITEM(1129), Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
    }},
    // Chapter 2, spouse 3
    {Trait0, {
        {3, 23, 5, ITEM(220), ITEM(221), ITEM(222), ITEM(1160), ITEM(1180), ITEM(1194), ITEM(1228)},
        {Empty, 7, 8, ITEM(31), ITEM(32), ITEM(33), ITEM(1215), ITEM(1170), ITEM(1159), ITEM(1209)},
        {Empty, Empty, Empty, Empty, Empty,
         ITEM(1091), ITEM(1092), ITEM(1134), ITEM(1131), ITEM(1105)},
        {16, 12, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
    }},
    // Chapter 2, other spouse
    {Trait0, {
        {3, 23, 5, ITEM(31), ITEM(32), ITEM(33), ITEM(1163), ITEM(1180), ITEM(1194), ITEM(1207)},
        {Empty, 4, ITEM(1174), ITEM(1176), ITEM(1243),
         ITEM(220), ITEM(221), ITEM(222), Empty, Empty},
        {Empty, Empty, Empty, 16, 21, ITEM(1105), ITEM(1130), ITEM(1132), Empty, Empty},
        {ITEM(1), ITEM(4), Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
    }},
    // Chapter 3, spouse 2
    {Trait0, {
        {ITEM(20), ITEM(21), ITEM(22), 23, ITEM(223),
         ITEM(224), ITEM(225), ITEM(1160), ITEM(1187), ITEM(1234)},
        {Empty, ITEM(43), ITEM(44), ITEM(1076), ITEM(1077),
         ITEM(1078), ITEM(1173), Empty, Empty, Empty},
        {Empty, Empty, ITEM(1130), ITEM(1104), ITEM(1103),
         ITEM(1105), ITEM(1106), ITEM(1107), ITEM(1296), ITEM(1299)},
        {22, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
    }},
    // Chapter 3, spouse 3
    {Trait0 | Trait2, {
        {ITEM(15), ITEM(16), ITEM(17), ITEM(18), ITEM(1292),
         ITEM(220), ITEM(221), ITEM(222), ITEM(1160), ITEM(1228)},
        {Empty, ITEM(31), ITEM(32), ITEM(1149), ITEM(1150),
         ITEM(1215), ITEM(1170), ITEM(1159), ITEM(1209), Empty},
        {Empty, Empty, Empty, Empty, ITEM(1091),
         ITEM(1092), ITEM(1131), ITEM(1105), ITEM(1302), ITEM(1306)},
        {22, 10, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
    }},
    // Chapter 3, other spouse
    {Trait0 | Trait1, {
        {ITEM(23), ITEM(24), ITEM(6), ITEM(31), ITEM(1138),
         ITEM(1136), ITEM(1146), ITEM(1172), ITEM(1173), ITEM(1207)},
        {Empty, ITEM(1290), ITEM(1291), ITEM(220), ITEM(221),
         ITEM(1176), Empty, Empty, Empty, Empty},
        {Empty, Empty, 16, 21, ITEM(1105), ITEM(1130), ITEM(1132), ITEM(1300), ITEM(1303), Empty},
        {ITEM(1), ITEM(4), Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
    }},
    // Chapters 4 and 5, spouse 2
    {Trait0, {
        {ITEM(20), ITEM(21), ITEM(22), ITEM(223), ITEM(224),
         ITEM(225), ITEM(1160), ITEM(1187), ITEM(1234), ITEM(1243)},
        {Empty, ITEM(43), ITEM(44), ITEM(1076), ITEM(1077),
         ITEM(1078), ITEM(1173), Empty, Empty, Empty},
        {Empty, Empty, ITEM(1130), ITEM(1104), ITEM(1103),
         ITEM(1105), ITEM(1106), ITEM(1107), ITEM(1296), ITEM(1299)},
        {Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
    }},
    // Chapters 4 and 5, spouse 3
    {Trait0 | Trait2, {
        {ITEM(15), ITEM(16), ITEM(17), ITEM(18), ITEM(1292),
         ITEM(220), ITEM(221), ITEM(222), ITEM(1160), ITEM(1196)},
        {Empty, ITEM(31), ITEM(32), ITEM(1149), ITEM(1150),
         ITEM(1215), ITEM(1170), ITEM(1159), ITEM(1209), ITEM(1245)},
        {Empty, Empty, Empty, ITEM(1091), ITEM(1092),
         ITEM(1131), ITEM(1105), ITEM(1302), ITEM(1306), Empty},
        {Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
    }},
    // Chapters 4 and 5, other spouse
    {Trait0 | Trait1, {
        {ITEM(23), ITEM(24), ITEM(6), ITEM(31), ITEM(1138),
         ITEM(1136), ITEM(1146), ITEM(1172), ITEM(1173), ITEM(1207)},
        {Empty, ITEM(1290), ITEM(1291), ITEM(220), ITEM(221),
         ITEM(1176), ITEM(1196), ITEM(1243), ITEM(1244), ITEM(1245)},
        {16, 21, ITEM(1105), ITEM(1130), ITEM(1132), ITEM(1300), ITEM(1303), Empty, Empty, Empty},
        {Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty, Empty},
    }},
};

#undef ITEM

#define GIFT_LIST(records) {sizeof(records) / sizeof((records)[0]), records}

// RoomActors::Slot maps actors 35 and 36 to the final two slots.
PreferenceList residentGiftPreferences[34] = {
    {0, NULL},
    GIFT_LIST(childGifts),
    GIFT_LIST(gifts02),
    GIFT_LIST(gifts03),
    GIFT_LIST(gifts04),
    GIFT_LIST(gifts05),
    GIFT_LIST(gifts06),
    GIFT_LIST(gifts07),
    GIFT_LIST(gifts08),
    GIFT_LIST(gifts09),
    GIFT_LIST(gifts10),
    GIFT_LIST(gifts11),
    GIFT_LIST(gifts12),
    GIFT_LIST(gifts13),
    GIFT_LIST(gifts14),
    GIFT_LIST(gifts15),
    GIFT_LIST(gifts16),
    GIFT_LIST(gifts17),
    GIFT_LIST(gifts18),
    GIFT_LIST(gifts19),
    GIFT_LIST(gifts20),
    GIFT_LIST(gifts21),
    GIFT_LIST(gifts22),
    GIFT_LIST(gifts23),
    GIFT_LIST(gifts24),
    GIFT_LIST(gifts25),
    GIFT_LIST(gifts26),
    GIFT_LIST(gifts27),
    GIFT_LIST(gifts28),
    GIFT_LIST(gifts29),
    GIFT_LIST(gifts30),
    GIFT_LIST(gifts31),
    GIFT_LIST(gifts32),
    GIFT_LIST(gifts33),
};

#undef GIFT_LIST
