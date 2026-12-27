#include "game/Ingredients.h"
#include "game/IdMap.h"

extern const s32 AnimalSupplyIds[] = {
    5, 4, 2,
};

bool IsAnimalSupply(s32 item) {
    for (u32 i = 0; i < sizeof(AnimalSupplyIds) / sizeof(s32); ++i) {
        if (item == AnimalSupplyIds[i]) {
            return true;
        }
    }
    return false;
}

extern const s32 FarmToolIds[] = {
    1247, 1248, 1254, 1255, 1261, 1262, 1274, 1276,
};

bool IsFarmTool(s32 item) {
    for (u32 i = 0; i < sizeof(FarmToolIds) / sizeof(s32); ++i) {
        if (item == FarmToolIds[i]) {
            return true;
        }
    }
    return false;
}

s32 DishIds[] = {
    1160, 1161, 1198, 1199, 1212, 1168, 1213, 1240, 1169, 1170, 1171, 1172,
    1173, 1175, 1176, 1178, 1179, 1180, 1181, 1182, 1183, 1174, 1184, 1185,
    1242, 1195, 1187, 1188, 1189, 1192, 1194, 1196, 1200, 1214, 1215, 1216,
    1217, 1218, 1219, 1220, 1221, 1227, 1228, 1229, 1230, 1231, 1232, 1235,
    1233, 1234, 1236, 1237, 1238, 1239, 1241, 1243, 1244, 1245, 1211, 1167,
    1186, 1190, 1193, 1191,
};

bool IsDish(s32 item) {
    for (u32 i = 0; i < sizeof(DishIds) / sizeof(s32); ++i) {
        if (item == DishIds[i]) {
            return true;
        }
    }
    return false;
}
